# Runtime

Reusable C++17 application library for Windows x64. The public API exposes Wicked Engine scenes, so an application can use its renderer and component system directly. One window and one active view per process.

## Standalone sample

Install Git and Visual Studio 2022 Build Tools with MSVC x64, Windows SDK, CMake 3.26+ and Ninja. Run build.cmd from this directory. It obtains Wicked Engine v0.72.106 if needed. Launch Build/HelloCube.exe. The first launch compiles shaders. Use WASD, right drag, wheel, Shift and Q/E to fly. Escape closes the window.

For a test run, pass dx12 alwaysactive verify. The sample captures cube.jpg at frame 600 and exits.

## Use in an application

Place this checkout next to a new project. Bootstrap the dependency with build.cmd once, then copy examples/HelloCube.cpp into the new project as Main.cpp and use this CMakeLists.txt.

```cmake
cmake_minimum_required(VERSION 3.26)
project(MyApp LANGUAGES C CXX)
add_subdirectory("../Engine" runtime)
runtime_app(MyApp Main.cpp)
```

From a VS x64 developer prompt run cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Release and cmake --build Build --target MyApp. To reuse a separate upstream checkout, set RUNTIME_WICKED_DIR to its absolute path at configure time.

Pass a process-lifetime View to runtime::run. Implement start() for scene creation and tick(dt) for updates. Use input.keys for held keys and input.taps for press events. FlyCamera is optional. Override Compose for overlays and afterFrame for screenshots. Relative asset paths resolve from the executable directory. Ship the shaders directory and dxcompiler.dll alongside the executable.

## Dependencies

Wicked Engine v0.72.106 (MIT, copyright 2026 Turánszki János) includes Jolt and other components. Review upstream [license](https://github.com/turanszkij/WickedEngine/blob/v0.72.106/LICENSE.txt) and [third-party notices](https://github.com/turanszkij/WickedEngine/blob/v0.72.106/third_party_software.txt) before redistribution. This project's own distribution license has not been selected.


## Optional surface layers

Call runtime_surfaces(target absolute_path_to_SurfacePolicy.hlsli) after runtime_app. Keep a runtime::SurfaceLayers instance alive while the bound opaque PBR material is visible. bind accepts four path prefixes for paired -Diffuse.jpg and -nor_gl.jpg files. It reserves material userdata and expects descriptor indices below 32768. Projection.hlsli supplies world-axis blending. The consumer supplies the pixel policy, which must check the userdata marker and bypass unrelated shader variants. This integration targets the pinned forward object shader. Recheck the insertion markers on upstream upgrades.
For packed data pass true as the third bind argument. Use -ColorHeight.png (RGB albedo, A height) and -NormalRA.png (RG OpenGL normal XY, B roughness, A occlusion). projectLayer uses triangular stochastic projection. rtHeightWeights takes four normalized coverage values and four relative heights.
Hold left or right mouse button and move to rotate. Relative mouse devices use raw deltas during capture. Absolute devices fall back to cursor motion.
