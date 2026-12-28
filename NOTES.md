# Notes of the project

What we learned from the assignment, the engine, the labs and the old repo, and the plan built on it.
For the team. This file stays outside the submission folder. The requirement numbers (R1 to R118) are in `REQUIREMENTS.md`.

**The plan was approved on 27 December 2026. Sections 11, 12, 14 and 15 describe what was really built; section 13 is still the approved plan.**

Short names used below:

- `OLD` = `/home/mihnea-rafael/repos/Total-Drama-Island-The-Final-Challenge---Project-ECG`
- `COURSE` = `/home/mihnea-rafael/Documents/University/Year 3/Semester 1/Computer Graphics`
- `DOWNLOADS` = `/home/mihnea-rafael/Downloads`

## 0. Checklist: everything the team asked for

Taken from every message of 27 December 2026. `[x]` = done and tested, `[~]` = built but must be tested again after the last changes, `[ ]` = open.
The 118 rows of `REQUIREMENTS.md` come on top of this list and always win if something disagrees.

**Rules that are always true**

- The v2 PDF is the law, the older PDF is ignored. Nothing is skipped, shortened or reinterpreted. If something is unclear: ask.
- No crash, no game-breaking bug. Nothing deprecated, checked by a strict 3.3 core context, by compiler warnings and by a search.
- Code close to the labs, short functions, one comment line above each, the lab named where it comes from, math explained in one sentence.
- Only C++, shaders, project files, art and `.md` files in the repo. No Python, no scripts of our own.
- Only Gwen and Duncan. The 2D part, the old 3D version, the labs and the original baseline are never changed.
- Commits on the branch `game-3d`. It was pushed to GitHub on 27 December, because the whole team needs it. Test code, `NOTES.md` and `REQUIREMENTS.md` stay outside the submission.
- Extras are welcome if they are cool and need little code: sprint, double jump, marshmallows and rank, hearts, idol, moving traps, random recipe.

**The game**

- [x] Six tasks in a fixed order, shown one by one, each only near its place
- [x] Three long trials with many kinds of traps, checkpoints and catapults; the terrain was rebuilt for them
- [x] Traps far enough apart, not possible to jump over two rows or over the cannons; dodging needs reflexes
- [x] A cannon stops shooting at a player who has passed it
- [x] Hitboxes exact to the smallest detail, no invisible walls, nobody floats (roofs, rocks, logs, boats, platforms)
- [x] Each of the three trials has its own colors and designs of the traps: wood, sea, ice; the house has kitchen tools
- [x] Many decorations, so that the big island looks amazing (also R84: 2 points for good looks): `Scene/scenery`
- [x] Bigger house for Chef (six rooms), longer list of ingredients (ten), more obstacles there (seven kinds of traps)
- [x] E takes the flag (from 3.5 m) and works at the catapult (from 6 m), touching the flag still works
- [x] The gates of the lagoon and of the mountain stay closed until it is their turn, with a hint in front of them
- [x] Menu in the style of the game: the camp in the evening, the logo of the poster, picture cards for the campers, wooden planks as buttons
- [x] Fewer details on the map: no falling leaves, snow or fireflies, fewer plants and decorations
- [x] The levels make sense, are challenging but fair, and fun: bots with 5% mistakes win every trial, and the team played it and said that it is good

**Tests (Step 3 of the first message)**

- [x] At least one test or visual check for every row of `REQUIREMENTS.md`
- [x] Bot plays whole games; random input; bad input; seeds are logged; thousands of games
- [x] Every way to win, lose and restart, many times in a row; same rules as the 2D part
- [x] Every bug of the old 3D version (section 8) is not in the new one
- [x] Many keys at once, opposite keys, spamming, keys during loading, during flights and after the end
- [x] Collisions at high speed, in corners, at the edge of the map, with several objects; nobody gets stuck or falls out
- [x] 10 to 240 frames per second, a long freeze; resize, minimise, switch away
- [x] Long sessions: crashes, memory, slowdown, NaN
- [x] Clean Debug and Release builds from a fresh copy; Windows build
- [x] Test loop with agents of different models, until 3 full rounds in a row find nothing new, with new scenarios each time
- [x] Every fixed bug has its own test; no test is weakened or deleted to pass

**After that**

- [x] Bonuses, each after a saved working copy: octree (R111), Gerstner water with explanation (R112, R113), skybox (R115). For R114 the team chooses what to show (`REPORT.md`, section 3)
- [x] Step 4: read the PDF from page 1 like the teacher, look at every submitted file once more
- [x] `REQUIREMENTS.md`: a status for every row. Final report with proof, file and function for each number
- [x] README: how to run, controls, files, labs, libraries, AI art, water explanation. 10-minute checklist for the team
- [ ] Somebody of the team builds the project in Visual Studio 2022 on Windows (not possible on this laptop)
- [x] Tell the team when the version is ready to play, then go on testing in a separate copy

## 1. Decisions already made

- Only the v2 PDF counts. The older PDF that looks like it is ignored.
- Only Gwen and Duncan. Maria and Mihnea are not in the 3D game.
- If the sources disagree: v2 PDF, then baseline, then labs, then old repo.
- The 2D part, the old 3D version, the labs and the original baseline are never changed.
- Only what is important, close to the lab and course materials, without a huge amount of code.
- The story: six tasks in a fixed order.
- Extras of the newer README are in if they are cool and cheap: sprint, double jump, marshmallows and a final rank, heart pickups, the immunity idol, moving traps, rafts, random recipe order.
- Falling into water costs a full heart, Chef's touch half a heart.
- The engine changes B1 to B9 are allowed, in our copy.
- One commit per finished step, on the branch `game-3d`. Pushed on 27 December, when the team asked for it.
- AI help with code: the team decided yes. v2 only says that AI is allowed for art (R28); it has no sentence against AI for code.

