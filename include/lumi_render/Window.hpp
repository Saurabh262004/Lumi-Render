#pragma once

#include <unordered_map>
#include <deque>
#include <memory>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <lumi_render/Shader.hpp>
#include <lumi_render/Geometry/Mesh.hpp>
#include <lumi_render/Geometry/Model.hpp>
#include <lumi_render/Camera/Camera.hpp>
#include <lumi_render/Camera/CameraController.hpp>
#include <lumi_render/Key.hpp>

// Window events
using LumiWindowposfun          = void(*)(Window* window, int x, int y);                                // Window moved
using LumiWindowsizefun         = void(*)(Window* window, int width, int height);                       // Window resized
using LumiWindowclosefun        = void(*)(Window* window);                                              // Window close requested
using LumiWindowrefreshfun      = void(*)(Window* window);                                              // Window needs redraw
using LumiWindowfocusfun        = void(*)(Window* window, int focused);                                 // Window gained/lost focus
using LumiWindowiconifyfun      = void(*)(Window* window, int iconified);                               // Window minimized/restored
using LumiWindowmaximizefun     = void(*)(Window* window, int maximized);                               // Window maximized/restored
using LumiFramebuffersizefun    = void(*)(Window* window, int width, int height);                       // Framebuffer resized
using LumiWindowcontentscalefun = void(*)(Window* window, float xscale, float yscale);                  // DPI/content scale changed

// Keyboard events
using LumiKeyfun                = void(*)(Window* window, int key, int scancode, int action, int mods); // Key pressed/released/repeated
using LumiCharfun               = void(*)(Window* window, unsigned int codepoint);                      // Unicode character input

// Mouse events
using LumiCursorposfun          = void(*)(Window* window, double x, double y);                          // Mouse moved
using LumiCursorenterfun        = void(*)(Window* window, int entered);                                 // Mouse entered/left window
using LumiMousebuttonfun        = void(*)(Window* window, int button, int action, int mods);            // Mouse button pressed/released
using LumiScrollfun             = void(*)(Window* window, double dX, double dY);                        // Mouse wheel scrolled

// File events
using LumiDropfun               = void(*)(Window* window, int pathCount, const char** paths);           // Files dropped onto window

// custom window loop callback
using LumiLoop                  = void(*)(Window* window);                                              // runs in the main loop

struct MeshEntry {
	std::string id;
	Mesh mesh;
	bool useCulling{false};

	MeshEntry(std::string id, Mesh mesh, bool useCulling = false) : id(std::move(id)), mesh(std::move(mesh)), useCulling(useCulling) {}

	MeshEntry(const MeshEntry&) = delete;
	MeshEntry& operator=(const MeshEntry&) = delete;
	MeshEntry(MeshEntry&&) noexcept = default;
	MeshEntry& operator=(MeshEntry&&) noexcept = default;
};

struct ModelEntry {
	std::string id;
	Model model;
	bool useCulling{false};

	ModelEntry(std::string id, Model model, bool useCulling = false) : id(std::move(id)), model(std::move(model)), useCulling(useCulling) {}

	ModelEntry(const ModelEntry&) = delete;
	ModelEntry& operator=(const ModelEntry&) = delete;
	ModelEntry(ModelEntry&&) noexcept = default;
	ModelEntry& operator=(ModelEntry&&) noexcept = default;
};

struct WindowConfig {
	std::string title{"Lumi"};
	int  width{854};
	int  height{480};
	bool fullscreen{false};
	bool decorated{true};
	bool vSync{true};
	bool resizable{true};
	bool disableWaylandDecorations{false};
	Vec4 clearColor{0.0f, 0.0f, 0.0f, 1.0f};
};

class Window {
public:
	Window(WindowConfig config);
	~Window();

	GLFWwindow *getWindow() const { return window; }

	void setUserPointer(void* ptr) { userPointer = ptr; }
	void* getUserPointer() const { return userPointer; }

	bool getVSync() const { return config.vSync; }

	void setVSync(bool value) {
		config.vSync = value;
		glfwSwapInterval(value);
	}

	void setResiable(bool value) {
		config.resizable = value;
		glfwSetWindowAttrib(window, GLFW_RESIZABLE, value);
	}

