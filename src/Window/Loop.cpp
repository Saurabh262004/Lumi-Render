#include <math.h>
#include <iostream>

#include <lumi_render/Shader.hpp>
#include <lumi_render/Window.hpp>

void Window::loop() {
	bool errorsInLoop = false;

	active = true;

	double lastTime = glfwGetTime();
	while (active && !glfwWindowShouldClose(window) && !errorsInLoop) {
		if (lumiPreLoop) lumiPreLoop(this);

		double currentTime = glfwGetTime();

		float deltaTime = static_cast<float>(currentTime - lastTime);
		fps = 1.0f / deltaTime;
		lastTime = currentTime;

		frameTimes.push_back(currentTime);

		double cutoff = currentTime - maxFrameTimeHistory;

		while (!frameTimes.empty() && frameTimes.front() < cutoff) {
			frameTimes.pop_front();
		}

		if (clearColorBuffer || clearDepthBuffer) {
			GLbitfield clearMask = 0;

			if (clearColorBuffer) clearMask |= GL_COLOR_BUFFER_BIT;
			if (clearDepthBuffer) clearMask |= GL_DEPTH_BUFFER_BIT;

			clearColorBufer();

			glClear(clearMask);
		}

		double currentMouseX, currentMouseY;
		glfwGetCursorPos(window, &currentMouseX, &currentMouseY);

		if (!mouseInitialized) {
			mouseX = currentMouseX;
			mouseY = currentMouseY;
			mouseInitialized = true;
		}

		mouseDelta = Vec2{static_cast<float>(currentMouseX - mouseX), static_cast<float>(currentMouseY - mouseY)};
		mouseX = currentMouseX;
		mouseY = currentMouseY;

		for (auto& [camID, camera] : cameras) {
			if (CameraController* controller = getCameraController(camID)) {
				controller->update(*this, camera, deltaTime);
			}

			camera.updateViewProjection();
		}

		// TEMPORARY FIX

		glDepthMask(GL_TRUE);

		// opaque meshes
		for (auto& [shaderID, camMap] : meshes) {
			shaders.at(shaderID).use();

			if (checkError("opaque meshes, shader use")) errorsInLoop = true;

			shaders.at(shaderID).uploadUniforms();

			if (checkError("opaque meshes, shader upload uniforms")) errorsInLoop = true;

			for (auto& [camID, meshEntries] : camMap) {
				shaders.at(shaderID).uploadMat4("viewProjection", cameras.at(camID).getViewProjection());

				if (checkError("opaque meshes, shader set viewProjection")) errorsInLoop = true;

				for (auto& meshEntry : meshEntries) {
					if (meshEntry.useCulling) continue;
					if (!meshEntry.mesh.isTransparent()) meshEntry.mesh.draw(shaders.at(shaderID));
				}

				if (checkError("opaque meshes, draw")) errorsInLoop = true;
			}
		}

		// opaque culled meshes
		for (auto& [shaderID, camMap] : meshes) {
			for (auto& [camID, meshEntries] : camMap) {
				auto frustumPlanes = cameras.at(camID).getFrustumPlanes();
				Mat4 viewProj = cameras.at(camID).getViewProjection();

				for (auto& meshEntry : meshEntries) {
					if (!meshEntry.useCulling || meshEntry.mesh.isTransparent()) continue;

					meshEntry.mesh.cullAndDraw(shaders.at("cull"), shaders.at(shaderID), frustumPlanes, viewProj);

					if (checkError("opaque culled meshes, cullAndDraw opaque")) errorsInLoop = true;
				}
			}
		}

		// opaque model meshes
		for (auto& [shaderID, camMap] : models) {
			shaders.at(shaderID).use();

			if (checkError("opaque model meshes, shader use")) errorsInLoop = true;

			shaders.at(shaderID).uploadUniforms();

			if (checkError("opaque model meshes, shader upload uniforms")) errorsInLoop = true;

			for (auto& [camID, modelEntries] : camMap) {
				shaders.at(shaderID).uploadMat4("viewProjection", cameras.at(camID).getViewProjection());

				if (checkError("opaque model meshes, shader set viewProjection")) errorsInLoop = true;

				for (auto& modelEntry : modelEntries) {
					if (modelEntry.useCulling) continue;
					modelEntry.model.drawOpaque(shaders.at(shaderID));
				}

				if (checkError("opaque model meshes, draw")) errorsInLoop = true;
			}
		}

		// opaque culled models
		for (auto& [shaderID, camMap] : models) {
			for (auto& [camID, modelEntries] : camMap) {
				auto frustumPlanes = cameras.at(camID).getFrustumPlanes();
				Mat4 viewProj = cameras.at(camID).getViewProjection();

				for (auto& modelEntry : modelEntries) {
					if (!modelEntry.useCulling) continue;

					modelEntry.model.cullCompute(shaders.at("cull"), frustumPlanes);

					// the cull pass leaves the visible list in a random order, transparent submeshes need it back to front
					if (modelEntry.model.hasTransparentMeshes()) modelEntry.model.sortVisibleBackToFront(shaders.at("sort"), viewProj);

					modelEntry.model.drawCulledOpaque(shaders.at(shaderID), viewProj);

					if (checkError("opaque culled models, cullAndDraw opaque")) errorsInLoop = true;
				}
			}
		}

		glDepthMask(GL_FALSE);

		// transparent meshes
		for (auto& [shaderID, camMap] : meshes) {
			shaders.at(shaderID).use();

			if (checkError("transparent meshes, shader use")) errorsInLoop = true;

			shaders.at(shaderID).uploadUniforms();

			if (checkError("transparent meshes, shader upload uniforms")) errorsInLoop = true;

			for (auto& [camID, meshEntries] : camMap) {
				shaders.at(shaderID).uploadMat4("viewProjection", cameras.at(camID).getViewProjection());

				if (checkError("transparent meshes, shader set viewProjection")) errorsInLoop = true;

				for (auto& meshEntry : meshEntries) {
					if (meshEntry.useCulling) continue;
					if (meshEntry.mesh.isTransparent()) meshEntry.mesh.draw(shaders.at(shaderID));
				}

				if (checkError("transparent meshes, draw")) errorsInLoop = true;
			}
		}

		// transparent culled meshes
		for (auto& [shaderID, camMap] : meshes) {
			for (auto& [camID, meshEntries] : camMap) {
				auto frustumPlanes = cameras.at(camID).getFrustumPlanes();
				Mat4 viewProj = cameras.at(camID).getViewProjection();

				for (auto& meshEntry : meshEntries) {
					if (!meshEntry.useCulling || !meshEntry.mesh.isTransparent()) continue;

					meshEntry.mesh.cullAndDraw(shaders.at("cull"), shaders.at(shaderID), frustumPlanes, viewProj, &shaders.at("sort"));

					if (checkError("transparent culled meshes, cullAndDraw transparent")) errorsInLoop = true;
				}
			}
		}

		// transparent model meshes
		for (auto& [shaderID, camMap] : models) {
			shaders.at(shaderID).use();

			if (checkError("transparent model meshes, shader use")) errorsInLoop = true;

			shaders.at(shaderID).uploadUniforms();

			if (checkError("transparent model meshes, shader upload uniforms")) errorsInLoop = true;

			for (auto& [camID, modelEntries] : camMap) {
				shaders.at(shaderID).uploadMat4("viewProjection", cameras.at(camID).getViewProjection());

				if (checkError("transparent model meshes, shader set viewProjection")) errorsInLoop = true;

				for (auto& modelEntry : modelEntries) {
					if (modelEntry.useCulling) continue;
					modelEntry.model.drawTransparent(shaders.at(shaderID));
				}

				if (checkError("transparent model meshes, draw")) errorsInLoop = true;
			}
		}

		// transparent culled models
		for (auto& [shaderID, camMap] : models) {
			for (auto& [camID, modelEntries] : camMap) {
				Mat4 viewProj = cameras.at(camID).getViewProjection();

				for (auto& modelEntry : modelEntries) {
					if (!modelEntry.useCulling) continue;

					modelEntry.model.drawCulledTransparent(shaders.at(shaderID), viewProj);

					if (checkError("transparent culled models, drawCulledTransparent")) errorsInLoop = true;
				}
			}
		}

		glDepthMask(GL_TRUE);

		checkError("Main Loop");

		glfwSwapBuffers(window);
		glfwPollEvents();

		if (lumiPostLoop) lumiPostLoop(this);
	}
}
