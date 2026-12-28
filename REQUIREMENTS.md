# Requirements from the v2 PDF

Source: `/home/mihnea-rafael/Downloads/v2.pdf` (7 pages, "CG Big Homework 2026-2027").
This file is for the team. It stays outside the submission folder.

**Type**

- **Must**: mandatory for the 3D part.
- **Team**: mandatory, but something the team does, not the code.
- **Part 1**: about the 2D part, already submitted. Only checked, never changed.
- **Allowed**: a permission or a free choice, not a task.
- **Bonus**: extra points.
- **Info**: nothing to do.

**Status**: `todo`, `done` (proved in the running game), `checked` (Part 1 audit), `team` (you do it), `open` (not possible on this laptop, see the proof), `info`. The proof of every `done` row is in the table at the end.

Points of Part 2: 6 + 3 + 2 + 1 + 2 + 2 + 2 + 2 + 5 = **25**. Bonus: 2 + 3 + 1 + "varying".

## General rules (pages 1-2)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R1 | "For this project you will work in teams of 2-3 people." | 1 | - | Team | The README names the three authors. | team |
| R2 | "The project contains 2 parts: 1. AI poster and 2D proof of concept 2. 3D implementation of the game" | 1 | - | Must | Part 1 is submitted. Part 2 is the `GameEngine` folder. | done |
| R3 | "Both parts of the homework must be uploaded on Moodle respecting their corresponding deadline." | 1 | all | Team | Keep the Moodle upload confirmation. | team |
| R4 | "Both parts must be implemented in OpenGL" | 1 | - | Must | The project links only OpenGL, GLEW, GLFW, GLM and Dear ImGui. | done |
| R5 | "and not in a commercially available game engine." | 1 | - | Must | File list of the archive: only the Moodle engine and our code. | done |
| R6 | "Only ONE upload per team is necessary." | 1 | - | Team | One person uploads. | team |
| R7 | "The project represents 40% of your final grades, divided in 2 parts: 15% and 25%." | 1 | - | Info | Nothing to do. | info |
| R8 | "Part1: Tasks must be submitted until the 16th of November 2026, 08:00." | 1 | - | Part 1 | Already submitted. | checked |
| R9 | "The evaluation of part 1 of the project will take place in WEEK 8 (16-20 November) during the lab." | 1 | - | Part 1 | Already past. | checked |
| R10 | "Part 2: Tasks must be submitted until the 18th of January 2027, 08:00." | 1 | all | Team | The archive is ready days before the deadline. | team |
| R11 | "The evaluation of part 2 of the project will take place during the last week of the semester - WEEK 14 (we will establish timeslots suitable for everyone)." | 1 | - | Team | You choose a timeslot. | team |
| R12 | "You will present in front of a jury including your course teacher & the lab assistants." | 1 | - | Team | The 10-minute checklist is the rehearsal. | team |
| R13 | "! Late submissions will NOT be accepted." | 1 | all | Team | See R10. | team |
| R14 | "Projects that are not uploaded on Moodle will receive 0 points." | 1 | all | Team | See R3. | team |
| R15 | "Two identical projects found in different teams or any approximate project taken from the Internet will be graded with 0." | 1 | all | Must | All game code is written for this project. The README lists every library and where each model and texture comes from. | done |
| R16 | "Presence of ALL MEMBERS OF THE TEAM will be mandatory for presenting both parts of your projects. If they are not present, they will get 0 points for that part." | 1 | all | Team | All three members come. | team |
| R17 | "Each member will receive individual questions and the grading can be adjusted based on the answers." | 1 | varies | Team | Simple code, a comment above each function, a README that maps files to labs. | team |
| R18 | "The final submission will be an archive with your VS project," | 1 | - | Must | Unzip into an empty folder on Windows, open `GameEngine.sln` in Visual Studio 2022, build Debug and Release, run. One of you must do this: Visual Studio does not run on Linux. | open |
| R19 | "with appropriate comments in the code where necessary." | 1 | - | Must | Review of every file: one line above each function or important block. | done |
| R20 | "Additionally, if you have parts that don’t work, you may offer solution ideas for a partial score during the presentation in front of the jury." | 1 | - | Allowed | Not needed if everything passes. | info |
| R21 | "If you have any questions, please use the special channel created on teams (course CG team, to have students from both computer science and electronics there)." | 1 | - | Team | Use it for the question in R28. | team |
| R22 | "Don’t forget to mention your lab assistant (e.g. @Iulia-CristinaStanica) OR all people on that channel (@ChannelName) so that we are notified about your question." | 1-2 | - | Team | Same as R21. | team |
| R23 | "For the 2D part, you MUST use one of the 2D labs we did together as a starting point." | 2 | - | Part 1 | The 2D code is built on the Lab 4 project (`ACG_Lab4`). | checked |
| R24 | "For the 3D part, you MUST use the OpenGL game engine that will be available on Moodle." | 2 | - | Must | A diff between the untouched baseline and our folder: every engine file is still there, each change is listed. | done |
| R25 | "You MUST use modern OpenGL for all tasks - 2D and 3D - (this includes shaders, vbo, ibo, vao and so on)." | 2 | all | Must | Every object is drawn by the engine's `Mesh` (VAO, VBO, IBO) with a shader. Zero OpenGL errors in a strict 3.3 core context. | done |
| R26 | "Deprecated OpenGL functions (see example below) are not allowed in your code and will lead to the loss of all (or most of) the homework’s points!" | 2 | all | Must | Three checks: strict 3.3 core context (old functions fail there), zero deprecation warnings, a search through all code and shaders. | done |
| R27 | "You are allowed to bring improvements to the labs / game engine when doing your project, including:" ... "Code refactoring, rewriting, use of patterns etc." ... "Changing the programming language" ... "Adding scripting layers (e.g. Lua)" ... "Adding libraries (GUI, sounds, model loading etc.)" | 2 | - | Allowed | We use it for the engine fixes and for Dear ImGui. | info |
| R28 | "The use of AI is allowed for artistic purposes (generation of 3D models, images, posters, icons, textures, sounds, music, voice acting, storytelling)." | 2 | - | Allowed | Code is not in this list. Ask your teacher before submitting. | team |
| R29 | "Based on your scheduled lab, you will have to create a different world." | 2 | - | Must | Total Drama Island is a Cartoon Network show, see R30. | done |
| R30 | "Internet of things (Wednesday, 16:00-18:00) Cartoon network (teacher Andrei Hoszu)" | 3 | - | Must | You confirm that this is your group. | team |
| R31 | "For groups of mixed students (e.g. 2 students in Tuesday’s group, 1 student in Wednesday’s group), you will have to create the world corresponding to the lab of the majority of students (in this case, Tuesday)." | 2 | - | Team | You confirm. | team |
| R32 | "In the case of groups of 2 (1 with 1), the lab assistant will decide for you." | 2 | - | Team | Not our case: three members. | info |
| R33 | "Please create these mixed groups respecting your specialization! (Do not mix iot + ii, iot + etti etc.)." | 2 | - | Team | You confirm that all three are in the same specialization. | team |
| R34 | "If left without a group, you are allowed to do the project alone (not recommended)." | 2 | - | Allowed | Not our case. | info |

