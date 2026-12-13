**ITS JUST FALLING SAND GUYS NOTHING SERIOUS TO READ ABOUT**

# Falling Sand

A little C++ and OpenGL sandbox where colorful sand falls, piles up, and finds its way around whatever you draw in its path.

![Colorful falling sand flowing around hand-drawn concrete obstacles](<Falling Sand.png>)

After mountains and the Moon, I went in the opposite direction: a flat screen, a stream of sand, and a few simple movement rules. Draw a ramp, build a container, cut a hole in it, and watch what happens. The changing sand colors leave layers that make the movement surprisingly satisfying to look at.

## What it does

- Continuously drops sand from a small source at the top of the screen.
- Moves grains downward when possible, or diagonally when the space below is blocked.
- Lets you draw concrete obstacles and erase both obstacles and sand.
- Changes the color of newly emitted sand roughly once per second, leaving colored layers in the piles.
- Shows an FPS counter and saves screenshots directly from the viewer.

The default simulation grid is **640 × 900 cells**. This is a cellular sand simulation, not a rigid-body or physically calibrated granular-material solver.

## How it works

The active simulation runs on the GPU using **two OpenGL compute passes**:

1. **Movement and destination claims:** each sand cell checks the previous state, tries downward movement first, then the two downward diagonals. An SSBO and `atomicCompSwap` are used to reserve destinations when grains compete for the same cell. A coordinate hash chooses which diagonal to try first.
2. **State update:** the second pass writes the claimed values into the next state texture and applies the input mask for the sand source, concrete, and erasing.

The state is stored in two **integer textures** that swap roles each frame. A fullscreen quad reads the current texture and colors each cell according to its material ID. Compute workgroups are **16 × 16**.

The CPU handles mouse input and uploads the brush mask; the grain updates happen in the compute shaders. Brush strokes are interpolated while drawing concrete to avoid gaps during fast mouse movement.

The main update path lives in [main.cpp](<src/main.cpp>), with movement in [shader.comp](<src/shader.comp>), state writing in [shader1.comp](<src/shader1.comp>), and coloring in [shader.fs](<src/shader.fs>). The repository also contains an earlier CPU update function and fragment-shader simulation code, but those do not drive the current simulation loop.

## Controls

| Input | Action |
| --- | --- |
| **Left mouse button** | Draw concrete |
| **Right mouse button** | Erase sand and concrete |
| **P** | Save a timestamped PNG screenshot |
| **Z** | Toggle wireframe for the fullscreen quad |
| **Escape** | Exit |

Sand comes from the built-in source; the mouse draws obstacles rather than emitting sand. The brush radius is currently fixed at five cells. There is no pause or reset control in this version, and the simulation takes one update per rendered frame, so its pace depends on frame rate.

## Build and run

**C++17 · OpenGL 4.3 · GLFW · GLAD · GLM · stb**

The supplied setup targets Windows with MinGW-w64. OpenGL **4.3 or newer** is required for compute shaders and shader storage buffers.

Run from the project root in PowerShell:

```powershell
New-Item -ItemType Directory -Force build | Out-Null

g++ -std=c++17 -O2 -Iinclude -Llib src/main.cpp src/stb_image.cpp src/glad.c -lglfw3 -lgdi32 -lopengl32 -o build/main.exe

.\build\main.exe
```

Keep the working directory at the project root so the shader paths resolve. Screenshots are saved there too. GLFW, GLAD, and GLM are included in the source package; stb handles PNG output, and a small bitmap-font HUD displays the frame rate.

No mountains. No Moon. Just sand.
