# Total Drama Island: The Final Challenge

The 3D part of our Computer Graphics homework, built on the GameEngine project from the course.

**Team:** Duțu Ana-Antonia, Manole Eliza-Maria, Dunărințu Mihnea-Rafael

## How to run it

- **Windows:** open `GameEngine.sln` in Visual Studio 2022, choose **Release** and x86, press F5. Debug works too, but it is slower. `windows_build_and_run.bat` always makes the Debug version.
- **Linux and macOS:** install CMake, GLFW and GLEW, then run `./macos_or_linux_build_and_run.sh`.

The game needs a graphics card with OpenGL 3.3.

## The story

You survived Chris's obstacle races on the beach (the 2D part). Now the final competition takes place on the whole island. Chris has hidden three flags, Chef guards his house, and only one camper can win. If you lose your three hearts, the Boat of Losers takes you home.

There are six tasks, always one at a time:

1. **Red flag:** run through Barrel Alley, in the west.
2. **Blue flag:** jump from platform to platform on the lagoon, in the east.
3. **Golden flag:** climb the mountain in the north.
4. **The key:** find it beside the totem pole and use it at the door of Chef's cabin.
5. **Ten ingredients:** collect them in the six rooms of Chef's house while he follows you.
6. **The recipe:** put them on the big table in the right order. After a wrong one you start the recipe again.

Win and you are the Total Drama Island Champion, with a rank from C to S. Marshmallows make the rank better.

## Controls

| Key | What it does |
| --- | --- |
| W A S D | Run |
| Left Shift | Sprint |
| Space | Jump, press it again in the air for a second jump |
| Arrows, or the right mouse button | Turn the camera |
| E | Take, use, start a catapult |
| I | Inventory: look at an item, hold it, use it |
| F5, F9 | Save, load |
| Enter | Start after the story, go back to the menu after the end |
| Esc | Pause: go on, go back to the last checkpoint, save, load, menu, quit |

Gwen is the normal game. With Duncan everything that moves against you is 20% faster (traps, rafts, barrels and Chef), and the barrels come more often.

Water and hard hits cost a whole heart, soft hits and Chef's ladle cost half a heart. The first time you reach a campfire on a trail, it fills your hearts and becomes your checkpoint. A flag does the same.

## The files

The engine from the course is in `Camera`, `Globals`, `Model`, `Shaders`, `Texture` and `Window`. We changed it only where it was needed, and we added our shaders (`Shaders/GLSL`) and the loader for the sky (`LoadCubemap` in `Texture/textureLoader.cpp`). The rest of our code is in the other folders of `Source`:

| File | What it does | Where we learned it |
| --- | --- | --- |
| `main` | Starts everything and repeats the main loop | Labs 1 and 10 |
| `Game/game` | The states: menu, loading, story, playing, inventory, paused, lost, won | Lecture 12 |
| `Scene/node` | The scene graph: every object moves together with its parent | Lab 5, Lecture 13 |
| `Scene/scene` | Draws the scene graph, but not the objects that are outside of what the camera sees, in the fog or too small | Labs 6 and 10 |
| `Scene/lights` | Sun, moon, torches and lamps, one spotlight | Lab 9, Lecture 9 |
| `Scene/resources` | Loads shaders, models and textures, one model in each frame of the loading screen | Labs 7 and 10 |
| `Scene/terrain` | The mountains, made with the wave formula | Lab 10 |
| `Scene/sea` | The grid of points that the waves move | Lab 10, GPU Gems chapter 1 |
| `Scene/trails`, `Scene/platforms` | The trials: walls, torches, checkpoints, catapults, platforms and rafts | Lab 5 |
| `Scene/camp`, `Scene/scenery` | The camp, the plants and the animals | Labs 5 and 10 |
| `Scene/kitchen` | The six rooms of Chef's house | Labs 7 and 10 |
| `Scene/character` | A person made of parts, and the walk | Lab 5 |
| `Physics/physics`, `Physics/triangle` | Gravity and collisions with the real triangles of the objects | Vectors from Lecture 2 |
| `Physics/octree` | Finds the triangles near the player quickly | Lecture 13 |
| `Player/player` | Running, jumping, hearts | Labs 4 and 6 |
| `Player/followCamera` | The camera behind the player, it never enters a wall | Lab 6 |
| `Enemies/barrels` | Barrels that move and turn at the same time | Lab 5 |
| `Enemies/traps` | Fourteen kinds of traps | Lab 5 |
| `Enemies/chef` | Chef finds a way around the furniture with breadth-first search | Lecture 12 (AI of characters), the search is not from the course |
| `Items/inventory`, `Items/pickups` | The items as 3D models; marshmallows, hearts and idols | Labs 5 and 10 |
| `Tasks/tasks` | The six tasks and their distance checks | |
| `Gui/gui` | All the windows | |
| `Save/save` | Writes the whole scene into a text file and reads it back | |

