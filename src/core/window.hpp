#pragma once
#include <glad/gl.h>
#include <GLFW/glfw3.h>

class Window {
    GLFWwindow* handle = nullptr;

  public:
    explicit Window(bool hidden);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    GLFWwindow* get() const { return handle; }
};