## 2. Where everything is

| Material | Path |
| --- | --- |
| Assignment | `DOWNLOADS/v2.pdf` (7 pages) |
| Baseline | `DOWNLOADS/GameEngine.zip`. The same file is in `COURSE/Labs/Original zips/`, and unpacked in `COURSE/Labs/Lab 10 - GameEngine (unmodified download)/` |
| Not the baseline | `COURSE/Project - 3D RPG Game/GameEngine (project working copy, started from Lab 10)/`: it already has changes (Lab 10 homework) |
| Lab PDFs | `DOWNLOADS/Lab1_ACG.pdf` to `Lab5_ACG.pdf`, `Lab6_CG.pdf`, `Lab7_ACG.pdf` to `Lab10_ACG.pdf`, `Lab11_ACG_Unity.pdf`, `Lab12_ACG_Unity.pdf` |
| Lab code | `DOWNLOADS/LabN_OpenGL.zip` (Visual Studio) and `LabN_OpenGL_multiplatform.zip` for labs 1 to 7 and 9. The Visual Studio version of Lab 1 is `Lab1_ACG.zip` |
| Our own solved labs | `COURSE/Labs/Lab 06 - OpenGL multiplatform (code)/`, the same for Lab 07 and Lab 09, and the Lab 10 shaders in the project working copy above |
| Lectures | `DOWNLOADS/Graphics2-MathPrelim.pptx` to `Graphics13-3DObjectRepresentations.pptx`, `COURSE/Lectures/Lecture 01 - Introduction.pptx` |
| Syllabus | `DOWNLOADS/Elements_Of_Computer_Graphics_2026_Stanica_Iulia_Cristina.docx` |
| 2D part | `OLD`, commit `c94258a` (branch `readme-controls`). The submitted `/home/mihnea-rafael/repos/TotalDramaIsland_Part1.zip` has the same `Source` folder |
| Old 3D version | `OLD`, only as uncommitted files. Never run `git clean`, `checkout`, `stash` or `reset` there: that would destroy it |

Lab 13 has not been taught yet. Lab 12 announces its topic: animations and characters that move by themselves.

## 3. Versions

| What | Version |
| --- | --- |
| Language | C++17 (CMake file). The Visual Studio project of the original baseline sets no version, so it uses the C++14 default; ours sets C++17 |
| Project | Visual Studio 2022 (toolset v143), Win32. CMake 3.15 or newer |
| OpenGL | 3.3 core, `#version 330 core` in every shader of the baseline, the labs and the old repo |
| GLFW | 3.2.1 |
| GLEW | 1.9.0, header and DLL |
| GLM | 0.9.4.3. `glm::rotate` and `glm::perspective` take **degrees** in this version |
| freeglut | 2.8.0.1, shipped with the engine but never used |
| Dear ImGui (planned) | 1.93.1, MIT license |

The baseline, all labs and the old repo use the same library versions.

## 4. Baseline

### What each file does

| File in `GameEngine/Source` | What it gives us |
| --- | --- |
| `main.cpp` | Demo scene. W, S, A, D, R, F move the camera, the arrows rotate it, Esc closes. Passes `MVP`, `model`, `lightColor`, `lightPos`, `viewPos` to the shaders |
| `Window/window.cpp` | Window, OpenGL context, keyboard and mouse state, resize callback |
| `Camera/camera.cpp` | Position, view direction, up, right. Forward, back and `rotateOx` work. `translateUp`, `Down`, `Left`, `Right` and `rotateOy` are empty: they are the Lab 6 task |
| `Globals/globals.cpp` | The global window (800 x 800), camera, light values, `deltaTime` |
| `Model/mesh.cpp` | `Mesh` with VAO, VBO and IBO. Binds textures as `texture_diffuse1`, `texture_diffuse2`, so our samplers must have these names |
| `Model/objLoader.hpp` | Reads OBJ files |
| `Texture/textureLoader.cpp` | Reads 24-bit BMP files |
| `Shaders/shader.cpp`, `shaderLoader.cpp` | Compiles and links a shader pair |
| `Shaders/GLSL/` | `Simple*` shows a texture, `Light*` is plain white. There is no lighting. Lab 10 says: "The illumination from the previous lab is not present in the GameEngine, feel free to add it." |

Models: `cube.obj`, `plane.obj`, `sphere.obj` (radius 20), `storage_box.obj`, and `plane1.obj`, a grid of 101 x 101 points for the mountains of Lab 10 (its own heights are random, so the shader must set y).
Textures: `orange.bmp`, `rock.bmp`, `wood.bmp`.

### Changes we need (allowed)