	WindowConfig* getConfig() { return &config; }
	int getWidth() const { return config.width; }
	int getHeight() const { return config.height; }
	bool getFullscreen() const { return config.fullscreen; }

	float getFPS() const { return fps; }
	int getAverageFPS(uint32_t milliseconds) const;

	bool getClearColorBufferActive() const { return clearColorBuffer; }
	void setClearColorBufferActive(bool value) { clearColorBuffer = value; }

	bool getClearDepthBufferActive() const { return clearDepthBuffer; }
	void setClearDepthBufferActive(bool value) { clearDepthBuffer = value; }

	Vec4 getClearColor() const { return config.clearColor; }
	void setClearColor(Vec4 vec) { config.clearColor = vec; }

	void clearColorBufer() const;

	Shader* getShader(const std::string id);
	Camera* getCamera(const std::string id);

	Mesh* getMesh(const std::string shaderID, const std::string camID, const std::string meshID);
	Model* getModel(const std::string shaderID, const std::string camID, const std::string modelID);

	bool hasCamera(const std::string& id) const;
	void addCamera(std::string id);

	void setCameraController(const std::string& camID, std::unique_ptr<CameraController> controller);
	void clearCameraController(const std::string& camID);
	CameraController* getCameraController(const std::string& camID); // nullptr if no controller is set

	bool hasShader(const std::string& id) const;
	void addShaderFromFiles(std::string id, const std::string& vertexPath, const std::string& fragmentPath);
	void addShaderFromSource(std::string id, const std::string& vertexSource, const std::string& fragmentSource);
	void addComputeShaderFromFile(std::string id, const std::string& computePath);
	void addComputeShaderFromSource(std::string id, const std::string& computeSource);
	void addCulledShaderFromFiles(std::string id, const std::string& vertexPath, const std::string& fragmentPath);

	bool isKeyDown(Key key) const;
	Vec2 getMouseDelta() const { return mouseDelta; }
	void setCursorCaptured(bool captured);
	bool isCursorCaptured() const;

	void addMesh(Mesh mesh, std::string shaderID, std::string camID, std::string meshID, bool useCulling = false);
	void addModel(std::string shaderID, std::string camID, std::string modelID, std::string path, bool normalizeToUnitCube = false, bool useCulling = false);

	// event callback setters
	void setWindowPosCallback(LumiWindowposfun callback);
	void setWindowSizeCallback(LumiWindowsizefun callback);
	void setWindowCloseCallback(LumiWindowclosefun callback);
	void setWindowRefreshCallback(LumiWindowrefreshfun callback);
	void setWindowFocusCallback(LumiWindowfocusfun callback);
	void setWindowIconifyCallback(LumiWindowiconifyfun callback);
	void setWindowMaximizeCallback(LumiWindowmaximizefun callback);
	void setFramebufferSizeCallback(LumiFramebuffersizefun callback);
	void setWindowContentScaleCallback(LumiWindowcontentscalefun callback);
	void setKeyCallback(LumiKeyfun callback);
	void setCharCallback(LumiCharfun callback);
	void setCursorPosCallback(LumiCursorposfun callback);
	void setCursorEnterCallback(LumiCursorenterfun callback);
	void setMouseButtonCallback(LumiMousebuttonfun callback);
	void setScrollCallback(LumiScrollfun callback);
	void setDropCallback(LumiDropfun callback);

	void setLumiPreLoop(LumiLoop callback);
	void setLumiPostLoop(LumiLoop callback);

	// window customizations
	bool isPlatformWayland();
	bool setDecorated(bool value);

	void close();

	void loop();

private:
	GLFWwindow *window;

	WindowConfig config{};

	void* userPointer{nullptr};
	static int windowCount;
	int platform{};

	int fps{};
	std::deque<double> frameTimes;
	float maxFrameTimeHistory =  2.0f;

	bool active{false};

	bool clearColorBuffer{true};
	bool clearDepthBuffer{true};

	std::unordered_map<std::string, Camera> cameras;
	std::unordered_map<std::string, Shader> shaders;
	std::unordered_map<std::string, std::unique_ptr<CameraController>> cameraControllers;

