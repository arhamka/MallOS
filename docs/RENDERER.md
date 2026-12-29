# Native software renderer

## Graphite and Midnight

The material pass shades silver structural faces and muted shop
facades against a charcoal background. Labels, the selected outline
and the incident, power and lighting layers share [MallUI](MALLUI.md)
colours. A palette change invalidates the material and image caches.
The same catalog coordinates, depth test, object IDs and permission
filters serve both themes. Motion still uses the selected render
profile. The [screens](M72_REPORT.md) include both appearances.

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

## Tideway scene integration

Open Floor map and select 3D digital twin. Drag with the left button
to orbit and tilt, with the right or middle button to pan. Use the wheel
to zoom. The four-pixel threshold distinguishes a drag from a pick.
The controls below the viewport also support projection, reset, zoom,
orbit, tilt and pan. Select All, Explode and Gap + or Gap - to vary
vertical separation. Select a floor to isolate it. Use 2D floor plan
to return to the original viewer.

The guest builds static boxes once per authorized plan, using the actual
700 by 400 coordinate system. The full plan currently yields 434
solids. Shades, shelving, steps and partitions are schematic. Each
solid refers to a plan ID. Height follows floor order. Markers follow
the floor transform at their exact plan coordinates. Choosing Next
match is explicit list navigation, independent of visibility. Mouse
picks always use the front fragment ID. Opening details routes to the
existing authorized views. Camera selection uses the existing audited
tile subscription. There is no new command protocol.

The 726 by 410 viewport uses one 32-bit colour and two 32-bit
visibility words per pixel, 3,575,808 page-rounded bytes reserved once
from the shell video heap. Static geometry remains separate from the
per-frame material data. Changes to selection, search, pose, layer,
availability or incident state invalidate cached pixels. The integer
edge loop uses four subpixel bits and encoded unsigned reciprocal depth.
Large projected triangles use a floating interpolation path to keep
intermediate products bounded. The composited shell backbuffer is
presented after overlays and controls.

Select Orbit 360 for a time-based full turn. Stop orbit or drag to
take control. Enable Performance mode in Settings to reduce decorative
geometry on slower guests. Use Save workstation preferences to persist
display flags. See [measured active rates](TEST_REPORT.md#interactive-orbit-after-34f01b7).

The arrow beside the layer name opens a scoped dropdown. Use Tab,
Up or Down and Enter, or click a row. Escape and outside clicks close
the menu without acting on the scene. The name still cycles layers.
Hover or focus the camera buttons for the zoom, tilt, rotation and
pan hints. The list and cycle action share the same grant check.
The tenant menu offers All layers and Shops. The server filters the
underlying data independently. See scripts/twin_test.py for the
administrator to tenant handover and restricted row test.

## M7.1 motion cost

A timed orbit with no other changes presents just the 726 × 410
viewport at 1280 × 720. Input, server updates, popovers, transitions
and HD layout use the full composition. Quality uses native resolution.
Balanced uses half width and height for motion after eight or more
samples averaging over 11 raster ticks. Performance also removes small
decorative solids, enables reduced motion initially and uses 363 × 205
while moving. A final native frame restores stationary resolution.
Picking maps to the visible ID buffer at the same scale as color.
All modes reuse the same scene allocation. A hidden camera unsubscribes,
and the visible four-slot grid and single preview refresh at 92 ticks
per slot in rotation and 300 ticks per single read. The client blanks
stale images immediately and still enforces the two-second frame limit.
