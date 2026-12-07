🐱 Baton The Cat Solar System

A cozy 3D solar system built from scratch in **modern OpenGL 3.3 (core profile)** and C++17. A fat,
 sleepy ginger cat sits where the Sun should be and glows warm orange. Around him orbit a yarn ball, a donut, a cookie and a tennis ball, some with tiny moons, while baguettes and slices of cheese drift slowly through space under a dreamy nebula sky.

Made as Lab 3 for a Computer Graphics course.

<img width="1006" height="582" alt="Знімок екрана 2026-12-07 194235" src="https://github.com/user-attachments/assets/15057e73-5c4b-45f3-bed3-1b7f8c19a6e8" />

<img width="1010" height="607" alt="Знімок екрана 2026-12-07 194322" src="https://github.com/user-attachments/assets/deae6ca5-b686-448a-8459-4ffeeb91d3d6" />


## Features

- **Free-fly 3D camera** with mouse look, WASD movement, vertical flight, sprint and scroll zoom
- **Models loaded from files** (`.glb`) with Assimp: the cat, a baguette and a cheese slice
- **Textures**: six procedurally generated planet textures stored in one `GL_TEXTURE_2D_ARRAY`, plus a texture embedded in the baguette model
- **Everything driven by transformation matrices**: parent-child hierarchy for planets and moons, elliptical orbits for the asteroids, per-model normalization matrices
- **Multiple light sources**: a warm point light inside the cat, a dim blue directional fill light, and 12 glowing stars that each act as a point light
- **Cubemap skybox** with a generated blue-teal-purple nebula
- **Geometry shader** that expands every baguette (a single point) into a trail of fading bread crumbs
- **Efficient rendering**: instancing everywhere, so the whole frame costs 6 draw calls
- Thin, semi-transparent **gold orbit paths** for every planet, with a startup check that warns if orbits overlap
- Light-orange **cat tint done in the shader**, plus emissive glow and exponential fog for a dreamy look

## Controls

| Key | Action |
|---|---|
| Mouse | Look around |
| `W` `A` `S` `D` | Move |
| `E` / `Q` | Up / down |
| `Shift` | Sprint |
| Scroll wheel | Zoom |
| `Tab` | Release or recapture the mouse |
| `Esc` | Quit |

## Technical overview

| Topic | How it is done |
|---|---|
| Context | OpenGL 3.3 core, GLSL 330, 4x MSAA |
| Camera | Position + yaw/pitch, `lookAt` view matrix, perspective projection updated on resize, movement scaled by frame time |
| Models | Assimp with `PreTransformVertices`; all meshes of a model are merged into one mesh and the material color is stored per vertex, so the cat (17 original meshes) is a single draw call |
| Normalization | Each model is centered and scaled to a target size by one matrix at load time |
| Planet textures | Generated from 3D value noise, so they are seamless and have no pole pinching; selected per instance by a layer index in the texture array |
| Hierarchy | `orbit = parentOrbit * rotateX(tilt) * rotateY(angle) * translate(radius)`; scale is applied only to the final model matrix so moons are not shrunk by their planet |
| Asteroids | Slow elliptical Kepler-style orbits with the cat at a focus, random direction, tilt, spin and a gentle sinusoidal drift; fixed random seed |
| Instancing | Per-instance model matrix, tint, texture layer and emission (vertex attributes 4 to 9, divisor 1) |
| Lighting | Blinn-Phong with point, directional and star lights; distance attenuation; emissive term for the cat and stars |
| Orbit paths | One 256-vertex line loop drawn instanced, alpha blended, depth writes off |
| Skybox | `GL_TEXTURE_CUBE_MAP`, view matrix without translation, `gl_Position = pos.xyww`, `GL_LEQUAL` |
| Crumb trails | One `GL_POINTS` vertex per baguette (position + tail vector). The geometry shader emits camera-facing quads along the tail with hashed jitter, shrinking size and fading alpha; alpha blended, depth writes off |

Draw calls per frame: planets, moons and stars (1), cat (1), baguettes (1), cheese (1), orbit paths (1), skybox (1).

## Requirements