	double mouseX{0.0}, mouseY{0.0};
	Vec2 mouseDelta;
	bool mouseInitialized{false};

	// map<shaderID, map<CamID, deque<{objectID, object}>>>
	std::unordered_map<std::string, std::unordered_map<std::string, std::deque<MeshEntry>>> meshes;
	std::unordered_map<std::string, std::unordered_map<std::string, std::deque<ModelEntry>>> models;

	bool initOpenGL(int width, int height);
	bool checkError(const char* where);

	void setInternalCallbacks();

	// static functions to rout glfw event callbacks through
	static void staticWindowPosCallback(GLFWwindow *glfwWindow, int xpos, int ypos);
	static void staticWindowSizeCallback(GLFWwindow *glfwWindow, int width, int height);
	static void staticWindowCloseCallback(GLFWwindow *glfwWindow);
	static void staticWindowRefreshCallback(GLFWwindow *glfwWindow);
	static void staticWindowFocusCallback(GLFWwindow *glfwWindow, int focused);
	static void staticWindowIconifyCallback(GLFWwindow *glfwWindow, int iconified);
	static void staticWindowMaximizeCallback(GLFWwindow *glfwWindow, int maximized);
	static void staticFramebufferSizeCallback(GLFWwindow *glfwWindow, int width, int height);
	static void staticWindowContentScaleCallback(GLFWwindow *glfwWindow, float xscale, float yscale);
	static void staticKeyCallback(GLFWwindow *glfwWindow, int key, int scancode, int action, int mods);
	static void staticCharCallback(GLFWwindow *glfwWindow, unsigned int codepoint);
	static void staticCursorPosCallback(GLFWwindow *glfwWindow, double xpos, double ypos);
	static void staticCursorEnterCallback(GLFWwindow *glfwWindow, int entered);
	static void staticMouseButtonCallback(GLFWwindow *glfwWindow, int button, int action, int mods);
	static void staticScrollCallback(GLFWwindow *glfwWindow, double xoffset, double yoffset);
	static void staticDropCallback(GLFWwindow *glfwWindow, int path_count, const char **paths);

	// internal event functions
	void windowPosCallback(int xpos, int ypos);
	void windowSizeCallback(int width, int height);
	void windowCloseCallback();
	void windowRefreshCallback();
	void windowFocusCallback(int focused);
	void windowIconifyCallback(int iconified);
	void windowMaximizeCallback(int maximized);
	void framebufferSizeCallback(int width, int height);
	void windowContentScaleCallback(float xscale, float yscale);
	void keyCallback(int key, int scancode, int action, int mods);
	void charCallback(unsigned int codepoint);
	void cursorPosCallback(double xpos, double ypos);
	void cursorEnterCallback(int entered);
	void mouseButtonCallback(int button, int action, int mods);
	void scrollCallback(double xoffset, double yoffset);
	void dropCallback(int path_count, const char **paths);

	// custom event functions
	LumiWindowposfun customWindowPosCallback = nullptr;
	LumiWindowsizefun customWindowSizeCallback = nullptr;
	LumiWindowclosefun customWindowCloseCallback = nullptr;
	LumiWindowrefreshfun customWindowRefreshCallback = nullptr;
	LumiWindowfocusfun customWindowFocusCallback = nullptr;
	LumiWindowiconifyfun customWindowIconifyCallback = nullptr;
	LumiWindowmaximizefun customWindowMaximizeCallback = nullptr;
	LumiFramebuffersizefun customFramebufferSizeCallback = nullptr;
	LumiWindowcontentscalefun customWindowContentScaleCallback = nullptr;
	LumiKeyfun customKeyCallback = nullptr;
	LumiCharfun customCharCallback = nullptr;
	LumiCursorposfun customCursorPosCallback = nullptr;
	LumiCursorenterfun customCursorEnterCallback = nullptr;
	LumiMousebuttonfun customMouseButtonCallback = nullptr;
	LumiScrollfun customScrollCallback = nullptr;
	LumiDropfun customDropCallback = nullptr;

	LumiLoop lumiPreLoop = nullptr;
	LumiLoop lumiPostLoop = nullptr;
};