| No. | File | Problem | Fix |
| --- | --- | --- | --- |
| B1 | `Model/objLoader.hpp` | Does not compile with GCC 13: `uintmax_t` is unknown | Add `#include <cstdint>` |
| B2 | `CMakeLists.txt:22` | The flags `-Wall -Wno-deprecated -g` come after `add_executable`, so CMake ignores them: no warnings are on. `-Wno-deprecated` would also hide what we must see | Put `-Wall -Wdeprecated -Wdeprecated-copy-dtor` before `add_executable` (Visual Studio has its own warning level), remove `-Wno-deprecated` |
| B3 | `main.cpp:3-4`, `shaderLoader.cpp:3,9,10` | `stdio.h`, `stdlib.h`, `string.h` are deprecated in C++17 (Annex D.5) | `<cstdio>`, `<cstdlib>`, `<cstring>` |
| B4 | `shader.hpp:26` | The empty destructor makes the copy in `Mesh::draw(Shader shader)` deprecated (C++17 Annex D.2) | Delete the empty destructor |
| B5 | `textureLoader.cpp:48,51` | Visual Studio reports `fopen` and `strerror` as deprecated (warning C4996) | Read the file with `std::ifstream`, as `shaderLoader.cpp` does |
| B6 | `GameEngine.vcxproj` | Release has no include path, no output folder and the wrong library (`freeglut.lib` instead of `glfw3.lib`), so it should not build. Read in the file, not tried. C++17 is not set | Make Release like Debug, set C++17, list the new files |
| B7 | `Window/window.cpp:33` | A 3.3 core context is requested only on macOS, so on Windows deprecated calls would go unnoticed | Request 3.3 core, forward compatible, everywhere, with `glewExperimental = true` (Labs 2 to 9 set it) |
| B8 | `main.cpp:1`, `shaderLoader.cpp:2`, `textureLoader.cpp:1` | `#pragma once` in a .cpp file gives a warning | Delete the line |
| B9 | `textureLoader.cpp:148` | Mipmaps are created but not used, so far textures flicker | `GL_LINEAR_MIPMAP_LINEAR`, as in Lab 7 |

B1 to B5 and B7 to B9 were tried on a scratch copy, see section 10. B6 can only be tried in Visual Studio.

### Weak points that can crash or freeze

- Minimised window: width and height become 0, the aspect ratio becomes NaN, and `glm::perspective` can stop the program.
- Started from another folder: a missing shader throws an error nobody catches.
- A broken shader or texture waits for a key in the console (`getchar`).
- A missing OBJ file ends the program (`std::terminate`).
- A broken OBJ file with a wrong vertex number can loop forever (`objLoader.hpp:521`).
- `deltaTime` has no limit: after a freeze everything jumps.
- The global `Window` closes OpenGL at exit, so no `Mesh` may be global.

## 5. Nothing deprecated

### The rule, word for word

- Page 2: "You MUST use modern OpenGL for all tasks - 2D and 3D - (this includes shaders, vbo, ibo, vao and so on). Deprecated OpenGL functions (see example below) are not allowed in your code and will lead to the loss of all (or most of) the homework's points!"
- Page 3: "You MUST keep all modern OpenGL concepts (this includes shaders, vbo, ibo, vao and so on). Deprecated OpenGL functions are not allowed in your code AND WILL LEAD TO LOSING ALL THE 25 POINTS."
- The example of wrong code: `glBegin( GL_POLYGON )`, `glColor3f`, `glVertex3f`, `glEnd`.

The official list is section E.2 of the OpenGL 3.3 core specification:
<https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf>

### What we found

| Where | Deprecated | What we use |
| --- | --- | --- |
| Baseline | No old OpenGL and no old GLSL. Only B3, B4 and B5 above | The fixes above, if allowed |
| Labs 1 to 9 | `stdio.h`, `stdlib.h`, `string.h` | `<cstdio>`, `<cstdlib>`, `<cstring>` |
| Lab 2 starter code (`main.cpp:117`, multiplatform `Source/main.cpp:125`) | Draws without a VAO | The engine's `Mesh`, which has one |
| Lab 9, Visual Studio version (`main.cpp:232, 258`), and a Lab 7 slide | `GL_QUADS` | Triangles with an index buffer, as in the multiplatform Lab 9 |
| An early draft of our 2D game (`COURSE/Labs/Original zips/Lab4 - OpenGL-3 2.zip`, `main.cpp:184`) | `glLineWidth(6.0f)`: lines wider than 1 | Not in the submitted 2D code. We draw no wide lines |
| 2D part and old 3D version | Only the three C headers (`main.cpp`, `shaderLoader.cpp`) | As above |
| GLM 0.9.4.3 | Headers that call themselves deprecated: `gtx/constants`, `reciprocal`, `epsilon`, `noise`, `random`, `ulp`, `unsigned_int` | We do not include them |
| Dear ImGui | Old names kept for compatibility | Compiled with `IMGUI_DISABLE_OBSOLETE_FUNCTIONS`, so they do not exist |

### How we check it

1. A strict 3.3 core, forward-compatible context, with `glGetError` after every frame: there the deprecated functions give errors.
2. Warnings: g++ and clang with `-Wdeprecated`, plus Microsoft's list of deprecated functions through a Windows cross-build.
3. A script that searches the code and shaders for the 782 names removed from core, the partial rules of section E.2, old GLSL, and C++ features deprecated in C++17.

## 6. Labs

| Lab | Teaches | We use it for |
| --- | --- | --- |
| 1 | Window, main loop | Already in the engine |
| 2 | VBO, VAO, IBO | `Mesh` |
| 3 | Shaders, uniforms, transforms | Every shader |
| 4 | Keyboard and mouse, resize | Controls |
| 5 | Model, view, projection, light source shader, solar system (nested transforms) | Rolling barrels, Chef, scene graph |
| 6 | Camera, `deltaTime`, `lookAt`, rotation around Ox and Oy, bonus: camera that follows a cube | Player and third-person camera |
| 7 | Textures, wrapping, mipmaps, mixing two textures | Sand, grass and rock on the terrain, every object |
| 8 | GLSL on ShaderToy | Not needed |
| 9 | Phong lighting, new pair of shaders per behaviour, bonus: spotlight | Lights |
| 10 | The engine, OBJ files, mountains with the wave formula, bonus: moving water, models made with AI | Terrain, scenes, water |
| 11 (Unity) | Hierarchy, child objects | Idea for the scene graph |
| 12 (Unity) | Colliders, triggers, gravity, UI, main menu, loading a scene | Idea for physics, tasks, menu, loading |

