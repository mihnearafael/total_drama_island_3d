# Final report

For the team. This file, `REQUIREMENTS.md`, `NOTES.md`, `Tests` and `SavedGames` are **not** part of the submission. The submission is the folder `GameEngine`.

## 1. Before you submit

1. **Build it in Visual Studio 2022 on Windows** (Release, x86). This could not be tested here. The same files were built for Windows with another compiler, and that program runs under Wine.
2. **Play the 10-minute checklist** below on the laptop that you will use in front of the jury.
3. **Decide what to say about AI.** The PDF allows AI for art and does not mention code. The README of the game says that AI helped with both. Ask on the Teams channel if you want to be sure.
4. **Zip the folder `GameEngine`** without `Build`, `Bin`, `Intermediate` and `.vs`, and upload it before the **18th of January 2027, 08:00**. One upload per team.
5. Make the GitHub repository private: identical projects get 0 points.

## 2. The 10-minute checklist

| Time | Do this | You should see |
| --- | --- | --- |
| 0:00 | Start the game, click Duncan, then Gwen, then "Scene 1" | Menu at the camp in the evening, loading bar, story of Chris |
| 0:30 | Press Enter, turn around on the dock (right mouse button or arrows) | Waves, clouds, the boat on the water. After about 45 seconds the sun goes down, after a minute it is night with stars |
| 1:00 | Look at the window on the right, open "Scene" with a click | Milliseconds, rendered objects, window size. The tree: Environment, Player, Enemies, Items, Water |
| 1:30 | Run (W A S D), sprint (Shift), jump twice (Space). Climb on a rock, run against a cabin | Nobody floats, nobody goes through anything, the camera stays outside |
| 2:00 | Press E at the gate of the lagoon | "This trial is still closed", because the red flag comes first |
| 2:30 | Go west into Barrel Alley, let a barrel hit you, fall over some spikes | Hearts disappear, half or whole. The player blinks for 1.5 seconds |
| 3:30 | Press F5, run on, press F9 | You are back at the saved place |
| 4:00 | Lose all hearts, then "Try again from the last checkpoint" | The elimination window, then the last campfire |
| 4:30 | Esc, then "Main menu", then "Scene 2" | Chef's house with its own loading screen and story |
| 5:00 | Take the tomato with E, open the inventory (I), choose it, "Hold" | It turns as a 3D model with a description, then it is in the hand and follows every move |
| 6:00 | Let Chef follow you around the table and into another room | He walks around the furniture |
| 7:00 | Load the prepared game `5_at_the_table.txt` (see below), walk to the big table, put a wrong ingredient, then the right ones | After a wrong one Chef gives everything back. At the end: the champion window with a rank |
| 8:30 | Load the prepared game `1_red_flag.txt`, run to the flag and press E, then press E at the catapult | The next task appears, you fly back to the camp |
| 9:30 | Change the size of the window, minimise it, come back, Esc, "Quit" | Nothing breaks, the program closes |

**Prepared games.** The jury will not wait until you have finished all trials, so the folder `SavedGames` has a game at each important place: before the three flags, at Chef's door with the key, and at the table with all ten ingredients. To use one, copy it as `savegame.txt` into the folder where the game runs (on Windows `GameEngine/Bin`, beside `GameEngine.exe`) and press "Load game". They fit only this version: after a change of a scene the game refuses older files. Then play there yourself and press F5, or run the test `bot rules prepared`, which makes all five again.

## 3. Requirements

`REQUIREMENTS.md` has all 118 rows with their status, and at its end a table with the proof, the file and the function for each one.

- **Done:** every row that is about the program, with all three bonuses that the PDF names: octree, Gerstner waves with explanation, skybox.
- **Open:** R18, the build in Visual Studio.
- **Point 8** (one complex algorithm) is the **light**. Everybody should say the same, because the octree is a bonus and nothing counts twice.
- **R114** (a bonus of your choice): day and night, Chef who finds his way, exact collisions, catapults. Choose what you want to show. There is no sound in the game.