## Part 1, the 2D part (page 3)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R35 | "(2p) Create a suitable story for your game," | 3 | 2 | Part 1 | Story in the README of the old repo. | checked |
| R36 | "which you will follow during both 2D and 3D parts (you can write it in a readme file)" | 3 | - | Must | The 3D story, tasks and characters match the README, line by line. | done |
| R37 | "(3p) Using AI / any image editor, generate a poster / the art of your future project" | 3 | 3 | Part 1 | `TotalDramaIslandPoster.png`. | checked |
| R38 | "make sure it is suggestive for your game idea." | 3 | - | Part 1 | The poster shows Chris, Chef, the campfire, the totem, the dock, the cabins and the red flag. | checked |
| R39 | "(10p) Using one of the 2D labs as a starting point, create a 2D “teaser” for two of the mechanics that will exist in the final 3D project (e.g. 2D shooting system for a spatial ship and enemy generation)." | 3 | 10 | Must | The two mechanics of the teaser, rolling barrels and flag collecting, both exist in the 3D game. | done |
| R40 | "The teaser should include:" ... "at least two types of complex animations (2p) (a simple left-right translation is not a complex animation, while a combined transform including translation while rotating around its own center counts)" | 3 | 2 | Part 1 | Rolling barrel, waving flag. The definition also applies to R87. | checked |
| R41 | "two different original algorithm/math formulas/approaches (e.g. collision handling and life/damage calculation) (4p)" | 3 | 4 | Part 1 | Damage from the relative impact speed, sine wave cloth. | checked |
| R42 | "handling user input (2p)" | 3 | 2 | Part 1 | Keyboard and mouse. | checked |
| R43 | "multiple types of complex shapes / objects (e.g. a human stick figure built from primitives) (2p)" | 3 | 2 | Part 1 | Barrel, heart, flag, spikes and platforms from primitives. | checked |