Mistakes in the lab code that we do not copy: Lab 9 sends `lightColor` after drawing the cubes and reads a `vec3` as a `vec4`; some slides use `glm::radians`, but this GLM version wants degrees.

**Not covered by the labs in OpenGL:** GUI, inventory, save and load, the follower, 3D collisions, loading screen, several lights at once, cubemap skybox, octree, Gerstner waves, sound.

Useful lectures: 9 (several lights, attenuation, spotlight), 12 (game loop, AI), 13 (hierarchy on slides 26-27, octrees on slides 37-46).

## 7. The 2D part

Based on the Lab 4 project. Window 1024 x 768. States: menu, playing, game over, win.

**Main loop** (`Source/main.cpp`): read the keys, limit the frame time to 0.05 s, `updateGame`, `drawGame`.

| Rule | Value | File and line at commit `c94258a` |
| --- | --- | --- |
| Constants | see the table in section 12 | `Source/Game/Game.cpp:18-36` |
| Hit by speed: 1.0 or more takes a full heart, less takes half | `damageForSpeed` | `Source/Game/Game.cpp:114` |
| 1.5 s without damage after a hit, small hop | `hurtPlayer` | `Source/Game/Game.cpp:119` |
| Duncan: barrels 20% faster and more often | `getBarrelSpeed`, `getBarrelInterval` | `Source/Game/Game.cpp:129, 134` |
| Movement: first x, then y. Platforms can be jumped through from below | `updatePlayer` | `Source/Game/Game.cpp:198` |
| Barrels roll left, fall into pits, break on a hit | `updateBarrels`, `checkCollisions` | `Source/Game/Game.cpp:261, 321` |
| Spikes: walking through takes half a heart, falling on them a full one | `checkCollisions` | `Source/Game/Game.cpp:321` |
| Water always takes a full heart and returns the player to the last safe place | `updateGame` | `Source/Game/Game.cpp:367` |
| Three stages, longer and faster each time | `loadLevel` | `Source/Level/Level.cpp:52` |
| Waving flag (sine wave) | `drawWavingCloth` | `Source/Level/Level.cpp:171` |
| Menu with Gwen and Duncan, best and last flags | `drawMenu` | `Source/Menu/Menu.cpp:55` |

- Win: reach the end of stage 3. Lose: no hearts left. Both screens return to the menu with Enter or a click.
- Flags are optional: 3 in each stage. Red = Killer Bass, blue = Screaming Gophers, gold = Chris.
- Its two mechanics are **avoiding rolling barrels** and **collecting flags**. Both must be in the 3D game (R39).
- Colours to keep: red (0.88, 0.16, 0.16), blue (0.16, 0.38, 0.88), gold (0.98, 0.76, 0.10), sand (0.93, 0.79, 0.48), water (0.09, 0.72, 0.80), wood (0.60, 0.36, 0.17), Gwen purple (0.55, 0.20, 0.75), Duncan green (0.20, 0.70, 0.35).

**Check against the PDF (R23, R35, R37 to R43): nothing is missing.** Small remarks, nothing was changed:

- The barrel turns about 5.7 times slower than it really would. The comment in `Game.cpp:289` says so.
- The three C headers from the lab are deprecated in C++17. They are not OpenGL functions.
- The poster is titled "The Game", the README "The Final Challenge".

## 8. The old 3D version

About 8,800 lines in 24 modules, on top of the Lab 4 project. Three chapters: the 2D beach, Camp Wawanakwa, Chef's kitchen.

| Part | How it works | File in `OLD/Source` |
| --- | --- | --- |
| Camp | Dock in the south, campfire and totem in the middle, Barrel Alley west, lagoon east, mountain north | `Camp/Camp.cpp:664` `buildCamp` |
| Kitchen | Room of 28 x 22, five ingredients, pot, Chef | `Kitchen/Kitchen.cpp:327` `buildKitchen` |
| Terrain | Height function on the CPU, colour per vertex | `Terrain/Terrain.cpp:50` `computeHeight` |
| Movement | Boxes, small steps of 0.25 units | `World/World.cpp:244` `moveBody` |
| Player | Run 6.5, sprint 10, double jump | `Player3D/Player3D.cpp:169` `updatePlayer` |
| Camera | Two angles and a distance, pulled in front of walls | `Camera/Camera.cpp:67` `updateCamera` |
| Barrels | Same damage idea as in 2D | `Obstacles3D/Rollers.cpp:197` `updateRollers` |
| Chef | Walks straight at the player, steps aside at furniture | `Kitchen/Kitchen.cpp:441` `updateChef` |
| Scene change | Black fade of 0.6 s | `Game3D/Game3D.cpp:78` `startChapter` |
| Screen text | Hearts, task, marker, captions, drawn by hand | `Hud3D/Hud3D.cpp:125` `drawStatus` |

**Works well, keep the idea:** the story flow, the four areas around the camp, the damage rule from 2D, short messages from Chris and Chef, starting each scene from the menu.

**Bugs:**