## 4. Nothing deprecated

| Where it was | Deprecated | What we use |
| --- | --- | --- |
| Engine | `stdio.h`, `stdlib.h`, `string.h` | `<cstdio>`, `<cstdlib>`, `<cstring>` |
| Engine | `fopen`, `strerror` (Visual Studio reports them) | `std::ifstream` |
| Engine | An empty destructor in `Shader`, which makes copying deprecated | Removed |
| Engine | `-Wno-deprecated` in `CMakeLists.txt` hid the warnings | `-Wall -Wdeprecated` |
| Labs 7 and 9 | `GL_QUADS` | Triangles with an index buffer |
| Lab 2 | Drawing without a VAO | The `Mesh` of the engine |
| Dear ImGui | Old names | Switched off with `IMGUI_DISABLE_OBSOLETE_FUNCTIONS` |

How it was checked: a strict 3.3 core context, where old functions fail; builds with g++, clang and for Windows without a warning from our code; a search for all functions and constants that the OpenGL 3.3 specification removed, for old GLSL and for deprecated C++. Nothing in `Source` calls `glBegin`; the word is only in the header of GLEW, which lists every OpenGL function, and in an example of Dear ImGui that is never compiled. The README says so too.

## 5. Differences from the 2D part

| 2D part | 3D part | Why |
| --- | --- | --- |
| Esc closes the game | Esc opens a pause window with "Quit" | The PDF asks for a menu that can quit |
| Arrows or A and D run | W A S D runs, the arrows turn the camera | The PDF asks for a camera that turns |
| The flags are optional and are counted at the end | The flags are tasks, one after another. Marshmallows give a rank | The PDF asks for tasks one by one |
| Barrels, spikes, platforms, water | The same, with the numbers times 5, and many new kinds of traps | You asked for longer trials with more traps |

The damage follows the same rule: a fast hit costs a whole heart, a slow one half a heart, water a whole heart.

## 6. What was tested

A test program (folder `Tests`, C++) presses the keys and the mouse of the real game and checks after every frame that nothing impossible happened. Every test has a number for its random choices, so each failure can be played again.

| Test | How much |
| --- | --- |
| Rule tests: 55 kinds, together they cover every requirement that a program can check (damage, tasks, collisions, camera, saving, windows, lights) | 267 runs in the last three rounds, all with other random numbers |
| Whole games from the menu to the winning screen, Gwen and Duncan, with 20, 60 and 240 frames per second | 217 won in all versions, 42 of 42 in the last three rounds |
| Whole games with a disturbance every few seconds: pause, save and load, a freeze up to 60 s, a new window size, another frame rate | 12 of those 42 |
| One trial or Chef's house, played by a bot that makes mistakes on purpose | 24 of 24 won. It lost up to 4 times on the way, so the traps are not harmless |
| Random and wrong input: keys, clicks, window sizes, damaged saved games | last three rounds: 450 games with 9 million frames. Also 4,008 short games with 20 million frames |
| Walking and jumping against every solid object, then trying to get away | about 390,000 tries in round 11 alone, nobody was held |
| The octree against a search through all triangles | 1,000,000 random boxes, 30 million triangles found, no difference |
| One long game | 21 minutes with pictures: 326 MB from start to end. 51 minutes without: 276 MB |
| Tools that find wrong use of the memory (address and undefined behaviour sanitizer) | 24 tests without a finding in our code, 2 more were stopped after 30 minutes without a finding |
| Real graphics cards: NVIDIA RTX 4060 and Intel UHD | no OpenGL error, the same picture. 0.6 to 1.8 ms per frame on the NVIDIA card at 1920 x 1080 |
| Clean builds from a new copy: g++ Debug and Release, clang, a 32-bit Windows program that was also played under Wine | no warning from our code |
| Search for deprecated code in all our files and shaders | nothing found |

**The rule for stopping was three full rounds in a row without a new bug in the game.** Round 7 found a bug (the raft), round 10 found another one (the gap beside the torch). Rounds 11, 12 and 13 found none. The failures in these three rounds were mistakes in the tests; they were corrected and the same numbers were run again.

