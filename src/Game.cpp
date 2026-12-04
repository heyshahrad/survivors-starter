#include "Game.h"

#include <algorithm>   // std::remove_if
#include <cmath>
#include <cstdio>
#include <iostream>

bool Game::init()
{
    if (!m_renderer.init()) return false;

    // load() returns false if a file is missing, but still makes a fallback
    // checkerboard texture, so the game keeps running either way.
    m_texPlayer.load    (ASSETS_DIR "textures/player.png");
    m_texEnemy.load     (ASSETS_DIR "textures/enemy.png");
    m_texProjectile.load(ASSETS_DIR "textures/projectile.png");
    m_texGround.load    (ASSETS_DIR "textures/ground.png", /*repeat=*/true);

    // Seed the random generator with a "truly random" number from the OS,
    // so every run spawns enemies in different places.
    m_rng.seed(std::random_device{}());

    reset();
    return true;
}

void Game::shutdown()
{
    m_texPlayer.destroy();
    m_texEnemy.destroy();
    m_texProjectile.destroy();
    m_texGround.destroy();
    m_renderer.destroy();
}

void Game::onResize(int widthPx, int heightPx)
{
    if (heightPx > 0) m_camera.aspect = float(widthPx) / float(heightPx);
}

// =============================================================================
//  UPDATE: game logic. Runs once per frame. `dt` = seconds since last frame.
//  Multiply every speed by dt so the game runs the same at 30 or 300 FPS.
// =============================================================================
void Game::update(float dt, const Input& input, glm::vec2 windowSizePx)
{
    // ---- Camera zoom with the mouse wheel (an example of a mouse event) ----
    if (input.scrollY != 0.0f) {
        m_camera.viewHeight *= std::pow(0.9f, input.scrollY);   // wheel up = zoom in
        m_camera.viewHeight = glm::clamp(m_camera.viewHeight, 8.0f, 60.0f);
    }

    // ---- Step 7: restart ----
    // R starts a new run, but only once the current one is over.
    if (m_gameOver && input.keyPressed[GLFW_KEY_R]) reset();

    // While the game is over the world is frozen: we skip all the updates
    // below, but still draw the last frame (with a dark overlay, see render()).
    if (!m_gameOver) {
        m_time += dt;

        updatePlayer(dt, input, windowSizePx);
        spawnEnemies(dt);
        updateEnemies(dt);
        updateWeapon(dt);
        updateProjectiles(dt);
        handleCollisions();

        // The camera follows the player smoothly. This changes the VIEW matrix,
        // which moves everything on screen: the "moving camera" requirement.
        m_camera.follow(m_player.pos, dt);
    }

    std::snprintf(m_status, sizeof(m_status),
                  "Survivors | HP %d | Kills %d | Time %.0fs%s",
                  m_player.hp, m_kills, m_time, m_gameOver ? " | GAME OVER - press R" : "");
}

void Game::updatePlayer(float dt, const Input& input, glm::vec2 windowSizePx)
{
    // ---- Keyboard: WASD / arrow keys build a direction vector ----
    glm::vec2 dir(0.0f);
    if (input.keyDown[GLFW_KEY_W] || input.keyDown[GLFW_KEY_UP])    dir.y += 1.0f;
    if (input.keyDown[GLFW_KEY_S] || input.keyDown[GLFW_KEY_DOWN])  dir.y -= 1.0f;
    if (input.keyDown[GLFW_KEY_D] || input.keyDown[GLFW_KEY_RIGHT]) dir.x += 1.0f;
    if (input.keyDown[GLFW_KEY_A] || input.keyDown[GLFW_KEY_LEFT])  dir.x -= 1.0f;

    // Normalize so moving diagonally isn't ~1.41x faster than straight.
    if (glm::length(dir) > 0.0f) dir = glm::normalize(dir);
    m_player.pos += dir * m_player.speed * dt;

    // ---- Mouse: the player sprite rotates to look at the cursor ----
    m_mouseWorld = m_camera.screenToWorld(input.mousePos, windowSizePx);
    glm::vec2 toMouse = m_mouseWorld - m_player.pos;
    if (glm::length(toMouse) > 0.001f)
        m_player.facing = std::atan2(toMouse.y, toMouse.x);   // angle of the vector

    // ---- Step 4: mouse click = an extra shot straight at the cursor ----
    // mousePressed is true for ONE frame per click, so holding the button
    // does not fire a stream of bullets; you have to click again.
    if (input.mousePressed[GLFW_MOUSE_BUTTON_LEFT])
        fireAt(m_mouseWorld);

    // Count down the "just got hit" timer (see handleCollisions).
    if (m_hurtTimer > 0.0f) m_hurtTimer -= dt;
}

