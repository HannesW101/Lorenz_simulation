# Lorenz Simulation

<img width="1631" height="1142" alt="image" src="https://github.com/user-attachments/assets/235d2d23-fd73-4d99-8f63-4476712218e6" />

## Overview

A real-time, interactive simulation and visualisation of the Lorenz attractor implemented in C++ using SFML for rendering. The program simulates two nearly identical trajectories to demonstrate sensitivity to initial conditions, with per-particle trails and a 3D-to-2D camera projection. The code is written for C++20 and includes optional parallel integration via OpenMP.

## Features

* Runge–Kutta 4th order integration of the Lorenz system.
* Two sets of trajectories (original + perturbed) rendered with separate colours.
* Per-particle trails with configurable length.
* Interactive camera: click-and-drag rotation and mouse-wheel zoom.
* Configurable simulation parameters (time-step, Lorenz parameters, number of particles).
* Optional parallel integration using OpenMP for CPU-bound workloads.
* CMake-based build system.

## Dependencies

* SFML (graphics and windowing)
* OpenMP (optional; for parallel integration)
* CMake (to configure and generate the build)
* A modern C++ compiler with C++20 support (GCC, Clang, or MSVC)

> The project CMake configuration attempts to fetch/build SFML automatically (using `FetchContent`), and will link OpenMP if available. Adjust `CMAKE_PREFIX_PATH` or install SFML system-wide if you prefer a prebuilt library.

## Building

### Unix-like (Linux/macOS)

```bash
# create an out-of-source build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
# executable will be in build/bin (per CMake config)
```

If you want to force-disable OpenMP:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DOpenMP_CXX=OFF
cmake --build build -- -j
```

If CMake fails to find SFML and you have it installed system-wide, point CMake at the install prefix:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/sfml
cmake --build build -- -j
```

### Windows (MSVC)

Open a Visual Studio Developer Command Prompt or use the CMake GUI:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Notes:

* The CMakeLists provided requests C++20.
* If using MSVC, ensure the OpenMP toolset is available or disable it in CMake if not required.

## Running

Run the built executable (e.g., `build/bin/LorenzSimulation` or `build/Release/LorenzSimulation.exe`).

The program selects a fullscreen mode entry by index in the source; if you prefer a specific resolution or wish to force windowed mode, adjust the `sf::VideoMode::getFullscreenModes()[5]` and `sf::State::Windowed` selection in `main()`.

## Controls

* Left mouse button + drag: rotate camera (azimuth/elevation)
* Mouse wheel: zoom in/out
* Close window: exit application

## Configuration

Key simulation settings are defined in `main()`:

* `dt` — integration time step (default `0.008f`)
* `sigma`, `rho`, `beta` — Lorenz system parameters (default `10`, `28`, `8/3`)
* `n` — number of particles / circles (default in provided source: `500`)
* `max_trail_len` — maximum trail length per particle (default `400`)

Adjust these values at compile-time or refactor to read from a configuration file/command-line flags if you want run-time configurability.

## Performance and Optimisation Notes

* The integration step (RK4) is CPU-bound and parallel across particles; enabling OpenMP provides scaling on multi-core systems for large particle counts.
* Avoid per-frame heap allocations for vertex data. Instead:

  * Pre-allocate `sf::VertexArray` instances once per trail and update vertices in-place each frame (recommended for small-to-moderate workloads).
  * For large numbers of vertices/trails, batch vertex data into `sf::VertexBuffer` (GPU-side VBO) and use `update()` to transfer a single contiguous block per frame; set usage to `Stream` or `Dynamic`.
* Replace `std::deque` with a circular buffer (ring buffer based on `std::vector`) if you require lower per-element overhead and better cache locality.
* Minimise draw calls by batching trails where possible (single draw for multiple trails) and by reusing vertex buffers/arrays.
* Keep all rendering and any calls into SFML on the main thread — SFML is not thread-safe for drawing operations. Parallelism should be limited to pure computation (integration, density accumulation, etc.).

## Suggested Improvements

* Provide command-line options to choose rendering mode (windowed/fullscreen), number of particles, trail length, and whether to enable OpenMP.
* Replace per-trail `sf::VertexArray` construction with a pooled or pre-allocated vertex storage.
* Implement a ring buffer for trails to avoid `deque` overhead.
* Add a shader-based fade for trails and/or a GPU-based density heatmap to visualise attractor occupancy.
* Add an option to record frames or output simulation data for offline analysis.

## Contributing

Contributions are welcome. Suggested workflow:

1. Fork the repository.
2. Create a feature branch for your changes.
3. Implement changes and add tests where applicable.
4. Open a pull request with a clear description of the change and rationale.

When contributing, follow the repository style (C++20, no global state where avoidable, single-threaded rendering) and document any new CMake options or third-party dependencies.

## Troubleshooting

* **SFML not found by CMake**: install SFML from your package manager or provide `-DCMAKE_PREFIX_PATH` pointing to the SFML install directory, or allow CMake to fetch and build SFML via `FetchContent`.
* **Application crashes on startup with fullscreen mode selection**: the source selects a fullscreen mode index; the chosen index may be out of range on some hardware. Replace `sf::VideoMode::getFullscreenModes()[5]` with a safe selection or `sf::VideoMode(1280, 720)` for a fixed resolution.
* **Poor performance with high particle counts**: switch to pre-allocated vertex arrays or `sf::VertexBuffer`, and enable OpenMP for integration if CPU-bound.

## License

This project is provided under the MIT License.

## Contact

For technical questions about the implementation, open an issue in the repository or submit a pull request with the proposed change and a short justification.