- The camera goes inside the character, walls and the boat. Cause: `castRay` (`World/World.cpp:309`) ignores a box when the ray already starts inside it, the look target lags behind the player, and the camera never comes closer than 1.2 units.
- Below 20 FPS the game runs in slow motion, because `main.cpp:439` cuts the frame time to 0.05 s.
- No crash in 6 random runs. A missing shader stops the program.

**Deprecated:** only the three C headers.

**Does not meet the v2 PDF:** not built on the engine (R24, R44); no textures in the 3D scenes (R53, R54); nothing held in the hand (R66, R99); no inventory button, window or inspecting (R70, R91, R92, R94); the only way to quit is Esc (R73); the flags can be taken in any order, while the tasks should come one by one (R78, R79); no real loading (R85); no scene graph (R98); no save and load (R100, R101); one light, like in the lab (R102).

**More complex than needed:** stamina, double jump, jump buffering, particles, camera shake, crabs, grease, wrecking balls, spinning arms, falling planks, ferry, lift, bounce pads, idols, heart pickups, marshmallows, diving bonus, confession cam, ranks, typewriter text.

## 9. The story

Two READMEs exist: the one submitted with Part 1 (commit `c94258a`) and a newer one on disk in `OLD/README.md`, never committed. Both tell the **same story with the same six tasks**.

| Point | Submitted README | Newer README on disk | Plan |
| --- | --- | --- | --- |
| Order of tasks | Strictly one after another | Flags in any order | One after another: the PDF asks for it (R78, R79) |
| Places | "different parts of the island" | Barrel Alley, Lagoon, Mountain, Dock of Shame | The names of the newer one |
| Key | Hidden | Beside the totem pole | Beside the totem pole |
| Ingredients | Not named | Tomato, cheese, fish, egg, carrot | These five and bread, mushroom, pumpkin, milk, chili: the house became bigger |
| Recipe order | Shown on the screen | Random, on a blackboard | Random, shown on the screen |
| Falling into water | Not said. The 2D game takes a full heart | Half a heart | A full heart, like the 2D game |
| Chef | Follows and keeps an eye on the player | His ladle also takes half a heart | Half a heart |
| Beach flags | Better room and food, "do not change the main objectives" | 3, 4 or 5 hearts | One sentence in the story, always 3 hearts: the two parts are separate programs |
| Extras | None | See the end of section 8 | Only the cheap ones, see section 1 |

**The six tasks**

1. Red flag in Barrel Alley (west). Barrels roll across the path.
2. Blue flag in the lagoon (east). Barrels on the path to it, then platforms above the water.
3. Golden flag on the mountain (north). The most dangerous part: the fastest barrels, and spikes.
4. The key appears beside the totem pole (centre). Take it, put it in the inventory, use it at the door of Chef's cabin.
5. Collect the ten ingredients in the six rooms of Chef's house while Chef follows.
6. Put the ingredients on the table in the order of the recipe. A wrong one: Chef rejects the attempt and all of them return to the inventory.

Ending: Chef looks for something to complain about, Chris interrupts: "Well, well, well! You survived the beach, collected the flags, made it through Chef's obstacles, and somehow even managed to impress him! I guess there's only one thing left to say..." and the player becomes **Total Drama Island Champion**.

From the poster (`OLD/TotalDramaIslandPoster.png`), all needed in the game (R107): Chef in the kitchen, and in the camp Chris, dock, cabins with orange roofs, totem pole, campfire with rocks, torches, red flag, logs in the water, cliff.

## 10. Checks run in Step 1

All in a scratch folder. The originals were not touched: the 350 files of the old repo still have the same checksums.

| Check | Result |
| --- | --- |
| Untouched baseline, g++ 13.3 | Does not compile (B1) |
| Baseline with B1 fixed, Debug and Release | Compiles, runs, Esc closes with code 0 |
| Baseline with B1 fixed, strict 3.3 core context, 120 frames | 0 OpenGL errors |
| Untouched baseline as a 32-bit Windows program, run in Wine | Compiles, runs, Esc closes with code 0 |
| Baseline with B1 to B5 and B7 to B9, scratch copy | g++ Debug, g++ Release and clang: 0 warnings. 3.3 core context. Same picture as the original |
| The same copy as a Windows program, with Microsoft's list of deprecated functions switched on | 0 warnings (the untouched baseline: `fopen` and `strerror`) |
| Baseline in Visual Studio | **Not tested**: Visual Studio does not run on Linux |
| Dear ImGui with the engine's GLFW and GLEW, strict context, 60 frames | 0 OpenGL errors on Linux; also runs in Wine |
| Deprecated search: baseline, 2D part, old 3D, labs | Results in section 5 |
| 2D part | Builds and runs. Menu, stage 1, hits and the losing screen seen. The winning screen was not reached in a run, only read in the code |
| Old 3D version | Builds and runs. Menu, camp, pause, kitchen, Chef, elimination and restart seen. Not played to the end |
| 9 random-input runs of 40 s on the two old versions | No crash. The camera bug was found here |

## 11. Folders and files

```
total_drama_island_3d/
  GameEngine/          the submission folder: baseline + our code + README.md
  Tests/               the bot (C++), never submitted
  REQUIREMENTS.md
  NOTES.md
```

Our files in `GameEngine/Source` (same style as the engine: tabs, camelCase, short functions):