// -----------------------------------------------------------------------------
//  Step 5: spawn enemies just outside the visible area.
// -----------------------------------------------------------------------------
void Game::spawnEnemies(float dt)
{
    // A countdown timer: subtract the frame time, act when it reaches zero.
    m_spawnTimer -= dt;
    if (m_spawnTimer > 0.0f) return;

    // Time between spawns shrinks as the run goes on, so the game gets harder:
    // 1.0 s at the start, 0.5 s after 50 s, never faster than one every 0.15 s.
    float interval = std::max(0.15f, 1.0f - m_time * 0.01f);
    m_spawnTimer = interval;

    // Pick a random direction (an angle from 0 to 2*pi) ...
    std::uniform_real_distribution<float> randomAngle(0.0f, 6.2831853f);
    float a = randomAngle(m_rng);

    // ... and a distance just past the corner of the screen. halfW/halfH is
    // half the visible area; the length of (halfW, halfH) is the distance
    // from the centre to a corner, so +1 is always off-screen.
    float halfH = m_camera.viewHeight * 0.5f;
    float halfW = halfH * m_camera.aspect;
    float r = glm::length(glm::vec2(halfW, halfH)) + 1.0f;

    Enemy e;
    // cos/sin of an angle give a point on a circle of radius 1; times r
    // makes it a circle of radius r around the player.
    e.pos = m_player.pos + glm::vec2(std::cos(a), std::sin(a)) * r;
    // Later enemies are a bit faster (but never faster than the player).
    e.speed = std::min(2.5f + m_time * 0.02f, 5.0f);
    m_enemies.push_back(e);
}

// -----------------------------------------------------------------------------
//  Step 5: move every enemy toward the player.
// -----------------------------------------------------------------------------
void Game::updateEnemies(float dt)
{
    for (Enemy& e : m_enemies) {          // Enemy& = change the real enemy, not a copy
        glm::vec2 d = m_player.pos - e.pos;   // vector from the enemy to the player
        if (glm::length(d) > 0.001f)
            e.pos += glm::normalize(d) * e.speed * dt;

        if (e.hitFlash > 0.0f) e.hitFlash -= dt;
    }

    // Enemies would all pile up on the same spot. Gently push apart any two
    // that overlap, so the horde spreads into a crowd. (Checking every pair
    // is O(n^2), which is fine for a few hundred enemies.)
    for (size_t i = 0; i < m_enemies.size(); ++i) {
        for (size_t j = i + 1; j < m_enemies.size(); ++j) {
            glm::vec2 d = m_enemies[j].pos - m_enemies[i].pos;
            float dist = glm::length(d);
            float minDist = m_enemies[i].radius + m_enemies[j].radius;
            if (dist > 0.001f && dist < minDist) {
                // Move each one half of the overlap, in opposite directions.
                glm::vec2 push = (d / dist) * (minDist - dist) * 0.5f;
                m_enemies[i].pos -= push;
                m_enemies[j].pos += push;
            }
        }
    }
}

// -----------------------------------------------------------------------------
//  Fire one projectile from the player toward a point in the world.
//  Used by the auto-weapon (nearest enemy) and by the mouse click (cursor).
// -----------------------------------------------------------------------------
void Game::fireAt(glm::vec2 target)
{
    glm::vec2 d = target - m_player.pos;
    if (glm::length(d) < 0.001f) return;   // target is on top of us: no direction

    Projectile p;
    p.pos = m_player.pos;
    p.vel = glm::normalize(d) * 14.0f;     // 14 world units per second
    m_projectiles.push_back(p);
}

// -----------------------------------------------------------------------------
//  Step 6: an auto-firing weapon. Every 0.4 s it shoots at the nearest enemy.
// -----------------------------------------------------------------------------
void Game::updateWeapon(float dt)
{
    m_fireTimer -= dt;
    if (m_fireTimer > 0.0f) return;

    // Find the nearest enemy: loop over all of them, remember the closest.
    const float range = 14.0f;     // don't waste shots on enemies far off-screen
    const Enemy* nearest = nullptr;
    float bestDist = range;
    for (const Enemy& e : m_enemies) {
        float dist = glm::distance(m_player.pos, e.pos);
        if (dist < bestDist) {
            bestDist = dist;
            nearest = &e;
        }
    }

    // Nobody in range: keep the weapon ready (timer stays at 0) and try next frame.
    if (!nearest) return;

    fireAt(nearest->pos);
    m_fireTimer = 0.4f;
}

// -----------------------------------------------------------------------------
//  Step 6: move projectiles, count down their lifetime, remove dead ones.
// -----------------------------------------------------------------------------
void Game::updateProjectiles(float dt)
{
    for (Projectile& p : m_projectiles) {
        p.pos += p.vel * dt;
        p.lifetime -= dt;
    }

    // Erase-remove idiom: remove_if moves the dead projectiles to the end of
    // the vector and returns where they start; erase then cuts them off.
    // (Erasing one by one inside the loop above would break the loop.)
    m_projectiles.erase(std::remove_if(m_projectiles.begin(), m_projectiles.end(),
                            [](const Projectile& p) { return p.lifetime <= 0.0f; }),
                        m_projectiles.end());
}

