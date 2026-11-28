#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <lumi_render/Window.hpp>

bool Window::isPlatformWayland() {
	return (platform == GLFW_PLATFORM_WAYLAND);
}

bool Window::setDecorated(bool value) {
	if (isPlatformWayland()) return false;

	config.decorated = value;
	glfwSetWindowAttrib(window, GLFW_DECORATED, value ? GLFW_TRUE : GLFW_FALSE);
	return true;
}