| File | Job |
| --- | --- |
| `Game/game` | States: menu, loading, story, playing, inventory, paused, lost, won. The order in which everything is updated |
| `Scene/node` | Scene graph: name, position, rotation, scale, model, children |
| `Scene/resources` | Loads models, textures and shaders, one model per frame while the loading screen is shown |
| `Scene/scene` | Draws the scene graph, skips what the camera cannot see |
| `Scene/lights` | Sun and moon, the 16 closest torches and lamps, the spotlight |
| `Scene/terrain` | The height of the island: wave formula, the trails are flat |
| `Scene/sea` | The grid of the sea. Every point knows how deep the water is there; the waves are made in the shader |
| `Scene/trails` | Where the trials go, their walls, torches, checkpoints and catapults |
| `Scene/platforms` | Platforms, logs and rafts on the lagoon |
| `Scene/camp`, `Scene/scenery` | The camp; plants, landmarks, animals, balloons, the gates of the trials |
| `Scene/kitchen` | Chef's house: six rooms, furniture, ingredients, lamps |
| `Scene/character` | A person made of parts, the walk |
| `Physics/triangle`, `Physics/octree`, `Physics/physics` | Exact collisions with the triangles of the models |
| `Player/player`, `Player/followCamera` | Movement, jump, hearts, flight; the camera behind the player |
| `Enemies/barrels`, `Enemies/traps`, `Enemies/chef` | Rolling barrels, fourteen kinds of traps, the follower |
| `Items/inventory`, `Items/pickups` | Items in 3D: inspect, hold, use; marshmallows, hearts, idols |
| `Tasks/tasks` | Six tasks, texts, distance checks, recipe |
| `Gui/gui` | All Dear ImGui windows |
| `Save/save` | Text file with the whole state, checkpoints |
| `Shaders/GLSL/Mountain*`, `Water*`, `Sky*`, `Flag*`, `Item*`, `Flame*` | Own shaders for terrain, water, sky, cloth, items and fire |

Changed engine files: `main.cpp`, `Camera/camera`, `Globals/globals`, `Window/window.cpp`, `Texture/textureLoader` (a second function, `LoadCubemap`), `Shaders/GLSL/Simple*` and `Light*` (lighting), the files of B1 to B9.

The models and textures were made by AI with a tool that is not in the repo: OBJ files with few triangles (at most about 2,500; the ground of the island has 45,000 and the sea 127,000) and 24-bit BMP textures, the two formats the engine reads.

## 12. The numbers

Every length and speed of the 2D game times 5. Times stay the same. So every hit of a barrel has the same result as in 2D.

| What | 2D | 3D |
| --- | --- | --- |
| Player width x height | 0.16 x 0.36 | 0.8 x 1.8 |
| Running speed | 0.9 | 4.5, sprint 6.75 |
| Gravity | -4 | -20 |
| Jump speed | 2.0 | 10 (2.5 high, 1 s long, 4.5 far), second jump 6 |
| Hop after a hit | 1.0 | 5 |
| Barrel radius | 0.08 | 0.4 |
| Barrel speed: alley, path to the lagoon, mountain | 0.75, 0.95, 1.15 | 3.75, 4.75, 5.75 |
| Time between barrels | 3.0, 2.5, 2.0 s | the same |
| First barrel | after 2 s | the same |
| Speed of a hard hit | 1.0 | 5.0 |
| Spike height, part that hurts | 0.12, 70% | 0.6, the real triangles |
| Distance for taking a flag | 0.25 | 1.25 by touching it, 3.5 with E |
| Hearts, time without damage | 3, 1.5 s | the same |
| Duncan | speed x 1.2, interval x 0.8 | the same, the traps and Chef also x 1.2 |

- Chef: speed 3.0, so Gwen (4.5) can run away; Duncan's Chef 3.6. After a touch he waits 2 s. He plans on squares of 0.5 m.
- North is -z. The game starts on the dock (0, 55), the centre of the camp is (0, 14).
- Barrel Alley: 276 m, west, north, west, to (-198, -86). Mountain: 245 m, north, east, north, to (78, -181), 32 m high. Lagoon: 145 m of platforms to the east. Walls about 10 m high, the double jump reaches 3.3 m.
- Snow above 12 m. One day takes 120 s.
- Chef's house: x -39 to 39, z -27 to 9. North: freezer, boiler room, butchery. South: mess hall, kitchen, pantry.

## 13. Plan: each requirement