// -----------------------------------------------------------------------------
//  Step 6/7: collisions. Everything is a circle, so two things touch when the
//  distance between their centres is less than the sum of their radii.
// -----------------------------------------------------------------------------
void Game::handleCollisions()
{
    // ---- Projectile vs enemy ----
    for (Projectile& p : m_projectiles) {
        for (Enemy& e : m_enemies) {
            if (e.hp <= 0) continue;   // already dead this frame, skip it
            if (glm::distance(p.pos, e.pos) < p.radius + e.radius) {
                e.hp -= 1;
                e.hitFlash = 0.1f;     // flash red for 0.1 s (see render)
                p.lifetime = 0.0f;     // the projectile is used up...
                break;                 // ...so it can't hit a second enemy
            }
        }
    }

    // Count the enemies that just died, then remove them (erase-remove again).
    for (const Enemy& e : m_enemies)
        if (e.hp <= 0) m_kills++;
    m_enemies.erase(std::remove_if(m_enemies.begin(), m_enemies.end(),
                        [](const Enemy& e) { return e.hp <= 0; }),
                    m_enemies.end());
    // Used-up projectiles are removed next frame by updateProjectiles.

    // ---- Enemy vs player ----
    // After a hit the player is invulnerable for a short time (m_hurtTimer),
    // otherwise touching one enemy would remove HP 60 times per second.
    if (m_hurtTimer > 0.0f) return;
    for (const Enemy& e : m_enemies) {
        if (glm::distance(e.pos, m_player.pos) < e.radius + m_player.radius) {
            m_player.hp -= 10;
            m_hurtTimer = 0.5f;
            if (m_player.hp <= 0) {
                m_player.hp = 0;
                m_gameOver = true;
            }
            break;   // one hit per invulnerability window is enough
        }
    }
}

// Step 7: put the whole game back to its starting state.
void Game::reset()
{
    m_player = Player{};
    m_enemies.clear();
    m_projectiles.clear();
    m_time = 0.0f;
    m_spawnTimer = 1.0f;    // a 1 second breather before the first enemy
    m_fireTimer = 0.0f;
    m_hurtTimer = 0.0f;
    m_kills = 0;
    m_gameOver = false;
    m_camera.position = m_player.pos;
}

// =============================================================================
//  RENDER: draw everything. Order matters: things drawn later appear on top
//  (painter's algorithm), so draw ground -> enemies -> projectiles -> player.
// =============================================================================
void Game::render()
{
    m_renderer.begin(m_camera.view(), m_camera.projection());

    // ---- Ground: ONE huge quad whose texture repeats many times ----
    // We centre it on the camera (snapped to whole tiles) so the player can
    // never walk off its edge, while the grass still looks fixed to the world.
    const float tile = 2.0f;                        // world units per texture repeat
    const float groundSize = 200.0f;
    glm::vec2 snapped = glm::floor(m_camera.position / tile) * tile;
    m_renderer.drawSprite(m_texGround, snapped, glm::vec2(groundSize), 0.0f,
                          glm::vec4(1.0f), glm::vec2(groundSize / tile));

    // ---- Enemies ----
    // The tint multiplies the texture colour: (1, 0.3, 0.3) keeps the red
    // channel and darkens green and blue, so a freshly hit enemy looks red.
    for (const Enemy& e : m_enemies) {
        glm::vec4 tint = (e.hitFlash > 0.0f) ? glm::vec4(1.0f, 0.3f, 0.3f, 1.0f)
                                             : glm::vec4(1.0f);
        m_renderer.drawSprite(m_texEnemy, e.pos, glm::vec2(e.radius * 2.0f), 0.0f, tint);
    }

    // ---- Projectiles (spinning, just for looks: rotation = time) ----
    for (const Projectile& p : m_projectiles)
        m_renderer.drawSprite(m_texProjectile, p.pos, glm::vec2(p.radius * 2.0f), m_time * 10.0f);

    // ---- Player (rotated toward the mouse) ----
    // While invulnerable after a hit, the player blinks: half transparent and
    // red every other 0.1 s. Common game feedback for "you got hurt".
    glm::vec4 playerTint(1.0f);
    if (m_hurtTimer > 0.0f && int(m_hurtTimer * 10.0f) % 2 == 0)
        playerTint = glm::vec4(1.0f, 0.4f, 0.4f, 0.5f);
    m_renderer.drawSprite(m_texPlayer, m_player.pos, glm::vec2(m_player.radius * 2.0f),
                          m_player.facing, playerTint);

    // ---- Step 7: game over screen ----
    // We have no text rendering, so: a huge black quad at 60% opacity over
    // everything darkens the frozen world, and the window title says
    // "GAME OVER - press R" (see update()). Any texture works here because
    // the black tint multiplies its colour to 0.
    if (m_gameOver)
        m_renderer.drawSprite(m_texGround, m_camera.position, glm::vec2(1000.0f), 0.0f,
                              {0.0f, 0.0f, 0.0f, 0.6f});
}