## Part 2, technical rules (page 3)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R44 | "By using the game engine framework available on Moodle, implement advanced functionalities required for a 3D mini-game." | 3 | 25 | Must | Same proof as R24, plus every row below. | done |
| R45 | "You MUST keep all modern OpenGL concepts (this includes shaders, vbo, ibo, vao and so on)." | 3 | 25 | Must | Same proof as R25. | done |
| R46 | "Deprecated OpenGL functions are not allowed in your code AND WILL LEAD TO LOSING ALL THE 25 POINTS." | 3 | -25 | Must | Same proof as R26. | done |
| R47 | "WRONG (old) example of drawing a square:" ... "glBegin( GL_POLYGON );" ... "glColor3f( 0, 1, 0 );" ... "glVertex3f( -1, -1, 0 );" ... "glEnd();" | 3 | - | Must | The search in `Source` finds no `glBegin`, `glEnd`, `glVertex*`, `glColor*`, `GL_POLYGON`, `GL_QUADS`, matrix stack or `glLight*`. | done |
| R48 | "CORRECT (modern) - see the labs" | 3 | - | Must | Objects are drawn like in Labs 2, 3 and 10. | done |

## Part 2, the scenes (page 4)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R49 | "Create TWO 3D scenes of your own liking." | 4 | in R83 | Must | Bot loads both scenes; screenshots. | done |
| R50 | "One should display an outdoor setting" | 4 | in R83 | Must | Screenshot of Camp Wawanakwa. | done |
| R51 | "and the other one an indoor setting." | 4 | in R83 | Must | Screenshot of Chef's kitchen, closed on all sides. | done |
| R52 | "They should include at least:" ... "a terrain (mountains / hills)," | 4 | in R83 | Must | Screenshots from several places: hills and mountains are visible. | done |
| R53 | "with an appropriate texture for outdoors" | 4 | in R83 | Must | Close-up: sand, grass and rock textures on the terrain. | done |
| R54 | "a house or room with texture for indoors" | 4 | in R83 | Must | Close-up: textured walls, floor and ceiling. | done |
| R55 | "multiple static objects of your choice with textures or colors that can make your game look nice: trees, animals, buildings, characters, vehicles, any other element of décor that you find suitable" | 4 | in R83 | Must | Object list of each scene, plus screenshots. Every object has a texture. | done |
| R56 | "(pay attention not to use elements that are very high poly because of performance limitations)" | 4 | - | Must | A script counts the triangles of each model and scene. The frame time is logged. | done |
| R57 | "the static objects should contribute to creating the atmosphere / realism of the world" | 4 | in R83 | Must | The objects of the poster are in the camp; the kitchen looks like a kitchen. You judge the screenshots. | done |
| R58 | "2 dynamic effects / animations of your choice in EACH scene (e.g. fish swimming, spaceship flying, day-night cycle with effect on the scene etc.)" | 4 | in R83 | Must | **Outdoor scene.** Screenshots at different times: day-night cycle and waving flags (also barrels and water). | done |
| R59 | "2 dynamic effects / animations of your choice in EACH scene" | 4 | in R83 | Must | **Indoor scene.** Screenshots at different times: floating, turning ingredients and flickering stove fire (also Chef). | done |
| R60 | "create the animations in your scenes over time OR make them happen when the user presses some keys" | 4 | - | Must | The animations run over time with no input; compared frames differ. | done |

## Part 2, the player (page 4)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R61 | "Add a player in the scene." | 4 | - | Must | Screenshots of Gwen and Duncan in both scenes. | done |
| R62 | "We must be able to move realistically in our scene so," | 4 | - | Must | Bot measures walking speed, turning, jumping and landing; same path at 20 and 240 FPS. | done |
| R63 | "based on your world, your player should / should not fly" | 4 | - | Must | Should not fly: the bot checks that the player always falls back to the ground. | done |
| R64 | "(make it translate and rotate only on the corresponding axis)." | 4 | - | Must | Bot: walking changes only x and z, turning is only around Oy. | done |
| R65 | "Make sure to also include the rotation of the camera." | 4 | - | Must | Bot turns the camera left, right, up and down; screenshots. | done |
| R66 | "The “player” should be able to hold objects in their hands (e.g. gun, sword, quest items etc)." | 4 | - | Must | Screenshots with a flag, the key and an ingredient in the hand while running. | done |
| R67 | "It is your choice if you want to have it in first person or third person." | 4 | - | Allowed | Our choice: third person. | info |