Each kind of behaviour has its own shaders in `Shaders/GLSL` (Labs 3 and 9). `Mountain`, `Flag` and `Item` have only their own vertex shader and use the fragment shader of `Simple` for color and light:

| Shader | Used for |
| --- | --- |
| `Simple` | Objects with textures and light |
| `Light` | Things that shine, like the sun |
| `Mountain` | The ground: sand, grass, rock and snow, mixed by height, by the slope and by the distance to the trails |
| `Water` | The waves of the sea and of the lagoon, foam at the shore |
| `Sky` | The skybox: clouds by day, stars by night |
| `Flag` | Cloth that waves in the wind |
| `Item` | Things that float and turn until you take them |
| `Flame` | Fire |

## Our complex algorithm: how the light works

For point 8 of the homework we chose the light. Lab 9 has one light. Here every pixel of the ground and of the solid objects adds three kinds (`Scene/lights.cpp` and `SimpleFragmentShader.frag`):

- **The sun or the moon** goes around the island and changes its color during the day. A whole day takes two minutes.
- **Torches, campfires and lamps** get weaker with the distance d: their light is multiplied by 1 / (1 + 0.1 d + 0.05 d²), so far torches give almost nothing. In every frame only the 16 closest ones are sent to the shader.
- **A spotlight** reaches only the points inside its cone, and its edge is soft: the flashlight at night, the lamp above the table in the house.

The octree, the waves and the sky are not part of point 8, they are bonuses. The octree is in `Physics/octree.cpp`: it keeps the triangles of all things that stand still in a cube. A cube with more than 20 triangles is cut into eight smaller ones, at most 8 times. So the player is compared only with the triangles nearby. Things that move are compared directly.

## How the water works

The sea uses **Gerstner waves**, from chapter 1 of GPU Gems (the link in the homework). The code is in `WaterVertexShader.vert`.

- In a simple sine wave, a point of the water only goes up and down: `y = A * sin(w * (D · (x, z)) + φ * t)`. The dot product `D · (x, z)` tells how far the point is in the direction of the wave. The hills of the island use a formula of this kind too.
- In a Gerstner wave, the point also goes back and forth with the cosine, so it moves on a flat oval: `(x, z) += Q * A * D * cos(w * (D · (x, z)) + φ * t)`. The points gather at the top of the wave. That is why the tops are sharp and the valleys are wide, like on a real sea.
- **The letters:** `A` is the amplitude, `D` the direction, `L` the length from top to top, `S` the speed, `t` the time. `w = 2π / L` tells how close the tops are to each other, `φ = S * w` how fast they move on. `Q` tells how far the points go back and forth: `Q = 0.85 / (w * A * 4)`, where 4 is the number of waves, and 0.85 is how sharp the tops are (0 = a simple sine wave).
- We add four waves with different directions and lengths, so the pattern does not repeat in a visible way.
- The light needs a normal. The vertex shader calculates it from the slope (the derivative) of the same four waves, and the fragment shader adds small ripples.
- Every point knows how deep the water is there. In deep water the waves are high, in the lagoon and at the beach they are low, and where the depth is almost 0 there is foam.

## How the sky works

The skybox is a large cube with the camera always in its middle. Its six pictures are a cubemap, which is read with a direction instead of texture coordinates. There are two cubemaps, one for the day and one for the night, and the shader mixes them with `mix(night, day, dayStrength)`, where `dayStrength` goes from 0 to 1 while the sun goes up.

## What is different from the 2D part

- Gwen, Duncan, the barrels, spikes, water, platforms, flags and the three hearts are the ones from the beach, now in 3D. The other traps are new.
- On the beach the flags were optional. Now they are tasks, in a fixed order, one after another.
- The arrows turn the camera, and Esc opens a pause window instead of closing the game.

## What we did not make ourselves

- **Libraries:** GLFW, GLEW and GLM came with the engine. We added Dear ImGui (MIT license) for the windows. Nothing in `Source` calls `glBegin` or any other deprecated function. In `Dependencies` the word is only in the header of GLEW, which lists every function that OpenGL ever had, and in an example of Dear ImGui (`imstb_truetype.h`) inside `#if 0`, which is never compiled.
- **Fonts:** Lato (SIL Open Font License) and Luckiest Guy (Apache License 2.0). Their licenses are in `Resources/Fonts`.
- **AI:** we used AI for the models, the textures and the poster, and as a help with the code.
