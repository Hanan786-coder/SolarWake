# CG Lab starter (Windows 10/11, 64-bit)

Everything you need to write and run OpenGL programs in Visual Studio Code. GLFW and GLAD are
already inside this folder, so there is nothing to download besides the tools in section 1.

## 1. Install the tools (once)

Easiest: right-click `setup-windows.bat` → **Run as administrator**. It uses `winget` to install
CMake and the Visual Studio 2022 Build Tools (C++ compiler). Allow about 10 minutes and 7 GB.

Or do it by hand:

1. **Visual Studio 2022 Build Tools** (or the full Visual Studio Community, as in the lab manual):
   https://visualstudio.microsoft.com/visual-cpp-build-tools/
   In the installer tick the workload **Desktop development with C++**. Keep the defaults.
2. **CMake**: https://cmake.org/download/ (Windows x64 Installer). During installation choose
   **Add CMake to the system PATH for all users**.
3. **Visual Studio Code**: https://code.visualstudio.com

Restart VS Code after installing so it sees the new PATH.

Kit to select in VS Code: **Visual Studio Build Tools 2022 Release - amd64**
(or "Visual Studio Community 2022 Release - amd64" if you installed the full Visual Studio).

Tip: extract this zip somewhere short without spaces, for example `C:\dev\cglab`.

## 2. Open the project in VS Code

1. **File → Open Folder…** and pick this `cglab` folder (the one with `CMakeLists.txt`).
2. VS Code offers to install the recommended extensions (**CMake Tools** and **C/C++**). Accept.
3. CMake Tools asks you to **select a kit** (the compiler). Pick the one named in section 1 above.
   If it does not ask, click the kit name in the blue status bar at the bottom, or run
   **CMake: Select a Kit** from the Command Palette (Ctrl/Cmd+Shift+P).
4. Click **Build** in the status bar (or press F7). The first build compiles GLFW too, so it takes a minute.
5. Click the **▶ Launch** button in the status bar (or Shift+F5). A window titled "CG Lab" opens.

Keys in the window: `1` line, `2` outline star, `3` filled star, `Esc` quit.

## 3. Build from a terminal instead (optional)

```
cmake -S . -B build
cmake --build build
```

The combined program is `build/bin/cglab` (on Windows `build\bin\cglab.exe`).
The individual programs are `build/debug/line.exe` and `build/debug/star.exe`
when using the Debug configuration on Windows.

## 4. Where to write your code

- Edit `src/main.cpp`. The render loop is in `main()`; the drawing functions are above it.
- `src/line.cpp` and `src/star.cpp` build as the separate `line` and `star`
  executables. For a new lab, add another `add_executable` target in `CMakeLists.txt`.
- `glad/` and `glfw/` are libraries. You never need to edit them.

## 5. What is inside

| Folder / file     | Purpose                                                        |
|-------------------|----------------------------------------------------------------|
| `src/main.cpp`    | Your program: window, render loop, line and star               |
| `CMakeLists.txt`  | Build description used by VS Code on every platform            |
| `glfw/`           | GLFW 3.4 source (window and input library), built automatically|
| `glad/`           | GLAD OpenGL 3.3 **compatibility** loader (glBegin/glEnd work)  |
| `.vscode/`        | VS Code settings, recommended extensions, debug launch configs |
| `build/`          | Created by CMake. Safe to delete; it is regenerated            |

## 6. Troubleshooting

- **"No kits found"**: the compiler is not installed or VS Code was opened before installing it.
  Finish section 1, then run **CMake: Scan for Kits** and select the kit again.
- **Black window, nothing drawn**: press `1`, `2` or `3` in `cglab`, or use
  the controls documented in the individual program source files.
- **Build errors after editing**: read the first error in the Problems panel; later ones usually follow from it.
- **Start over**: delete the `build` folder and run **CMake: Delete Cache and Reconfigure**.

## Licences

GLFW is zlib/libpng licensed (see `glfw/LICENSE.md`). The GLAD loader is generated code (public domain / MIT).
