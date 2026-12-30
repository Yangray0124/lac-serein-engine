# Runtime architecture

Runtime::Runtime is a static C++17 library. Runtime.h exposes the application lifecycle, input, optional free camera and capture. Runtime.cpp owns the Win32 message loop and backend startup. The host supplies a View and controls all content. HelloCube is built only in standalone mode.

Terrain.h is an optional square grid reader. ALP1 stores a four-byte ASCII signature, little-endian uint32 side length (2 to 4096), float32 world span, row-major float32 heights and linear RGBA8 colors. X increases right, Z decreases down the grid and Y is height. Grid origin is centered horizontally. Only load trusted data. The reader allocates the whole mesh.
Optional runtime_surfaces installs a generated forward object shader in the build directory. SurfaceLayers.h manages resource lifetime. Projection.hlsli blends three axis projections. Consumers supply all content, layer semantics and shading rules.
Projection.hlsli uses world-space triangular lattice transforms, explicit gradients, inverse normal rotation, noise and height-based blending. Packed input is selected by the consumer.
createIndexed reads trusted TRI1 meshes (signature, uint32 vertex/index counts, float span, float3 positions, RGBA8, uint32 indices). Normals use area-weighted faces. Fly camera accepts either mouse button and raw relative deltas.
