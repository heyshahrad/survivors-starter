#pragma once
// =============================================================================
//  Game: all the game state and logic. main.cpp only creates the window and
//  calls update() and render() every frame.
// =============================================================================
#include <random>
#include <vector>
#include <glm/glm.hpp>
#include "Camera2D.h"
#include "Input.h"
#include "SpriteRenderer.h"
#include "Texture.h"

struct Player {
    glm::vec2 pos{0.0f, 0.0f};
    float speed    = 6.0f;   // world units per second
    float radius   = 0.5f;   // for collisions (sprite is 1x1 units)
    float facing   = 0.0f;   // angle in radians, used to rotate the sprite
    int   hp       = 100;
};

// ---------------------------------------------------------------------------
//  Step 5: enemies. They walk straight at the player.
// ---------------------------------------------------------------------------
struct Enemy {
    glm::vec2 pos{0.0f};
    float speed  = 2.5f;
    float radius = 0.45f;
    int   hp     = 3;
    float hitFlash = 0.0f;   // > 0 for a moment after being hit: drawn red
};

// ---------------------------------------------------------------------------
//  Step 6: projectiles fired by the player's weapon.
// ---------------------------------------------------------------------------
struct Projectile {
    glm::vec2 pos{0.0f};
    glm::vec2 vel{0.0f};     // direction * speed
    float lifetime = 2.0f;   // seconds left before it disappears
    float radius   = 0.2f;
};

class Game {
public:
    bool init();
    void shutdown();

    void update(float dt, const Input& input, glm::vec2 windowSizePx);
    void render();

    void onResize(int widthPx, int heightPx);

    // Text for the window title (we have no text rendering yet, so the title
    // bar is an easy place to show HP / kills / time).
    const char* statusText() const { return m_status; }

private:
    void updatePlayer(float dt, const Input& input, glm::vec2 windowSizePx);
    void spawnEnemies(float dt);       // step 5
    void updateEnemies(float dt);      // step 5
    void updateWeapon(float dt);       // step 6
    void updateProjectiles(float dt);  // step 6
    void handleCollisions();           // step 6/7
    void reset();                      // step 7
    void fireAt(glm::vec2 target);     // shoots one projectile from the player

    SpriteRenderer m_renderer;
    Camera2D       m_camera;

    Texture m_texPlayer, m_texEnemy, m_texProjectile, m_texGround;

    Player                  m_player;
    std::vector<Enemy>      m_enemies;
    std::vector<Projectile> m_projectiles;

    glm::vec2 m_mouseWorld{0.0f};  // mouse position in world units (for aiming)
    float m_time      = 0.0f;      // seconds since start
    float m_spawnTimer = 0.0f;     // seconds until the next enemy appears
    float m_fireTimer  = 0.0f;     // seconds until the weapon can auto-fire again
    float m_hurtTimer  = 0.0f;     // > 0 = player just got hit and can't be hurt yet
    int   m_kills     = 0;
    bool  m_gameOver  = false;
    char  m_status[128] = "";

    // Random number generator for spawn positions. Seeded once in init().
    std::mt19937 m_rng;
};
