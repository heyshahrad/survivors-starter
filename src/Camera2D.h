#pragma once
// =============================================================================
//  Camera2D: an orthographic (no perspective) camera for a top-down game.
//
//  Two matrices:
//   * PROJECTION: decides how many world units fit on screen. We say
//     "the screen shows `viewHeight` world units vertically", and the width
//     follows from the window's aspect ratio, so nothing gets stretched.
//   * VIEW: the camera's position. OpenGL has no real camera; instead we move
//     the WHOLE WORLD the opposite way. Camera at (100, 50) == translate the
//     world by (-100, -50).
// =============================================================================
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Camera2D {
    glm::vec2 position{0.0f, 0.0f};  // world point at the centre of the screen
    float viewHeight = 20.0f;        // world units visible from bottom to top (zoom)
    float aspect     = 16.0f / 9.0f; // window width / height, updated on resize

    // Smoothly move toward a target (e.g. the player). `stiffness` higher = snappier.
    // Using 1 - exp(-k*dt) keeps the motion the same at any frame rate.
    void follow(glm::vec2 target, float dt, float stiffness = 8.0f)
    {
        float t = 1.0f - std::exp(-stiffness * dt);
        position += (target - position) * t;
    }

    glm::mat4 projection() const
    {
        float halfH = viewHeight * 0.5f;
        float halfW = halfH * aspect;
        // glm::ortho(left, right, bottom, top, near, far). It maps that box
        // to OpenGL's -1..+1 range. Y points UP, like in maths.
        return glm::ortho(-halfW, halfW, -halfH, halfH, -1.0f, 1.0f);
    }

    glm::mat4 view() const
    {
        // Move the world opposite to the camera.
        return glm::translate(glm::mat4(1.0f), glm::vec3(-position, 0.0f));
    }

    // Convert a mouse position in window pixels (origin top-left, Y down) into
    // world coordinates. Useful for aiming at the mouse.
    glm::vec2 screenToWorld(glm::vec2 mousePx, glm::vec2 windowSizePx) const
    {
        // 1. pixels -> normalized device coords (-1..+1, Y up)
        glm::vec2 ndc;
        ndc.x = (mousePx.x / windowSizePx.x) * 2.0f - 1.0f;
        ndc.y = 1.0f - (mousePx.y / windowSizePx.y) * 2.0f;
        // 2. undo projection and view (the inverse matrix goes clip -> world)
        glm::mat4 inv = glm::inverse(projection() * view());
        glm::vec4 world = inv * glm::vec4(ndc, 0.0f, 1.0f);
        return glm::vec2(world);
    }
};