| Requirement | 2D part | Old 3D version | Lab | New approach | Files |
| --- | --- | --- | --- | --- | --- |
| R1, R3, R6-R14, R16, R17, R20-R22, R31-R34 | Part 1 submitted | - | - | Done by the team, no code. The README names the authors | README |
| R2, R4, R5, R24, R44 | Lab 4 project | Lab 4 project, so R24 and R44 are not met | 10 | Copy of the baseline, everything on top of it | `GameEngine/` |
| R15 | Own code | Own code | - | Own code. The README lists every library and the source of every model and texture | README |
| R18 | `ACG_Lab4.vcxproj` | The same | 1, 10 | Every new file listed in the project, Debug and Release both build | `GameEngine.vcxproj` |
| R19 | Romanian comments | Romanian comments | - | One English line above each function or block | all |
| R23, R35, R37, R38, R40-R43 | Done | - | 4 | Part 1, not touched | - |
| R25, R45, R48 | VAO, VBO, IBO, shaders | The same | 2, 3, 10 | Everything drawn with the engine's `Mesh` | all |
| R26, R46, R47 | No old OpenGL | No old OpenGL | 2, 3 | Strict 3.3 core context, warnings on, search script | `window.cpp`, B1 to B9 |
| R27, R28, R71 | Text and shapes drawn by hand | The same | - | Allowed: Dear ImGui, AI for models and textures | `Dependencies` |
| R29, R30 | Total Drama Island | The same | - | Cartoon Network: camp, Chris, Chef, Gwen, Duncan | all |
| R36, R74, R75, R107 | Story only in the README | Messages from Chris and Chef | - | Story window at the start, a line at every task, the ending from the README, the poster objects in the camp | `Tasks`, `Scene/camp` |
| R39 | Barrels and flags | Both | 5 | Both mechanics with the same rules | `Enemies/barrels`, `Tasks` |
| R49, R83, R84 | Three beach stages | Camp and kitchen, no textures | 10 | Two scene files, every object textured | `Scene/camp`, `Scene/kitchen` |
| R50 | Beach picture | Camp | 10 | Camp Wawanakwa | `Scene/camp` |
| R51, R54 | - | Kitchen, plain colours | 7, 10 | Closed room, textures on walls, floor and ceiling | `Scene/kitchen` |
| R52, R53 | Flat sand | Heights and colours on the CPU | 10, 7 | `plane1.obj` raised by the wave formula in the vertex shader; sand, grass and rock mixed by height | `Mountain*`, `Physics` |
| R55, R57 | Platforms, spikes, barrels | Many objects, plain colours | 7, 10 | Textured OBJ models: trees, cabins, dock, totem, campfire, torches, Chris; kitchen furniture | `Scene`, `Resources` |
| R56 | Simple shapes | Simple shapes | 10 | Models of at most about 2,000 triangles, counted by a script | `Resources` |
| R58, R60 | Waving flag, rolling barrel | Traps, water, flames | 5, 10 | Day and night that change the light, waving flags | `Flag*`, `Scene/camp` |
| R59 | - | Chef, flames | 5 | Ingredients that float and turn, flickering stove fire | `Scene/kitchen` |
| R61, R67 | Sprite | Figure of blocks | 6 bonus | Gwen or Duncan built from parts, third person | `Player` |
| R62, R63, R64 | Run and jump | Also sprint and double jump | 4, 6 | WASD on x and z, turn around y, Space jumps, gravity brings the player down | `Player`, `Physics` |
| R65 | No rotation | Mouse and arrows, enters walls | 6 | `rotateOx` and `rotateOy` with the arrows or the right mouse button. The ray starts at the player's centre, so never inside a box | `Camera` |
| R66, R99 | - | Not done | 5, 11 | The held item is a child of the right hand in the scene graph | `Player`, `Scene/node` |
| R68, R89 | Hearts and text by hand | The same | idea: 12 | Dear ImGui | `Gui` |
| R69 | Hearts, stage, flags | Hearts, task, marker | idea: 12 | Info window like the PDF picture: ms per frame, rendered objects, window size, scene tree | `Gui` |
| R70, R91 | - | Not done | - | "Inventory" button, always visible | `Gui`, `Inventory` |
| R72, R73, R86 | Character menu, Esc closes | Chapter menu, Esc closes | idea: 12 | Menu: Gwen or Duncan, Scene 1, Scene 2, Load, Quit | `Gui`, `Game` |
| R76, R77, R103, R105 | Stages | Six tasks in different places | idea: 12 | The six tasks of section 9: west, east, north, centre, kitchen, table | `Tasks` |
| R78, R79, R90, R104 | Stage number | One text, flags in any order | idea: 12 | Only the current task is shown and exists. Finishing it shows the next one | `Tasks`, `Gui` |
| R80, R81 | Touch the flag | Touch, E, keys 1 to 5 | idea: 12 | Flags by touch, key and ingredients with E, door and table with Use from the inventory. Each has a visible effect | `Tasks`, `Inventory` |
| R82, R106 | Distance to the flag | Distance | - | Distance check before every action | `Tasks` |
| R85 | Next stage at once | Black fade | idea: 12 | Loading screen that really loads one model per frame, with a progress bar | `Scene/resources`, `Game` |
| R87 | Rolling barrel, waving flag | Barrels, traps | 5 | Barrels move and turn (angle = distance / radius). Chef walks with moving arms and legs | `Enemies` |
| R88 | - | Straight line and side step | - | Chef finds the way on a grid with breadth-first search | `Enemies/chef` |
| R92, R93, R94, R95 | Flag counter | Small icons only | - | The game pauses. Each item is a real 3D model in its own viewport; the chosen one is large, turns, and has a text and the buttons Hold and Use | `Inventory` |
| R96, R97 | Rectangles, first x, then y | Boxes, small steps | idea: 12 | Boxes, first x, then z, then y, as in 2D. Fixed steps of 1/120 s, so nothing can pass through a wall | `Physics` |
| R98 | - | Not done | 5, 11 | Tree of nodes: world matrix = parent matrix x own matrix. Names as in the PDF picture | `Scene/node` |
| R100, R101 | Best result, only in memory | Not done | - | Text file with every node and the game state. F5 and F9 or buttons, also from the menu. A damaged file is refused with a message | `Save` |
| R102, R110 | Plain colours | One light and fog | 9 | Sun, several point lights and a spotlight. Not octree, water or skybox, so these three can still give bonus points | `Simple*`, `Mountain*`, `Globals` |
| R108 | No crash seen | No crash seen | - | Section 14, then the test loop | all |
| R109 | Colour and texture shader | Colour, light, texture, water | 5, 9, 10 | Own shader pairs for objects, light sources, terrain, flags, water, later the sky | `Shaders/GLSL` |
| R111 (bonus) | - | - | - | Octree that holds the boxes and returns only those near the player | `Physics/octree` |
| R112, R113, R117, R118 (bonus) | Blue rectangle | Two sine waves | 10 bonus | Flat water until the mandatory part is tested, then Gerstner waves with the explanation in the README | `Water*` |
| R114 (bonus) | - | Particles | - | Chosen by the team later, for example 3D sound | - |
| R115, R116 (bonus) | Picture | Coloured sphere | - | Cubemap with six BMP pictures | `Skybox*` |

