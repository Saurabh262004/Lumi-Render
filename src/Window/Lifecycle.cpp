#include <iostream>
#include <stdexcept>
#include <string>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <lumi_render/internal/CullShaderSource.hpp>
#include <lumi_render/internal/TransparencySort.hpp>
#include <lumi_render/Window.hpp>

int Window::windowCount = 0;

Window::Window(WindowConfig config) : config{config} {
	if (config.disableWaylandDecorations) {
		glfwInitHint(GLFW_WAYLAND_LIBDECOR, GLFW_WAYLAND_DISABLE_LIBDECOR);
	}

	if (windowCount == 0 && !glfwInit()) {
		throw std::runtime_error("Failed to initialize GLFW");
	}

	++windowCount;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, config.resizable);

	if (config.disableWaylandDecorations) {
		glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
	}

	if (config.fullscreen) {
		window = glfwCreateWindow(
			config.width,
			config.height,
			config.title.c_str(),
			glfwGetPrimaryMonitor(),
			nullptr
		);
	} else {
		window = glfwCreateWindow(
			config.width,
			config.height,
			config.title.c_str(),
			nullptr,
			nullptr
		);
	}

	if (!window) {
		--windowCount;
		if (windowCount == 0) glfwTerminate();
		throw std::runtime_error("Failed to create GLFW window");
	} else {
		if (!initOpenGL(config.width, config.height)) {
			glfwDestroyWindow(window);
			--windowCount;
			if (windowCount == 0) glfwTerminate();
			throw std::runtime_error("Failed to initialize OpenGL");
		} else {
			shaders.try_emplace("cull", Shader::fromComputeSource(lumi_render::internal::cullComputeShaderSource));
			shaders.try_emplace("sort", Shader::fromComputeSource(lumi_render::internal::transparencySortComputeSource));
			glfwSetWindowUserPointer(window, this);
			setInternalCallbacks();
		}
	}

	setVSync(config.vSync);
}

bool Window::initOpenGL(int width, int height) {
	glfwMakeContextCurrent(window);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cerr << "Failed to initialize GLAD\n";
		return false;
	}

	int major, minor, revision;
	glfwGetVersion(&major, &minor, &revision);
	std::cout << "GLFW VERSION: " << major << "." << minor << "." << revision << '\n';

	platform = glfwGetPlatform();
	std::string platformStr = platform == GLFW_PLATFORM_WAYLAND ? "Wayland" : platform == GLFW_PLATFORM_X11 ? "X11" : "Other";
	std::cout << "GLFW platform: " << platformStr << '\n';

	std::cout << "GL VERSION: " << glGetString(GL_VERSION) << std::endl;
	std::cout << "GL VENDOR: " << glGetString(GL_VENDOR) << std::endl;
	std::cout << "GL RENDERER: " << glGetString(GL_RENDERER) << std::endl;

	std::cout << "GLSL VERSION: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glEnable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	//glFrontFace(GL_CW);

	glfwSwapInterval(1);

	glViewport(0, 0, width, height);

	return true;
}

void Window::close() { active = false; }

Window::~Window() {
	std::cout << "Destroying window\n";

	models.clear();
	meshes.clear();
	shaders.clear();
	cameraControllers.clear();
	cameras.clear();

	if (window) glfwDestroyWindow(window);

	--windowCount;
	if (windowCount == 0) glfwTerminate();
}