- Windows
- [MSYS2](https://www.msys2.org/) with the UCRT64 toolchain
- A GPU and driver with OpenGL 3.3 or newer

Install the dependencies from an **MSYS2 UCRT64** terminal:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc \
          mingw-w64-ucrt-x86_64-glfw \
          mingw-w64-ucrt-x86_64-glew \
          mingw-w64-ucrt-x86_64-glm \
          mingw-w64-ucrt-x86_64-assimp \
          mingw-w64-ucrt-x86_64-stb
```

## Build and run

From the project folder in the UCRT64 terminal:

```bash
g++ -std=c++17 main.cpp -o main.exe -lglfw3 -lglew32 -lassimp -lopengl32 -lgdi32
./main.exe
```

In VS Code, the same command works as a build task. Keep `main.cpp` as the active file and press `Ctrl+Shift+B`.

If Windows reports missing DLLs when you start the program outside the MSYS2 terminal, add `C:\msys64\ucrt64\bin` to your `PATH`.

Shaders, models and textures are located relative to the `.exe`, so the program can be started from any working directory as long as the `.exe` stays in the project root.

> The project is Windows-only as written: `paths.h` uses the Win32 call `GetModuleFileNameA` to find the executable folder.

## Project structure

```
.
├── main.cpp              Window, input, scene setup, update and render loop
├── shader.h              Shader loading, compiling, linking and uniform helpers
├── mesh.h                Vertex and instance buffers (VAO, VBO, EBO), instanced drawing
├── sphere.h              Generated UV sphere for planets, moons and stars
├── ring.h                Unit circle used for the orbit paths
├── model.h               Assimp model loader
├── texture.h             stb_image loading, 2D textures and texture arrays
├── skybox.h              Cubemap loading and cube mesh
├── crumbs.h              Point buffer for the crumb trails
├── camera.h              Free-fly camera
├── paths.h               Resolves asset paths relative to the executable
├── shaders/
│   ├── phong.vert / .frag    Main lighting shader (textures, tint, fog, all lights)
│   ├── orbit.vert / .frag    Orbit lines
│   ├── skybox.vert / .frag   Skybox
│   └── crumb.vert / .geom / .frag   Bread-crumb trails (geometry shader)
├── assets/
│   ├── models/           cat.glb, baguette.glb, cheese.glb
│   ├── textures/         Generated planet textures (6 PNG)
│   └── skybox/           Generated cubemap faces (6 PNG)
├── tools/
    ├── generate_textures.py   Regenerates the planet textures
    └── generate_skybox.py     Regenerates the skybox

```

## Tuning

Everything is controlled by constants at the top of `main.cpp`.

| To change | Constants |
|---|---|
| Cat size, glow and color | `CAT_SIZE`, `CAT_EMISSIVE_COLOR`, `CAT_TINT_COLOR`, `CAT_TINT_STRENGTH` |
| Planets and moons | the `BODIES` table (parent, radius, speed, tilt, size, texture layer), `BODY_SIZE_SCALE` |
| Orbit paths | `ORBIT_COLOR` (last value is the alpha), `DRAW_MOON_ORBITS`, `ORBIT_MIN_GAP` |
| Asteroids | `BAGUETTE_COUNT`, `CHEESE_COUNT`, `ASTEROID_*` (radius, ellipse ratio, speed, drift, spin) |
| Stars | `STAR_COUNT` (max 16), `STAR_LIGHT_INTENSITY`, `STAR_LINEAR`, `STAR_QUADRATIC`, `STAR_MIN/MAX_SIZE`, `STAR_SEED` |
| Cat's warm light | `LIGHT_COLOR`, `LIGHT_LINEAR`, `LIGHT_QUADRATIC` |
| Blue fill light | `FILL_LIGHT_COLOR`, `FILL_LIGHT_DIRECTION` |
| Mood | `CLEAR_COLOR`, `FOG_COLOR`, `FOG_DENSITY`, `SKY_BRIGHTNESS`, `AMBIENT_STRENGTH` |
| Camera | `CAMERA_POSITION`, `CAMERA_SPEED`, `FIELD_OF_VIEW` |
| Overall speed | `SIMULATION_SPEED` |

To regenerate the generated assets (needs Python 3 with `numpy` and `Pillow`):

```bash
python tools/generate_textures.py
python tools/generate_skybox.py
```

## Credits

3D models, used as downloaded:

- Tubbs the cat (https://poly.pizza/m/2iwlJG9K-ym) by Nikki Morin (https://poly.pizza/u/Nikki%20Morin) [CC-BY (https://creativecommons.org/licenses/by/3.0/)] via Poly Pizza
- Baguette Half (https://poly.pizza/m/b0XQXPD5yJ) by Isa Lousberg (https://poly.pizza/u/Isa%20Lousberg)
- Cheese Cut (https://poly.pizza/m/Z4BmZzAdcv) by Kenney (https://poly.pizza/u/Kenney)

Planet textures and the skybox are generated by the scripts in `tools/`.


Made as Lab 3 for a Computer Graphics course.

Cat Solar System

Features
Free-fly 3D camera with mouse look, WASD movement, vertical flight, sprint and scroll zoom
Models loaded from files (.glb) with Assimp: the cat, a baguette and a cheese slice
Textures: six procedurally generated planet textures stored in one GL_TEXTURE_2D_ARRAY, plus a texture embedded in the baguette model
Everything driven by transformation matrices: parent-child hierarchy for planets and moons, elliptical orbits for the asteroids, per-model normalization matrices
Multiple light sources: a warm point light inside the cat, a dim blue directional fill light, and 12 glowing stars that each act as a point light
Cubemap skybox with a generated blue-teal-purple nebula
Efficient rendering: instancing everywhere, so the whole frame costs 6 draw calls
Thin, semi-transparent gold orbit paths for every planet, with a startup check that warns if orbits overlap
Light-orange cat tint done in the shader, plus emissive glow and exponential fog for a dreamy look
