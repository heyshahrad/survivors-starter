// =============================================================================
//  main.cpp: create the window, set up OpenGL, forward input, run the loop.
//  Game logic lives in Game.cpp; this file is mostly "plumbing".
// =============================================================================
#include <glad/glad.h>      // MUST be included before GLFW (it provides the GL headers)
#include <GLFW/glfw3.h>

#include <iostream>
#include "Game.h"
#include "Input.h"

// GLFW callbacks are plain C functions, so we keep the shared state here.
static Input g_input;
static Game  g_game;

// ---------------------------------------------------------------------------
//  Input callbacks. GLFW calls these from inside glfwPollEvents().
// ---------------------------------------------------------------------------
static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (key < 0 || key > GLFW_KEY_LAST) return;     // unknown keys are -1
    if (action == GLFW_PRESS) {
        g_input.keyDown[key] = true;
        g_input.keyPressed[key] = true;
    } else if (action == GLFW_RELEASE) {
        g_input.keyDown[key] = false;
    }   // GLFW_REPEAT (key held, OS auto-repeat) is ignored

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static void mouseButtonCallback(GLFWwindow*, int button, int action, int /*mods*/)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return;
    g_input.mouseDown[button] = (action == GLFW_PRESS);
    if (action == GLFW_PRESS) g_input.mousePressed[button] = true;
}

static void cursorPosCallback(GLFWwindow*, double x, double y)
{
    g_input.mousePos = glm::vec2(float(x), float(y));
}

static void scrollCallback(GLFWwindow*, double /*xoffset*/, double yoffset)
{
    g_input.scrollY += float(yoffset);
}

// Called when the window's framebuffer (the pixels we draw into) changes size.
static void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    // glViewport maps OpenGL's -1..+1 range to this pixel rectangle.
    glViewport(0, 0, width, height);
    g_game.onResize(width, height);
}

int main()
{
    // ---- 1. Initialise GLFW and ask for an OpenGL 3.3 core context ----
    if (!glfwInit()) { std::cerr << "Failed to init GLFW\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // modern GL only
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // required on macOS
#endif

    // ---- 2. Create the window. Its OpenGL context becomes "current" ----
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Survivors starter", nullptr, nullptr);
    if (!window) { std::cerr << "Failed to create window\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);   // V-sync: wait for the monitor refresh, avoids tearing

    // ---- 3. Load OpenGL function pointers with GLAD ----
    // OpenGL functions live in the graphics driver; GLAD looks them up for us.
    // Every gl* call before this line would crash.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL with GLAD\n";
        return 1;
    }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER) << "\n";

    // ---- 4. Register input callbacks ----
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // ---- 5. Global OpenGL state ----
    // Alpha blending: mix a pixel's colour with what's already on screen
    // using its alpha (transparency). Needed for round sprites and fades.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (!g_game.init()) { std::cerr << "Game init failed\n"; return 1; }

    // On high-DPI screens (Retina) the framebuffer can be bigger than the
    // window, so ask for the real size instead of assuming 1280x720.
    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    framebufferSizeCallback(window, fbW, fbH);

    // ---- 6. The game loop ----
    double lastTime = glfwGetTime();
    double titleTimer = 0.0;
    while (!glfwWindowShouldClose(window)) {
        // Delta time: how long the previous frame took, in seconds.
        double now = glfwGetTime();
        float dt = float(now - lastTime);
        lastTime = now;
        if (dt > 0.1f) dt = 0.1f;   // avoid huge jumps after dragging the window, breakpoints...

        // Process OS events -> our callbacks fill g_input.
        glfwPollEvents();

        // Mouse coords are in WINDOW units; pass the window size to match.
        int winW, winH;
        glfwGetWindowSize(window, &winW, &winH);
        g_game.update(dt, g_input, glm::vec2(float(winW), float(winH)));
        g_input.endFrame();

        // Clear the screen, then draw the new frame.
        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        g_game.render();

        // Double buffering: we drew into a hidden "back" buffer; now show it.
        glfwSwapBuffers(window);

        // Updating the title every frame is slow on some systems; 4x a second is plenty.
        titleTimer += dt;
        if (titleTimer > 0.25) { glfwSetWindowTitle(window, g_game.statusText()); titleTimer = 0.0; }
    }

    // ---- 7. Clean up ----
    g_game.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
