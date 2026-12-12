#include "core/window.hpp"
#include <iostream>
#include <stdexcept>

Window::Window(bool hidden) {
    glfwSetErrorCallback([](int n, const char* s) { std::cerr << "GLFW " << n << ": " << s << '\n'; });
    if (!glfwInit())
        throw std::runtime_error("GLFW init failed; check DISPLAY");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, !hidden);
    handle =
        glfwCreateWindow(1200, 720, "Event Horizon — Relativistic Black Hole Renderer", nullptr, nullptr);
    if (handle)
        glfwMakeContextCurrent(handle);
    if (!handle || !gladLoadGL(glfwGetProcAddress) || !GLAD_GL_VERSION_4_5) {
        glfwTerminate();
        throw std::runtime_error("OpenGL 4.5 core required");
    }
    glfwSwapInterval(1);
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << "\nOpenGL: " << glGetString(GL_VERSION)
              << "\nGLSL: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << '\n';
}
Window::~Window() {
    glfwDestroyWindow(handle);
    glfwTerminate();
}