## Part 2, the GUI (page 4)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R68 | "Create a simple 2D GUI System" | 4 | in R89 | Must | Screenshots of every window. | done |
| R69 | "Display any information that you consider relevant (e.g. no of objects visible in the scene, window size etc.) in a 2D GUI window (example below)" | 4 | in R89 | Must | Info window like the picture: ms per frame, rendered objects, window size. The values are compared with the real ones. | done |
| R70 | "Include at least one action element (button, image button etc.) that opens the inventory of the game" | 4 | in R89 | Must | Bot clicks the button with the mouse; the inventory opens. | done |
| R71 | "You can use any external library you want (e.g. Dear imgui - very easy to use)" | 4 | - | Allowed | We use Dear ImGui. | info |
| R72 | "Create a menu from which you can load one of the scenes" | 4 | in R89 | Must | Bot clicks each scene button; the right scene loads. | done |
| R73 | "and quit the game." | 4 | in R89 | Must | Bot clicks Quit; the program ends with exit code 0. | done |

## Part 2, story and tasks (pages 4-5)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R74 | "Create a story of your game" | 4 | in R103 | Must | Same story as the README. | done |
| R75 | "and display it to the user" | 4 | in R103 | Must | Screenshots: story window at the start, a line from Chris or Chef at every task, the ending. | done |
| R76 | "Based on the story, create at least 5 tasks that your character should achieve in the game." | 4 | in R103 | Must | Bot completes all six tasks. | done |
| R77 | "The tasks should be distributed in different areas of your 3D scene." | 4 | in R103 | Must | Map with the position of each task; the distances are measured. | done |
| R78 | "The tasks should be shown to the user one by one (either in the GUI or in the console)." | 4 | in R103 | Must | At every moment only one task text exists on the screen. | done |
| R79 | "Fulfilling a task should automatically show you the next one." | 4 | in R103 | Must | Bot: after each effect the next text appears with no extra input. | done |
| R80 | "Each task should require some kind of interaction with the environment (on keyboard / mouse interaction OR by entering an area / hotspot)" | 5 | in R103 | Must | For each task: the key or button used, and the state before and after. | done |
| R81 | "and produce an effect of your choice (e.g. picking up a magical apple from a tree and attaching it to the player or placing it in the inventory, activating a secret lever that opens a secret door, stepping on a plate that deactivates a trap etc.)." | 5 | in R103 | Must | A screenshot of the effect of each task. | done |
| R82 | "These effects should work ONLY if the user is in the proximity of the interaction spots." | 5 | in R103 | Must | Bot presses E and Use from too far away at every spot: nothing happens. | done |

## Part 2, points (pages 5-6)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R83 | "1) (6p) Create two scenes, for outdoors and indoors, with various static objects as mentioned, with corresponding textures." | 5 | 6 (with R84) | Must | R49 to R60. | done |
| R84 | "2 points for making them look good." | 5 | 2 of the 6 | Must | You approve the screenshots. | done |
| R85 | "Completing a first scene should lead you to the loading process of the second one." | 5 | in R83 | Must | Bot finishes the camp: the loading screen with its progress bar appears, then the kitchen. | done |
| R86 | "Starting the first or the second scene should be possible from the menu as well." | 5 | in R83 | Must | Bot starts each scene from the menu, many times in a row. | done |
| R87 | "2) (3p) Create 2 complex animations of your choice suitable for the story (e.g. bullets flying, quest item “floating and rotating”)." | 5 | 3 | Must | Barrels: translation plus rotation; the angle is checked against distance / radius. Chef: walking figure that follows. | done |
| R88 | "One should include the movement of an AI-based following agent / object." | 5 | in R87 | Must | Test: Chef reaches the player from every free place of the kitchen, around the tables. | done |
| R89 | "3) (2p) 2D GUI system including menu," | 5 | 2 | Must | R68, R69, R72, R73. | done |
| R90 | "in-game tasks display" | 5 | in R89 | Must | R78, R79. | done |
| R91 | "and button for opening inventory" | 5 | in R89 | Must | R70. | done |
| R92 | "4) (1p) Build a 3D inventory system" | 5 | 1 | Must | Screenshot: the items are real 3D models. | done |
| R93 | "that lets players collect," | 5 | in R92 | Must | Bot collects every item. | done |
| R94 | "inspect," | 5 | in R92 | Must | Screenshot: the chosen item is large, turns, and has a description. | done |
| R95 | "and use items to complete interactive tasks across the game" | 5 | in R92 | Must | Bot uses the key at the cabin (scene 1) and the ingredients at the table (scene 2). | done |
| R96 | "5) (2p) Create a simple Physics system," | 5 | 2 | Must | Bot measures gravity, jump height and landing. | done |
| R97 | "including at least collision detection with all obstacles in the scenes" | 5 | in R96 | Must | Test pushes the player into every obstacle from every side; nothing can be entered. | done |
| R98 | "6) (2p) Create a scene hierarchy / scene graph, where objects work based on a parent - children system" | 5 | 2 | Must | The tree is shown in the info window and matches the picture: Scene, Environment, Player, Enemies. | done |
| R99 | "(e.g. if you move the player, its handheld sword moves with them)" | 5 | in R98 | Must | Test: move and turn the player; the held item keeps the same place in the hand. | done |
| R100 | "7) (2p) Ensure the scene serialization using JSON/XML/other format of your choice" | 5 | 2 | Must | Test: save, change everything, load; the state is identical. | done |
| R101 | "allowing the scene to be saved / loaded in any point" | 5 | in R100 | Must | Bot saves and loads at random moments: in every task, in the air, just after a hit, in both scenes, from the menu. Damaged and missing files are tried too. | done |
| R102 | "8) (2p) Add one complex or original algorithm/math formula/approach (e.g. collision handling using a more advanced technique (see below - not just AABB), a more complex illumination system than the one from the lab etc)." | 5 | 2 | Must | Our choice: illumination with sun, several point lights and a spotlight. Screenshots with each light on and off. | done |
| R103 | "9) (5p) Create at least 5 tasks with their corresponding interactions with the scene / objects (5x1p)." | 5 | 5 | Must | R76 to R82, six tasks. | done |
| R104 | "Points lost for:" ... "displaying all tasks from the start (-2p), not one by one after fulfillment" | 5-6 | -2 | Must | R78. | done |
| R105 | "tasks not distributed in different areas" | 6 | -3 (with R106) | Must | R77. | done |
| R106 | "(and interaction not dependent on the player’s position) (-3p)" | 6 | -3 (with R105) | Must | R82. | done |
| R107 | "no story / connection between tasks according to the initial plan (poster, 2D mechanics) (-10p)" | 6 | -10 | Must | R36, R39, and the poster objects in the camp. | done |
| R108 | "Varied points will be lost if the app crashes in certain scenarios." | 6 | varies | Must | The whole Step 3 test loop. | done |
| R109 | "IMPORTANT: In order to see DIFFERENT effects on various objects in the scenes, you should create different shaders for them, based on their behavior (e.g. from the labs - animated objects, light source, mountains etc)." | 6 | - | Must | List of the shader files and the objects that use them, plus a screenshot of each effect. | done |

