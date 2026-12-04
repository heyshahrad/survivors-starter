# Survivors (OpenGL 3.3, C++17)

A small, heavily commented top-down "survive the horde" game. Every gameplay
function in `src/Game.cpp` is marked with the roadmap step it belongs to (step 4 to 7).

How to play:

* Move the blue player with **WASD** or the arrow keys. It turns to face the **mouse**.
* Red enemies spawn just off-screen and walk toward you. They come faster and more
  often the longer you survive.
* Your weapon **fires automatically** at the nearest enemy (one shot every 0.4 s).
  **Left click** fires an extra shot straight at the cursor.
* An enemy takes 3 hits and flashes red when hit. Touching an enemy costs 10 HP;
  you then blink for half a second and can't be hurt again during that time.
* At 0 HP the world freezes and darkens: **GAME OVER**. Press **R** to start again.
* The camera smoothly follows you. The **mouse wheel** zooms in and out.
* HP, kills and time are in the window title. **Esc** quits.

## Requirements checklist (for the assignment)

| Requirement | Where it is |
|---|---|
| Keyboard events | `keyCallback` in `src/main.cpp`, used in `Game::updatePlayer` |
| Mouse events | `cursorPosCallback`, `mouseButtonCallback`, `scrollCallback` in `src/main.cpp` |
| Geometric transformations | Model matrix in `SpriteRenderer::drawSprite`, view and projection in `src/Camera2D.h` |
| Moving camera | `Camera2D::follow` and `Camera2D::view` |
| Textured placeholder objects | `assets/textures/*.png`, loaded in `src/Texture.cpp` |
| Playable, minimal logic | `src/Game.cpp`: `spawnEnemies`, `updateEnemies` (step 5), `updateWeapon`, `updateProjectiles`, `handleCollisions` (step 6), HP, game over overlay and **R** restart in `update`/`render`/`reset` (step 7) |

## Building

You need **CMake 3.16 or newer** (CMake 4.x works too) and a **C++17 compiler**.
All libraries (GLFW, GLM, GLAD, stb_image) are bundled in `external/`, so there is
nothing to download and no git needed.

### Windows (Visual Studio 2022)

1. Install Visual Studio with the "Desktop development with C++" workload. It includes CMake.
2. Unzip the project somewhere with a short path, e.g. `C:\dev\survivors-starter`.
3. Open Visual Studio, choose **Open a local folder**, and pick that folder.
4. Wait for "CMake generation finished" in the Output panel.
5. Pick `survivors.exe` as the startup item at the top and press **F5**.

If an earlier configure failed, close Visual Studio and delete the `out` folder (and `build`
if you have one) inside the project, then open it again. Or use **Project > Delete Cache and Reconfigure**.

Or from a "Developer PowerShell for VS":

```
cmake -S . -B build
cmake --build build --config Debug
.\build\Debug\survivors.exe
```

### macOS

```
xcode-select --install          # compilers, once
brew install cmake              # if you don't have it
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
./build/survivors
```

macOS prints "OpenGL is deprecated" warnings. They are harmless: OpenGL 3.3 still works on every Mac, including Apple Silicon.

### Linux (Ubuntu/Debian)

```
sudo apt install build-essential cmake git \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
./build/survivors
```

Fedora: `sudo dnf install cmake gcc-c++ libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel`.

### CLion / VS Code

Open the folder. Both detect `CMakeLists.txt` automatically (VS Code needs the "CMake Tools" extension).

> Shaders and textures are loaded from the `assets/` folder by absolute path (set in
> `CMakeLists.txt` as `ASSETS_DIR`), so the game finds them whatever folder you run it from.
> If you move the project folder, re-run the `cmake -S . -B build` step.

## Project layout

```
CMakeLists.txt          build script (everything is bundled, no downloads)
assets/
  shaders/sprite.vert   vertex shader: applies model, view, projection matrices
  shaders/sprite.frag   fragment shader: samples the texture, applies tint
  textures/*.png        placeholder art (64x64), replace freely
external/
  glfw/                 GLFW 3.4 source (window + input)
  glm/                  GLM 1.0.1 headers (math)
  glad/                 OpenGL 3.3 core function loader (generated)
  stb/stb_image.h       PNG/JPG loader
src/
  main.cpp              window, OpenGL setup, input callbacks, game loop
  Input.h               keyboard/mouse state the game reads each frame
  Game.h / Game.cpp     game state, update() and render(): all the gameplay
  SpriteRenderer.*      one quad on the GPU + drawSprite()
  Camera2D.h            orthographic camera, follow, screen-to-world
  Shader.*              compile/link shaders, set uniforms
  Texture.*             load an image and upload it to the GPU
  stb_image_impl.cpp    compiles stb_image once (don't touch)
```

