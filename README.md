# ig_assign3

CS6533 — rolling sphere assignment (shadows / lighting / shaders).

Mac / Linux:

```bash
mkdir -p build && cd build
cmake ..
cmake --build .
```

CMake copies the shaders and sphere data into `build/` once.

Run (exe name matches the folder):

```bash
./CS6533_dn2286_hw2 sphere.256
```

Or run with no args and type the filename when prompted. Files need to live next to the exe or use a path.

Controls: **`b`** start rolling · **`x/X` `y/Y` `z/Z`** move eye · **left-click** menu · **right-click** pause/resume (after **`b`**) · **`q`** quit.

Main code is `roll-sphere.cpp`; `vec.h` / `mat-yjc-new.h` / `Angel-yjc.h` / `InitShader.cpp` come from the class handouts.
