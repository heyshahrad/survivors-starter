#pragma once
// =============================================================================
//  Input: a snapshot of keyboard + mouse state that the game reads each frame.
//
//  GLFW reports input through CALLBACKS (functions it calls when something
//  happens). main.cpp registers those callbacks and writes into this struct.
//  The game then just asks "is W held?" or "was the left button clicked?".
//
//  "down"    = held right now (good for movement)
//  "pressed" = went down THIS frame only (good for one-shot actions: restart,
//              pause, fire a single bullet). Cleared at the end of every frame.
// =============================================================================
#include <glad/glad.h>    // glad must come before GLFW, always
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

struct Input {
    bool keyDown[GLFW_KEY_LAST + 1]    = {};
    bool keyPressed[GLFW_KEY_LAST + 1] = {};

    bool mouseDown[GLFW_MOUSE_BUTTON_LAST + 1]    = {};
    bool mousePressed[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    glm::vec2 mousePos{0.0f};   // in window pixels, origin top-left
    float scrollY = 0.0f;       // wheel movement this frame

    // Called once per frame AFTER the game has read the input.
    void endFrame()
    {
        for (bool& k : keyPressed)   k = false;
        for (bool& b : mousePressed) b = false;
        scrollY = 0.0f;
    }
};
