# glut-projects

A collection of cross-platform 3D C++ games built with **OpenGL**, **GLU**, and **GLUT / FreeGLUT** (Windows, Linux, and macOS).

## Quick Play (Download & Run)

- **Windows / Linux / macOS Releases:** Download the precompiled archive for your OS from the **[GitHub Releases](../../releases/latest)** page (`glut-projects-Windows.zip` includes `3D-Maze.exe`, `puzzle-hunt.exe`, and the required DLLs so you can unzip and double-click to play).
- **Linux (Direct from Repo):** Precompiled Linux binaries are also included in [`compiled/linux/`](./compiled/linux):
  ```bash
  chmod +x compiled/linux/3d-maze compiled/linux/puzzle-hunt
  ./compiled/linux/3d-maze
  ./compiled/linux/puzzle-hunt
  ```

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

## Building from Source

### Option 1: Code::Blocks (Windows & Linux)
Open `3D-Maze/3D-Maze.cbp` or `puzzle-hunt/puzzle-hunt.cbp` in **Code::Blocks** and select the build target matching your OS and GLUT setup:

- **Windows (FreeGLUT):** `Release (Windows FreeGLUT)` or `Debug (Windows FreeGLUT)` — links `freeglut`, `opengl32`, `glu32`, `winmm`, `gdi32`.
- **Windows (Classic GLUT32):** `Release (Windows GLUT32)` or `Debug (Windows GLUT32)` — links `glut32`, `opengl32`, `glu32`, `winmm`, `gdi32`.
- **Linux / Unix:** `Release (Unix)` or `Debug (Unix)` — links `glut`, `GL`, `GLU`.

> **Note for Windows Code::Blocks users:** Make sure your MinGW compiler has `GL/glut.h` in its `include/GL` folder and `libfreeglut.a` (or `libglut32.a`) in its `lib` folder (or configured in Code::Blocks *Settings → Compiler → Search directories*).

### Option 2: Command Line

#### Linux (Debian/Ubuntu)
```bash
sudo apt update
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev

g++ -Wall -O2 3D-Maze/main.cpp -o compiled/linux/3d-maze -lglut -lGL -lGLU
g++ -Wall -O2 puzzle-hunt/main.cpp -o compiled/linux/puzzle-hunt -lglut -lGL -lGLU
```

#### Windows (MinGW-w64 / MSYS2)
```bash
# With FreeGLUT:
g++ -Wall -O2 3D-Maze/main.cpp -o 3D-Maze.exe -lfreeglut -lopengl32 -lglu32 -lwinmm -lgdi32
g++ -Wall -O2 puzzle-hunt/main.cpp -o puzzle-hunt.exe -lfreeglut -lopengl32 -lglu32 -lwinmm -lgdi32

# Or with classic GLUT32:
g++ -Wall -O2 3D-Maze/main.cpp -o 3D-Maze.exe -lglut32 -lopengl32 -lglu32 -lwinmm -lgdi32
g++ -Wall -O2 puzzle-hunt/main.cpp -o puzzle-hunt.exe -lglut32 -lopengl32 -lglu32 -lwinmm -lgdi32
```

#### macOS
```bash
clang++ -Wall -O2 -Wno-deprecated-declarations 3D-Maze/main.cpp -o 3d-maze -framework GLUT -framework OpenGL
clang++ -Wall -O2 -Wno-deprecated-declarations puzzle-hunt/main.cpp -o puzzle-hunt -framework GLUT -framework OpenGL
```

## Repository Structure

```text
.
├── .github/workflows/  # CI workflow for Windows, Linux, and macOS release builds
├── 3D-Maze/            # First-person 3D maze game
├── compiled/           # Precompiled binaries included in the repository
├── puzzle-hunt/        # First-person 3D treasure hunt game
├── .gitignore          # Shared ignore rules for build artifacts and saves
└── README.md
```