## Bonus (pages 6-7)

| No. | Exact wording | Page | Points | Type | How we prove it | Status |
| --- | --- | --- | --- | --- | --- | --- |
| R110 | "Bonus points (obs: if any of the concepts below were already used as “complex and original algorithm/math formula/approache”, you won’t get points twice for the same thing)" | 6 | - | Must | R102 uses illumination, so octree, water and skybox can all count here. | done |
| R111 | "Handling player’s collisions using a complex approach (octrees, BSP trees etc. 2p)." | 6 | 2 | Bonus | Test: the octree gives the same answer as checking every box, for a million random boxes. | done |
| R112 | "Implement water / fluids simulation (lava etc.) using basic directional waves (2p) or an advanced model (e.g. Gerstner, Perlin Noise, FFT 3p)" | 6 | 2 or 3 | Bonus | Screenshots at different times; the shader is compared with the formula. | done |
| R113 | "and explain your method." | 6 | in R112 | Bonus | A short explanation in the README and in the shader comment. | done |
| R114 | "BONUS (varying) for any other element that brings complexity and realism to the scene (e.g. 3D sounds)" | 6 | varies | Bonus | You choose, see the Step 1 report. | done |
| R115 | "Add a skybox (1p) in your scene corresponding to your world (e.g. star sky, red sky etc.)." | 6 | 1 | Bonus | Screenshots in all directions; no visible seams. | done |
| R116 | "You can use a cubemap for that (picture below)." | 6 | - | Allowed | We use a cubemap with the six faces of the picture. | info |
| R117 | "Possible solution for simulating water (directional wave):" ... "Because we suppose that we work in a 3D space where y represents the height, we can deform this y coordinate based on a formula:" | 6 | - | Allowed | y(x, z, t) = 2 × Ai × ((sin(Di · (x, z) × wi + t × φi) + 1) / 2)² - used for the hills (phase 0, Lab 10) and as the base of the water. | info |
| R118 | "Ai = amplitude of the wave" ... "Di = wave direction (depends on x and z)" ... "Wi = wave frequency (w = 2π/L), where L = wave length" ... "φi = phase (depends on speed, φ = S x 2π/L), where S = wave speed" ... "t = time" ... "We noted with • the dot product and with x the classical product (NOT the cross product)" | 7 | - | Allowed | The same names are used in the shaders. | info |

## PDF text that is not a requirement

Title, the headings ("Tasks", "Points", "Part 1 (15p)", "Part 2 (25p)", "Points lost for"), the themes of the other lab groups (pages 2-3), the captions "Where" and "More info here", and the link to GPU Gems chapter 1 (page 7), which explains the water waves.

