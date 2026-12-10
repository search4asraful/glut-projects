# glut-projects

A collection of 3D C++ games built with **OpenGL**, **GLU**, and **FreeGLUT**.

## Projects

### 1. [3D-Maze](./3D-Maze)
A first-person 3D maze explorer where you navigate through procedurally generated labyrinths, collect 3 keys per level, and reach the exit before the timer runs out.

- **Levels:**
  1. *Crypt of Shadows* (11×11, 180s)
  2. *Sunken Catacombs* (15×15, 240s)
  3. *Abyssal Labyrinth* (21×21, 300s)
- **Controls:**
  - `W` `A` `S` `D` / Arrow Keys — Move / Turn
  - `Mouse` — Look around
  - `Shift` — Sprint
  - `M` — Toggle minimap
  - `Tab` — Toggle expanded tactical map
  - `F` — Place manual breadcrumb marker
  - `Q` — Trigger sonar pulse
  - `R` — Restart current level
  - `Esc` — Pause / Resume

---

### 2. [puzzle-hunt](./puzzle-hunt)
A first-person 3D treasure hunt and deduction game featuring procedurally generated chapters, torn parchment clues, rigged floor traps, and a persistent save system.

- **Controls:**
  - `W` `A` `S` `D` / Arrow Keys — Move
  - `Mouse` — Look around
  - `T` — View / Close Torn Parchment clue
  - `I` — Inspect looked-at object
  - `E` — Claim looked-at relic
  - `Esc` — Pause menu (`S` to save & return to menu, `Q` to save & quit)

## Prerequisites

- **C++ compiler** (`g++` / GCC)
- **FreeGLUT**, **OpenGL**, **GLU**, and **Xxf86vm** development libraries

On Debian/Ubuntu:
```bash
sudo apt update
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev libxxf86vm-dev
```

## Building & Running

### Option 1: Code::Blocks
Open either `.cbp` project file in Code::Blocks (`3D-Maze/3D-Maze.cbp` or `puzzle-hunt/puzzle-hunt.cbp`) and build/run the **Debug** or **Release** target.

### Option 2: Command Line (`g++`)
```bash
# Build and run 3D-Maze
cd 3D-Maze
g++ -Wall -O2 main.cpp -o bin/3d_maze -lglut -lGL -lGLU -lXxf86vm
./bin/3d_maze

# Build and run puzzle-hunt
cd puzzle-hunt
g++ -Wall -O2 main.cpp -o bin/puzzle-hunt -lglut -lGL -lGLU -lXxf86vm
./bin/puzzle-hunt
```

## Repository Structure

```text
.
├── 3D-Maze/          # First-person 3D maze game
├── puzzle-hunt/      # First-person 3D treasure hunt game
├── .gitignore        # Shared ignore rules for all existing & upcoming projects
└── README.md
```