Why this wins over the alternatives:

- **Dear ImGui** is the library the PDF names, and it works with the engine's old GLFW.
- **Text file** for saving: JSON or XML would need one more library.
- **Lighting** for R102: it grows out of Lab 9, and it leaves the octree free for the bonus.
- **Breadth-first search** for Chef: the simplest way around furniture that always finds a path.

Differences from the 2D game, on purpose: Esc opens a pause window with a Quit button; the arrows turn the camera instead of moving the player; no best and last flag score.

## 14. What could crash the game, and the answer

| Danger | Answer |
| --- | --- |
| Missing or renamed file, started from another folder | At start, switch to the folder of the program. Check that the folder with the art and the shaders is there, show a clear message. If only one single file is missing, the program stops with a message |
| Minimised window (size 0) | Pause and skip drawing |
| Long freeze or very low FPS | Limit the time of a frame, physics steps of at most 1/120 s |
| Damaged, old or missing save file | Check the sum of all characters first, only then change the game |
| Loading in the middle of an action | Nodes are found by name after loading, no old pointers are kept |
| Changing scenes many times | The old scene is deleted before the new one; test with hundreds of changes |
| Meshes that outlive OpenGL | All are deleted before `main` ends |
| Barrels removed while looping over them | They are never removed, only hidden and used again |
| Direction with length 0 (NaN) | Check the length before `normalize` |
| Using an item that is already gone | The selection is reset when an item leaves the inventory |
| OpenGL functions missing on Windows | `glewExperimental = true` |
| Keys during loading, dialogs or after game over | Each state reads only its own keys |
| Falling out of the map | The island ends in water, and in the water the player loses a heart and returns to the last safe place |
| Something that moves presses the player against a wall | It cannot hold the player: without room the body falls past it |
| Saved game of an older version | It is refused with a message in the main menu |
| Closed gate that is opened | An invisible moving object does not collide |
| Player and Chef with something hollow between them | Chef only uses squares that he can reach |
| Saved file of zeros after a power cut | Its checksum cannot be read, so it is refused |
| Branches on a steep slope hold the player like a wedge | After one second without any way the player comes back to the last free place. The pause window also has "Back to the last checkpoint" |
| Very slow computer or a Debug build | A frame moves the game on by at most 0.1 s, so it becomes slower but never stops. Names are searched in the small branches first |
| Very small window | It cannot be made smaller than 640 x 360 |

## 15. Tests

- `Tests/` holds a bot that is compiled together with the real game sources. It replaces the clock, the keyboard and the mouse, and it can skip the drawing, so the real game loop runs, much faster than real time. Everything is C++ and CMake.
- `bot rules <test> <number>`: 55 rule tests (list at the end of `Tests/bot/rules.cpp`). `bot monkey`: random keys and clicks. `bot trial`, `bot house`, `bot play`: a planning bot plays one trial, the house or whole games, also with mistakes on purpose. `bot script`: commands from a text, for pictures.
- After every frame the bot checks: no NaN, nobody under the ground, nobody inside a wall, nobody floats, the camera is not inside something, the hearts are right.
- The seed of every run is written down, so every bug can be repeated.
- Memory checks with the compiler's sanitizers (`-DSANITIZE=ON`).
- The file list of the test build comes from `GameEngine.vcxproj`, so a file missing from the Visual Studio project is noticed on Linux.
- `bot rules prepared` makes the five games of `SavedGames` again. They fit only the version that made them.
- Results of the last rounds: `REPORT.md`, section 6.
- Someone must build in Visual Studio on Windows.

## 16. Open questions

1. Who builds the project in Visual Studio 2022 on Windows? Needed once now and once at the end.
2. Which extra bonus to show for R114 (`REPORT.md`, section 3).
3. The GitHub repository is public. Make it private, because identical projects get 0 points.

## Change log

- Step 1: file written.
- Plan approved, decisions added to section 1.
- Step 2: game built step by step, one commit each (`git log`).
- Exact collisions, long trials, fourteen kinds of traps, trap designs, Chef's house with six rooms, scenery.
- Sections 11, 12, 14 and 15 rewritten: they describe the finished game.
- E at flags and catapults, gates, new menu, fewer details, fixes after a code review: the camera jump, blinking in flight, the flag models after loading, memory of the octree, Chef's pause.
- Found by the test rounds: pines on steep slopes held the player, the gate of the lagoon could be passed at its side, Chef could hit through a wall, windows smaller than 640 x 360 cut off buttons.
- Bonuses: Gerstner waves (`Scene/sea`, `Water` shaders) and the skybox with a cubemap for the day and one for the night (`Sky` shaders). Save and load also in the story window. README with the light, the water and the sky.
- Found by the last rounds: a saved game with extremely small numbers could not be loaded on a Mac, a raft left behind a player on its lower edge, a player between a torch and a wall was not rescued while jumping. Wrong statements in the README corrected. Saved games for the presentation, `REPORT.md`.