## How a frame gets drawn (the pipeline, short version)

**Once, at startup (`SpriteRenderer::init`)**

1. We describe a 1x1 square (a *quad*) as 4 corners. Each corner has a position (x, y) and a
   texture coordinate (u, v).
2. `glBufferData` copies those numbers into a **VBO** (vertex buffer object) in GPU memory.
   An **EBO** stores the indices `0,1,2, 2,3,0`, which turn the 4 corners into 2 triangles.
3. `glVertexAttribPointer` tells the GPU how to read one vertex: "location 0 is 2 floats
   (position), location 1 is 2 floats (UV)". A **VAO** remembers all of this, so drawing later
   is a single `glBindVertexArray`.
4. The **shader program** (vertex + fragment shader, in GLSL) is compiled and linked.
5. Each **texture** is loaded from PNG with stb_image and uploaded with `glTexImage2D`.

**Every frame (`main` loop, then `Game::render`)**

1. `glClear` wipes the screen.
2. For each sprite, `drawSprite` builds a **model matrix** (`translate * rotate * scale`),
   sends it with the camera's **view** and **projection** matrices as *uniforms*, binds the
   texture and calls `glDrawElements`.
3. The **vertex shader** runs for each corner:
   `gl_Position = projection * view * model * position`.
   * *model*: unit square, then sized, rotated and placed in the world.
   * *view*: the world shifted opposite to the camera, so the camera appears to move.
   * *projection* (orthographic): world units squeezed into the -1..+1 box the GPU draws.
4. The GPU fills the triangles (*rasterization*), interpolating the UVs across them.
5. The **fragment shader** runs for each covered pixel: it reads the texture at that UV,
   multiplies by the tint, and alpha blending mixes it with what is already there.
6. `glfwSwapBuffers` shows the finished image (double buffering).

Coordinates: everything is in **world units**, not pixels. The camera shows 20 units
vertically (`Camera2D::viewHeight`), the player is 1 unit wide, and Y points **up**.

## How the gameplay works (`src/Game.cpp`)

Each frame `Game::update` calls these in order (skipped while the game is over):

* **Step 4: mouse action.** `updatePlayer` moves the player, turns it toward the cursor
  and, on a left click (`input.mousePressed`, true for one frame only), calls `fireAt(m_mouseWorld)`.
* **Step 5: enemies.** `spawnEnemies` uses a countdown timer whose interval shrinks with
  `m_time` (1 s at the start, down to 0.15 s). It picks a random angle and spawns the enemy on a
  circle just past the screen corner: `player + (cos a, sin a) * r`. `updateEnemies` moves each
  enemy along `normalize(player - enemy)` and gently pushes overlapping enemies apart.
* **Step 6: weapon and hits.** `updateWeapon` finds the nearest enemy within range and fires at
  it every 0.4 s. `updateProjectiles` moves projectiles (`pos += vel * dt`), counts down their
  lifetime and removes dead ones with the erase-remove idiom. `handleCollisions` treats
  everything as a circle (`distance(a, b) < ra + rb`): a projectile removes 1 HP from the enemy it
  hits, enemies at 0 HP are removed and counted as kills.
* **Step 7: rules.** An enemy touching the player removes 10 HP, then `m_hurtTimer` makes the
  player invulnerable for 0.5 s. At 0 HP `m_gameOver` is set: `update` stops moving the world,
  `render` draws a black 60% transparent quad over everything, and **R** calls `reset()`.

Feedback uses the `tint` argument of `drawSprite`: enemies flash red when hit, and the player
blinks red and half transparent while invulnerable.

Ideas to extend it: XP gems that enemies drop, a level-up that adds a second weapon,
different enemy types (fast and weak, slow and tough), or a high score.

## Troubleshooting

* **Magenta/black checkerboard instead of a sprite:** a texture file wasn't found. Check the console message.
* **Black screen, "Could not open ... sprite.vert":** the assets path is wrong. Re-run the CMake configure step.
* **"Failed to create window" on an old laptop or VM:** the GPU driver doesn't support OpenGL 3.3. Update the driver.
  In a VM, enable 3D acceleration.
* **Linux, "RandR headers not found":** install the `libx...-dev` packages listed above.