## Change log

- Step 1: file written after two full readings, as text and as page images.
- After Step 4: status of every row and the proof table.

## Proof

The tests are in `Tests/bot`, for example `bot rules movement 1`. Files are in `GameEngine/Source`. Rows that are not here are only for the team (`team`), about Part 1 (`checked`) or information (`info`).

| No. | Status | Proof | Where |
| --- | --- | --- | --- |
| R2 | done | Part 1 was submitted in November. Part 2 is the folder `GameEngine`. | - |
| R4 | done | The Visual Studio project links only opengl32, glew32 and glfw3. GLM is a header library, Dear ImGui is compiled with the game. | `GameEngine.vcxproj` |
| R5 | done | The folder was compared with the engine from Moodle: only its files and ours are there. | - |
| R15 | done | The README lists every library and font, and says that the models, textures and poster were made with AI. The code was written for this project. | `GameEngine/README.md` |
| R18 | open | A fresh copy builds without warnings with g++ (Debug and Release), with clang, and for Windows with the libraries of the project; the Windows program runs under Wine. **Nobody has built it in Visual Studio yet: one of you must do it.** | `GameEngine.sln` |
| R19 | done | Two code reviews by agents, one of them read every file. A comment stands above every function that does not explain itself by its name. | all files |
| R24 | done | Compared with the untouched engine in the first commit of the folder: no engine file is missing. The changes are listed in `NOTES.md`, sections 4 and 11. | - |
| R25 | done | Test `context`: strict 3.3 core context, forward compatible. Everything is drawn by the `Mesh` of the engine. The bot asks for OpenGL errors after every frame: none. | `Model/mesh`: `initResources()`, `draw()`; `Window/window`: `init()` |
| R26 | done | Three checks, all clean: strict 3.3 core context, builds with `-Wall -Wextra -Wdeprecated`, a search through all code and shaders with the list of removed functions of the OpenGL 3.3 specification. | all files |
| R29 | done | Total Drama Island is a show of Cartoon Network. | - |
| R36 | done | Same campers, Chris, Chef, barrels, flags, three hearts, and the reward of the beach is mentioned at the start. Differences are listed in the README. | `Gui/gui`: `drawStory()`; `Tasks/tasks`: `getTaskText()` |
| R39 | done | Tests `barrels` and `flags`. The numbers are those of the 2D game times 5 (`NOTES.md`, section 12). | `Enemies/barrels`: `rollBarrel()`, `checkHit()`; `Tasks/tasks`: `finishFlag()` |
| R44 | done | See R24 and every row below. | - |
| R45 | done | See R25. | `Model/mesh`: `initResources()`, `draw()` |
| R46 | done | See R26. | all files |
| R47 | done | The search finds none of these names in `Source`: not in our code, not in the engine, not in the shaders. Only two library files contain them: the header of GLEW, which lists every OpenGL function, and an example in `imstb_truetype.h` inside `#if 0`. | all files |
| R48 | done | VAO, VBO, IBO and shaders, like in Labs 2, 3 and 10. | `Model/mesh`: `initResources()` |
| R49 | done | Test `scenes`: both scenes start again and again from the menu. | `Scene/camp`: `buildCamp()`; `Scene/kitchen`: `buildKitchen()` |
| R50 | done | Pictures by day, at sunset and at night. | `Scene/camp`: `buildCamp()` |
| R51 | done | Six rooms with walls, floors and ceilings. Test `walls2`: nobody gets out. | `Scene/kitchen`: `addRoom()`, `addWall()` |
| R52 | done | Hills around the camp and a mountain of 32 m. Test `terrain`. | `Scene/terrain`: `wave()`, `calculateHeight()` |
| R53 | done | Sand, grass, rock and snow, mixed by height and slope. | `Scene/terrain`: `createTerrain()`; shader `Mountain` |
| R54 | done | Every room has its own walls and floor. | `Scene/kitchen`: `addRoom()` |
| R55 | done | About 850 solid objects outside and 370 inside: trees, animals, cabins, characters, boats, a lighthouse, furniture. | `Scene/camp`: `buildCamp()`; `Scene/scenery`: `buildScenery()`; `Scene/kitchen`: `buildKitchen()` |
| R56 | done | Test `models`: no model has more than 3,000 triangles; only the ground (45,000) and the sea (127,000) are larger, because each of them is one mesh for the whole island. The frame time is in the info window. | `Scene/scene`: `isInView()` |
| R57 | done | The things from the poster are in the camp: campfire, totem, torches, dock, cabins, gulls, Chris with his megaphone. The poster itself stands on the beach. | `Scene/camp`: `buildCamp()`; `Scene/scenery`: `buildScenery()` |
| R58 | done | Day and night that change the light, waves, flags in the wind, fire, sharks, gulls, balloons, barrels. Test `lights`. | `Scene/lights`: `updateDayAndNight()`; `Scene/scenery`: `updateScenery()`; shaders `Water`, `Flag`, `Flame` |
| R59 | done | Ingredients that float and turn, the fire of the stove, swinging lamps, Chef, the traps. | `Scene/kitchen`: `updateKitchen()`; shaders `Item`, `Flame` |
| R60 | done | They run with the time of the game, without any key. | `Game/game`: `updateWorld()` |
| R61 | done | Pictures of Gwen and Duncan in both scenes. | `Player/player`: `createPlayer()`; `Scene/character`: `buildCharacter()` |
| R62 | done | Test `movement`: speed, jump and landing are the same from 10 to 1000 frames per second. | `Player/player`: `updatePlayer()`, `readDirection()` |
| R63 | done | The player always falls back. The bot checks in every frame that nobody floats. Only a catapult throws the player through the air. | `Physics/physics`: `moveBody()` |
| R64 | done | Test `movement`: running changes only x and z, turning only the angle around Oy. | `Player/player`: `turnPlayer()`, `readDirection()` |
| R65 | done | Test `camera`: arrows and mouse, and the camera is never inside a wall. | `Player/followCamera`: `rotateCamera()`, `updateCamera()` |
| R66 | done | Test `hand`: every item can be held, in both scenes. Pictures with the flag in the hand. | `Items/inventory`: `holdItem()` |
| R68 | done | Pictures of all windows: menu, loading, story, task, information, inventory, pause, eliminated, winner. Test `windowsizes`. | `Gui/gui`: `drawGui()` |
| R69 | done | Milliseconds for a frame, rendered objects, window size and the tree of the scene. Test `info` compares them with the real values. | `Gui/gui`: `drawInfoWindow()` |
| R70 | done | Test `info` clicks the button "Inventory (I)". | `Gui/gui`: `drawTaskWindow()` |
| R72 | done | Test `scenes`: hundreds of starts of both scenes. | `Gui/gui`: `drawMenu()` |
| R73 | done | Test `quit`: the program ends with exit code 0, from the menu and from the pause window. | `Gui/gui`: `quitGame()` |
| R74 | done | The story continues the one of the 2D part, see R36. | `Gui/gui`: `drawStory()` |
| R75 | done | A story window at the start of each scene, a line from Chris or Chef after every task, and an ending. | `Gui/gui`: `drawStory()`, `drawWonWindow()`; `Tasks/tasks`: `finishTask()` |
| R76 | done | Six tasks. The bot has won whole games, from the menu to the winning window, with both campers. | `Tasks/tasks`: `getTaskText()` |
| R77 | done | Red flag 216 m west, blue flag 183 m east, golden flag 203 m north of the camp, the key and the door in the camp, the ingredients in six rooms, the recipe at the table. | `Scene/trails`: `buildTrails()`; `Scene/kitchen`: `buildKitchen()` |
| R78 | done | The window shows only the current task. | `Gui/gui`: `drawTaskWindow()`; `Tasks/tasks`: `getTaskText()` |
| R79 | done | Test `tasks`: the next task appears by itself. | `Tasks/tasks`: `finishTask()` |
| R80 | done | Touch or E for the flags, E for the key and the ingredients, "Use" or E at the door and at the table. Tests `tasks`, `flags`, `recipe`. | `Tasks/tasks`: `interact()`, `useItem()`, `updateTasks()` |
| R81 | done | The flag flies into the inventory and the catapult works; the gate of the next trial opens; the key appears; the door turns; the ingredients lie on the table; the player wins. | `Tasks/tasks`: `finishFlag()`, `openGates()`, `placeIngredient()` |
| R82 | done | Test `reach`: around every spot, from too far away nothing happens, and nothing works through a wall. | `Tasks/tasks`: `isNear()` |
| R83 | done | See R49 to R60. | `Scene/camp`: `buildCamp()`; `Scene/kitchen`: `buildKitchen()` |
| R84 | done | You played it and said that it is good. The jury decides in the end. | - |
| R85 | done | Test `tasks`: the door opens, the loading screen comes, then the house. | `Tasks/tasks`: `updateTasks()`; `Game/game`: `loadScene()` |
| R86 | done | Test `scenes`. | `Gui/gui`: `drawMenu()` |
| R87 | done | Barrels move and turn at the same time, and the angle fits the distance (test `barrels`). Chef walks after the player. | `Enemies/barrels`: `rollBarrel()`; `Scene/character`: `animateWalk()` |
| R88 | done | Test `chef`: he reaches the player from every free place that was tried, around walls and tables. | `Enemies/chef`: `countSteps()`, `chooseNextPlace()`, `updateChef()` |
| R89 | done | See R68, R69, R72, R73. | `Gui/gui`: `drawMenu()`, `drawInfoWindow()` |
| R90 | done | See R78, R79. | `Gui/gui`: `drawTaskWindow()` |
| R91 | done | See R70. | `Gui/gui`: `drawTaskWindow()` |
| R92 | done | Every item is drawn as its real 3D model. Test `itemmodels`. | `Items/inventory`: `drawItem()`, `drawItems()` |
| R93 | done | Tests `recipe` and `tasks`: every item is collected. | `Tasks/tasks`: `takeItem()`; `Items/inventory`: `addItem()` |
| R94 | done | The chosen item is large, turns and has a description. | `Gui/gui`: `drawInventory()` |
| R95 | done | The key opens the cabin, the ingredients cook the recipe. Tests `tasks`, `recipe`. | `Tasks/tasks`: `useItem()`, `placeIngredient()` |
| R96 | done | Gravity, jumps and falling. Test `movement`: a jump is 2.5 m high and takes 1 s. | `Physics/physics`: `moveBody()` |
| R97 | done | Tests `walls1`, `walls2`, `feet`, `trapped1`, `trapped2`, `swallowed1`, `swallowed2`: the player is pushed against the real triangles of the objects from all sides, and moving walls push the player. Only soft or unreachable things have no collision: grass, flowers, flags, signs high above, birds. | `Physics/physics`: `moveBody()`, `pushOut()`; `Physics/triangle`: `getClosestPoint()` |
| R98 | done | The tree is in the information window: Scene, Environment, Player, Enemies, Items, Water. Test `tree`. | `Scene/node`: `addChild()`, `getWorldMatrix()`; `Scene/scene`: `drawNode()`; `Gui/gui`: `showNode()` |
| R99 | done | Test `hand`: the item keeps its place in the hand while the player runs, turns and jumps. | `Items/inventory`: `holdItem()`; `Scene/node`: `getWorldMatrix()` |
| R100 | done | A text file with every object of the scene and a checksum. Test `save` compares everything before and after, also in a new program. | `Save/save`: `writeGame()`, `writeNode()`, `readGame()`, `readNode()` |
| R101 | done | Tests `states`, `savekeys`, `checkpoints`, `combo`: while running, in the air, during a throw, after a hit, in the story window, in the inventory, in the pause, while the door turns. Test `replay`: after loading, the same keys give exactly the same game. Test `damaged`: a damaged or missing file only gives a message. | `Save/save`: `saveGame()`, `loadGame()`, `restoreGame()` |
| R102 | done | **Our choice for point 8: the light.** Sun or moon, the 16 closest fires and lamps, one spotlight. Test `lights`, pictures by day and at night. Explained in the README. | `Scene/lights`: `findCloseLights()`, `sendLights()`; shader `SimpleFragmentShader.frag` |
| R103 | done | Six tasks, see R76 to R82. | `Tasks/tasks`: `interact()`, `useItem()` |
| R104 | done | See R78. | `Gui/gui`: `drawTaskWindow()` |
| R105 | done | See R77. | `Scene/trails`: `buildTrails()` |
| R106 | done | See R82. | `Tasks/tasks`: `isNear()` |
| R107 | done | See R36, R39 and R57. | `Gui/gui`: `drawStory()`; `Scene/camp`: `buildCamp()` |
| R108 | done | No crash in the last rounds of tests (`NOTES.md`, section 15), also with the memory checks of the compiler. | all files |
| R109 | done | Eight pairs of shaders: Simple, Light, Mountain, Water, Sky, Flag, Item, Flame. | `Scene/resources`: `loadShaders()` |
| R110 | done | Point 8 is the light, so the octree, the waves and the sky count here. | `GameEngine/README.md` |
| R111 | done | Test `octree`: the same answer as looking at every triangle, for one million random boxes. | `Physics/octree`: `find()`; `Physics/physics`: `moveBody()` |
| R112 | done | Four Gerstner waves, high in the deep sea and low in the lagoon, with foam at the shore. | `Scene/sea`: `createSea()`; shader `WaterVertexShader.vert` |
| R113 | done | README, "How the water works", with the letters of the homework. | `GameEngine/README.md` |
| R114 | done | Built: day and night, Chef who finds his way, exact collisions, fourteen kinds of traps, catapults. **You decide which of them you show.** There is no sound. | - |
| R115 | done | Clouds by day and stars by night. Pictures in all directions, no seams. | `Scene/resources`: `loadSky()`; shader `SkyFragmentShader.frag` |
