# Raytrace

A single-file, zero-dependency ray tracer in plain C. No libraries, no build
system, no setup — one `.c` file, `libm`, and a compiler.

It renders a four-sphere scene with a checkerboard floor, hard shadows,
Blinn-Phong highlights, recursive reflections (up to 4 bounces), a gradient
sky with a sun disc, 4×4 supersampling, and gamma correction. Output is a
binary PPM written to stdout.

## The scene

![Rendered scene](https://github.com/PoeticDeath/RayTrace/raw/main/scene.jpg)

## Build & run

```bash
gcc raytrace.c -o raytrace -lm && ./raytrace > scene.ppm && convert scene.ppm scene.jpg
```

That's it. `scene.ppm` is the raw render; `convert` (ImageMagick) turns it
into a JPEG. No PPM viewer required.

- **Requirements:** any C compiler, `libm`, and ImageMagick's `convert` for
  the JPEG step (optional — `scene.ppm` opens in most viewers).
- **Resolution:** 1920×1200, 16 samples per pixel. Expect a few seconds on a
  modern machine; it is single-threaded by design.

## What's in the box

| Feature | How |
|---|---|
| Vector math | 15-line `Vec` struct — add/sub/mul/dot/norm |
| Geometry | Ray–sphere intersection via the quadratic formula |
| Shading | Lambert diffuse + ambient, hard shadows from a directional sun |
| Specular | Blinn-Phong highlight, tight exponent (120) for a crisp glint |
| Reflection | Fully reflective metal, faint grazing reflection on diffuse, 4 bounces |
| Anti-aliasing | 4×4 supersampling per pixel |
| Sky | Vertical gradient + `pow(dot(rd, sun), 400)` sun disc |
| Color | Gamma-corrected output (`sqrt(v)`) |

## Tweaking it

Everything lives in plain arrays and constants:

- **Scene:** edit the `spheres[]` table — center, color, radius, `metal` flag.
- **Camera:** `eye`, `look`, `right` in `main()`.
- **Sun:** `light_dir` — normalize any direction you like.
- **Quality:** drop `SS` to 2 for a fast preview, raise `W`/`H` for prints.

## Why it's cool

- **~135 lines.** The whole renderer, shading, shadows, and reflections.
- **No allocations, no heap, no structs beyond `Vec` and `Sphere`.**
- **Readable math.** The intersection, shading, and reflection code map
  one-to-one to the textbook formulas.
- **Hackable.** Add a plane, a box, refraction, a point light — the trace
  function is a single recursive call.
