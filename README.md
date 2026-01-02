# Black Hole Lensing Simulation (C++/OpenGL)

A real‑time black hole visualizer that renders gravitational lensing using a GPU fragment shader and a physically motivated null‑geodesic integrator in the ray plane. It includes a CPU fallback path, an interactive camera, a traveling light‑ray overlay, and a starfield background.

## Features
- GPU fragment shader ray tracing with a Schwarzschild‑like bending model
- CPU renderer fallback with texture upload to a fullscreen quad
- Camera controls with yaw/pitch and WASD translation + Shift sprint
- Traveling light‑ray overlay showing deflection as it approaches the hole
- Starfield background with randomized twinkling stars
- VSync disabled for uncapped frame rate

## Controls
- Move: `W` `A` `S` `D`
- Sprint: `Shift`
- Rotate: Arrow keys `←` `→` `↑` `↓`
- Zoom: `Z` (in), `X` (out)

## Requirements
- Windows 10 or later
- Visual Studio 2019+ or Build Tools (MSVC) with C++17
- CMake 3.16+
- A GPU/driver exposing modern OpenGL via `wglGetProcAddress`

## Quick Start
1. Configure:
   ```powershell
   cmake -S . -B build
   ```
2. Build:
   ```powershell
   cmake --build build --config Release
   ```
3. Run:
   ```powershell
   build\Release\BlackHole.exe
   ```

## Project Structure
- `CMakeLists.txt` — build configuration for a Win32 executable
- `src/app.hpp` — shared types, globals, OpenGL function pointers
- `src/app_state.cpp` — global state definitions
- `src/window.cpp` — Win32 window, WGL context setup, input handling
- `src/shader.cpp` — GLSL program creation and uniform locations
- `src/render.cpp` — CPU renderer, texture setup, quad draw, light‑ray overlay
- `src/camera.cpp` — camera basis update and WASD movement
- `src/main.cpp` — main loop, GPU uniform updates, swap buffers

## How It Works
- The fragment shader computes a per‑pixel viewing ray from the camera basis (`uFwd`, `uRight`, `uUp`, `uCamPos`) and integrates a 2D null‑geodesic in the ray plane using the orbit equation `d²u/dφ² + u = 3Mu²` with `u = 1/r`. Crossing of the accretion‑disk plane triggers shading with Doppler beaming and gravitational redshift. A photon‑ring glow is accumulated near the photon sphere (`r ≈ 3M`).
- The CPU path renders the same scene by marching rays and uploads the buffer as a texture to a fullscreen quad.

## Configuration
- Resolution: change `gWidth`, `gHeight` in `src/app_state.cpp`
- Field of view: set via uniform in `src/main.cpp`
- Disk inclination: edit `gDiskN` in `src/app_state.cpp`
- Light‑ray overlay speed: adjust time factor in `src/render.cpp`

## Performance Tips
- GPU path activates automatically if shader functions resolve via `wglGetProcAddress`
- VSync is disabled during context init; if you want display‑synced rendering, re‑enable `wglSwapIntervalEXT(1)` in `src/window.cpp`
- For very high resolutions, prefer the GPU path; the CPU path is multithreaded but intended as a fallback

## Troubleshooting
- Blank window or slow rendering: verify your GPU driver exposes GLSL functions; otherwise the app falls back to CPU
- Link errors on Windows: ensure MSVC toolchain and Windows SDK are installed; re‑run CMake configure
- If you see tearing, enable vsync in `src/window.cpp`

## Notes on Accuracy
This is a visual simulator optimized for interactivity. The geodesic integrator captures the qualitative behavior (shadow, photon ring, disk beaming), but it is not a full general‑relativistic renderer across the entire field of view. For higher fidelity, extend to a 3D null‑geodesic integrator with conserved quantities in `(r, θ, φ)`.

## License
No license specified. Add a license file if you plan to distribute or open‑source.

