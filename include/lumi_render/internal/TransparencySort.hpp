#pragma once

#include <cstdint>
#include <glad/glad.h>

#include <lumi_render/internal/GLCommands.hpp>
#include <lumi_render/Geometry/Mat.hpp>
#include <lumi_render/Shader.hpp>

namespace lumi_render::internal {

constexpr const char* transparencySortComputeSource = R"(
#version 460 core
layout(local_size_x = 64) in;

struct InstanceData {
	mat4 model;
	vec4 color;
	vec4 boundingSphere;
};

layout(std430, binding = 0) readonly buffer InstanceBuffer { InstanceData instances[]; };
layout(std430, binding = 1) buffer VisibleIndices { uint visible[]; };
layout(std430, binding = 2) readonly buffer DrawCmd {
	uint indexCount, instanceCount, firstIndex, baseVertex, baseInstance;
};

uniform mat4 viewProjection;
uniform uint paddedCount;
uniform uint mode; // 0 = fill unused slots with the sentinel, 1 = one bitonic compare/swap step
uniform uint k;
uniform uint j;

const uint SENTINEL = 0xFFFFFFFFu;

// clip-space w == view-space depth for a perspective projection
float depthOf(uint v) {
	if (v == SENTINEL) return -1e30;
	vec3 center = (instances[v].model * vec4(instances[v].boundingSphere.xyz, 1.0)).xyz;
	return (viewProjection * vec4(center, 1.0)).w;
}

// strict total order: farther first, then lower instance index first
bool before(uint a, uint b) {
	float da = depthOf(a);
	float db = depthOf(b);
	if (da != db) return da > db;
	return a < b;
}

void main() {
	uint i = gl_GlobalInvocationID.x;
	if (i >= paddedCount) return;

	if (mode == 0u) {
		if (i >= instanceCount) visible[i] = SENTINEL;
		return;
	}

	uint ixj = i ^ j;
	if (ixj <= i) return;

	uint a = visible[i];
	uint b = visible[ixj];

	bool ascending = (i & k) == 0u;
	bool swapNeeded = ascending ? before(b, a) : before(a, b);

	if (swapNeeded) {
		visible[i] = b;
		visible[ixj] = a;
	}
}
)";

inline GLuint nextPow2(GLuint v) {
	if (v <= 1) return 1;
	--v;
	v |= v >> 1; v |= v >> 2; v |= v >> 4; v |= v >> 8; v |= v >> 16;
	return v + 1;
}

inline void sortVisibleBackToFront(
	const Shader& sortShader,
	GLuint instanceBuffer,
	GLuint visibleIndexBuffer,
	GLuint drawCommandBuffer,
	GLuint paddedCount,
	const Mat4& viewProj
) {
	if (paddedCount < 2) return;

	sortShader.use();

	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, BINDING_INSTANCES, instanceBuffer);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, BINDING_INDICES, visibleIndexBuffer);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, BINDING_DRAWCMD, drawCommandBuffer);

	sortShader.uploadMat4("viewProjection", viewProj);

	const GLuint program = sortShader.getProgram();
	const GLint paddedLoc = glGetUniformLocation(program, "paddedCount");
	const GLint modeLoc   = glGetUniformLocation(program, "mode");
	const GLint kLoc      = glGetUniformLocation(program, "k");
	const GLint jLoc      = glGetUniformLocation(program, "j");

	const GLuint groups = (paddedCount + 63) / 64;

	glUniform1ui(paddedLoc, paddedCount);

	glUniform1ui(modeLoc, 0);
	glDispatchCompute(groups, 1, 1);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	glUniform1ui(modeLoc, 1);
	for (GLuint k = 2; k <= paddedCount; k <<= 1) {
		glUniform1ui(kLoc, k);
		for (GLuint j = k >> 1; j > 0; j >>= 1) {
			glUniform1ui(jLoc, j);
			glDispatchCompute(groups, 1, 1);
			glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
		}
	}
}

}
