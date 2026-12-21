# Native software renderer

user/raster.c is a freestanding geometry unit. Its only target is an
RGB surface in the caller. It receives dimensions, a rectangular
viewport and capacity in samples. A sample stores 32-bit depth and
an unsigned identifier. begin3 clears only the active region. Failed
setup leaves drawing and picking inert. The caller owns all storage.

## Geometry

X and Y follow the plan. Z increases with height. A positive yaw rotates
the projected X axis toward screen bottom. Translation and scaling
of unit cubes generate eight corners. Three dot products apply the
camera basis. For yaw angle A and tilt B the rows are

```
 cos A          -sin A         0
 sin A sin B     cos A sin B  -cos B
 sin A cos B     cos A cos B   sin B
```

Subtract the third component from camera distance 1250. Clip triangles
against distance 64 before projection, forming at most four vertices.
The perspective scale is focal length divided by distance. Orthographic
mode uses focal length divided by 1250. Projected bounds are intersected
with the viewport and samples are evaluated at pixel centres. Input
coordinates are bounded to ±4096 and scale to 10–400 percent before
float-to-int conversion. Degenerate and reverse-wound faces are culled.

A nearer fragment wins by interpolated reciprocal distance in perspective
or inverted linear distance in orthographic mode. Colour and object
identifier change together. Circular marker fragments obey the same
depth test. Flat block materials use six precomputed face intensities.
There is no independent, potentially stale hit rectangle for a mesh.

## Verification

Only raster.o enables baseline SSE2. The kernel uses FXSAVE64 and
FXRSTOR64 in kernel/task.c. Each boot runs two worker threads through
10,000 XMM1 and general-register preservation checks apiece before
Ring 3 graphics. No AVX state is needed. Run make raster-test for
Clang ASan and UBSan and make test for the shared guest fixtures.
The near-plane fixture puts the apex 40 units away and the base
150 units away. Its clipped polygon must win at the centre pixel.
