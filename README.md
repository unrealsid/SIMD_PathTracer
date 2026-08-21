# SIMD_PathTracer
A SIMD port of the Raytracing in One Weekend Ebook: https://raytracing.github.io/books/RayTracingInOneWeekend.html

# Flags and run modes

Two executables come out of the build. Both use the SIMD (SSE, 4-wide) tracer

| Target | Entry point | Purpose |
| --- | --- | --- |
| `PathTracing` | `source/main.cpp` | Console. Renders one frame and writes ASCII P3 to stdout. |
| `PathTracingViewer` | `source/viewer_main.cpp` | Win32 window, re-renders in a loop. |

# Performance Benchmarks

These benchmarks were tested only for rendering against the Raytracing in One Weekend book.
The original code of Raytracing in One Weekend was modified to write the colors to an array in memory rather than directly to a text file like the original 
source material. The performance benchmarks are computed against the console version of the code.

## Development Scene

![alt text](references/image.png)

## Final Scene

![img.png](references/img.png)


## Comparison Benchmarks Between Scalar and Vector Code
These benchmarks were run only for the development scene at different window sizes. 

![alt text](references/chart.png)

![alt text](references/speedup.png)

---

## Building

vcpkg is required. Clone and place it under the repository folder root  at `vcpkg/`. 
It runs in **classic mode** there is no `vcpkg.json` manifest, so packages are installed once by hand rather than
restored automatically at configure time. `glm` is the only real dependency I've used.

### Packages

| Package | Version | 
| --- | --- |
| `glm` | 1.0.3 |


After cloning vcpkg and setting it up, run:

```
.\vcpkg\vcpkg.exe install glm:x64-windows
```

`.\vcpkg\vcpkg.exe list` shows currently present packages.

### Configure and build

CMake needs the vcpkg toolchain file, or `find_package(glm CONFIG REQUIRED)` fails:

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

The Visual Studio generator is multi-config: the configuration is chosen when you build,
not when you configure. `-DCMAKE_BUILD_TYPE=Release` is silently ignored here, so the
`--config` flag is the one that matters.

```
cmake --build build --config Release
```

Both targets build by default; add `--target PathTracing` or `--target PathTracingViewer`
for one. Binaries land in `build/Release/`.

MSVC only — the code uses `_aligned_free`, `/arch:AVX2`, and SVML (`_mm_sin_ps`). Needs an
FMA3-capable CPU: Haswell (2013) or newer.

---

## Console

```
PathTracing <width>
```

`<width>` also accepts `WxH`, but only the width is used — height comes from
`Camera4::aspect_ratio` (16:9). Redirect stdout to keep the image:

```bash
PathTracing 400 > out.ppm
```

## Viewer

```
PathTracingViewer [width]
```

Width defaults to 400. `Esc` or closing the window quits. The overlay shows FPS,
frame time, and render time.

> **The window only appears after the first frame finishes.** 

---

## Where to change settings

| Setting | File | Symbol |
| --- | --- | --- |
| Scene, samples per pixel, max depth | `include/scene.h` | `RenderSettings render_settings` |
| FOV, `lookfrom`, `lookat`, `vup`, defocus, focus distance | `source/scene.cpp` | `scene_camera()` |
| Sphere list for each scene | `source/scene.cpp` | `build_development_scene()`, `build_final_scene()` |
| Aspect ratio, anti-aliasing toggle | `include/camera.h` | `Camera4::aspect_ratio`, `Camera4::use_aa` |

```cpp
//include/scene.h
struct RenderSettings
{
    SceneSelection scene = SceneSelection::Development;
    int samples_per_pixel = 10;
    int max_depth = 10;
};
```

`draw_frame()` tracks what the scene and camera were last built from and rebuilds
when width, scene, samples, or depth changes, so edits to `render_settings` take
effect on the next frame rather than being silently ignored.

The values in `Camera4` are defaults only — `init()` overwrites vfov, lookfrom,
lookat, vup, defocus angle, focus distance, samples, and depth from
`scene_camera()` and `render_settings`. Change those, not `Camera4`.

---

## Scenes

`SceneSelection` in `include/scene.h`:

| Value | Objects | Camera | Use |
| --- | --- | --- | --- |
| `Development` | 5 | `vfov 45`, `lookfrom (-2,2,1)`, `lookat (0,0,-1)`, no defocus | Interactive. ~1.2 s/frame at 400px, 10 spp. |
| `Final` | 485 | `vfov 20`, `lookfrom (13,2,3)`, `lookat (0,0,0)`, `defocus_angle 0.6`, `focus_dist 10` | Chapter 14 render. |

---

## Compile-time flags

In `CMakeLists.txt`:

| Setting | Effect |
| --- | --- |
| `/FAsc` | Emits `.cod` assembly listings next to the objects. 
| `/Zi` + `/DEBUG` | PDB without changing codegen, so a profiler can map samples to source lines in an optimised build. |
| `INTERPROCEDURAL_OPTIMIZATION_RELEASE` | LTCG. The `vec3x4` helpers live in their own `.cpp`; without this every `dot`/`normalize`/`subtract` is a real call passing a 48-byte struct through memory. Measured at 2.3× on its own. |

# TODO: 
1. Cleanup: Merge certain parameters so they're easier to modify
2. Improve Materials. 
3. Upload updated raytracing in one weekend benchmark code
4. run_benchmark.py won't run till number 3 is complete


