#include <cstdint>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

class InstanceIndexBuffer {
public:
	void ensureSize(std::size_t instanceCount) {
		if (buffer == 0) glGenBuffers(1, &buffer);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
		glBufferData(GL_SHADER_STORAGE_BUFFER, instanceCount * sizeof(GLuint), nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	}

	void uploadFromCPU(const std::vector<GLuint>& indices) {
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
		glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, indices.size() * sizeof(GLuint), indices.data());
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	}

	void bind(GLuint bindingPoint) const { glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bindingPoint, buffer); }

	GLuint get() const { return buffer; }

private:
	GLuint buffer{0};
};