Nine whole games were not won. In older versions the player got stuck (section 7) or the bot did not find its way. The last of them, in round 9, only reached the time limit of the bot; with a longer limit it was won.

The sanitizer has one known message in the engine: `textureLoader.cpp` reads numbers from a picture at odd addresses. That is the code of the engine and harmless on PCs.

## 7. Bugs that were found and fixed

The most important ones. The tests now look for each of them.

| Bug | Cause | Fix |
| --- | --- | --- |
| E did nothing at the flags, the catapult only worked from very near | Flags were only taken by touching them, the distances were too short | E works from 3.5 m at a flag and from 6 m at a catapult |
| The player was held forever, mostly under pines on a slope (41 places) | Every way out of one branch led into the next one | `moveBody()` tries more ways, and after 1 s without a way out the player goes back to the last free place |
| Chef hit through a wall | Only the distance counted | `canHit()` also looks for a wall between them |
| One could walk around the gate of the lagoon | The walls beside it were too short | Longer walls |
| Barrels rolled through spikes | They did not know the traps | They jump over them |
| The golden flag was missing in the inventory after a game was loaded in the house | The house did not load the model of this flag | The models of all items are loaded in both scenes |
| F5 and F9 did nothing in the story window | The keys were only read while playing | They are read there too |
| A game saved after a minute of standing on grease could not be loaded on a Mac | The speed was so small that some compilers refuse to read it as a float | Coordinates are read as double |
| A raft left the player behind who landed on its lower edge (once in 5,000 landings) | The check for "stands on it" allowed exactly 0.1 m, the edge is 0.1 m lower | It allows the height of a step |
| Whoever fell between a torch and the wall of the mountain and jumped again and again stayed there | Every small jump on the spot started the second of the rescue again | The time only starts again when the player is 0.5 m away or stands free |
| Buttons were cut off in very small windows | The windows did not become smaller | The smallest window is 640 x 360, and everything fits |

Bugs of the old 3D version that are tested here too: `NOTES.md`, section 8.

## 8. What could not be tested

- **Visual Studio.** The closest checks that are possible here were clean: the C++ checks that a Debug build of Visual Studio also makes (every index and iterator), a second and a third compiler, and a 32-bit Windows program that runs under Wine with the libraries of the project. Choose Release, Debug is slower.
- **A graphics card from AMD, the Windows drivers, a Mac.** On the NVIDIA and the Intel card of this laptop there was no OpenGL error and no wrong pixel. Look at the milliseconds in the information window on your laptop.
- If the trials are fun. Bots can only say that they can be won, also with mistakes.

## 9. Questions that the jury may ask

| Question | Where to look |
| --- | --- |
| Where are the VAO, VBO and IBO made? | `Model/mesh`: `initResources()`, `draw()` |
| Why does the flag in the hand move with the player? | `Scene/node`: `getWorldMatrix()`, `Scene/scene`: `drawNode()` |
| How is your light more than Lab 9? | `SimpleFragmentShader.frag`: `phong()`, `attenuation()`; `Scene/lights`: `findCloseLights()` |
| How does Chef find his way? | `Enemies/chef`: `countSteps()`, `chooseNextPlace()` |
| What does the octree save? Why are moving things not in it? | `Physics/octree`: `find()`; `Physics/physics`: `moveBody()` |
| How do you push the player out of a wall? | `Physics/triangle`: `getClosestPoint()`; `Physics/physics`: `pushOut()` |
| What is a Gerstner wave? | `WaterVertexShader.vert`, README "How the water works" |
| How is the cubemap read, and how does day become night? | `Texture/textureLoader`: `LoadCubemap()`; `SkyFragmentShader.frag`; `Scene/lights`: `updateDayAndNight()` |
| What is in the saved file? What if somebody changes a number? | `Save/save`: `writeGame()`, `writeNode()`, `getChecksum()` |
| How does a barrel roll at the right speed? | `Enemies/barrels`: `rollBarrel()` |
