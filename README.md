# Solar Wake

[Play in your browser](https://solarwake-two.vercel.app) · [Boss tactics](FLIGHT_GUIDE.md#boss-arenas)

Solar Wake is a C++17 arcade flight game for Windows and the browser. Race across the ocean, break barriers, dodge turret fire and take on three guardians in free flight.

Start with Campaign 1 for a short course or select Boss Rush to jump into combat. Use A/D to steer, W/S for height, J for cannons, K for straight-flying missiles, Shift to roll and Space to boost.

- [Flight guide](FLIGHT_GUIDE.md) covers the courses, guardian attacks, unlocks and test commands.
- [Browser setup](web/README.md) covers WebAssembly, touch controls and hosting.

## Windows

Install Visual Studio 2022 with Desktop development with C++, CMake and Ninja. GLFW and GLAD are bundled. Use a graphics driver with OpenGL 3.3 support.

From the project folder in a VS 2022 x64 Developer Command Prompt, run

```bat
cmake --preset x64-Release
cmake --build --preset x64-Release --parallel 4
out\build\msvc-release\SolarWake.exe
```

The desktop game saves records, settings and pilot progress beside the executable. The browser version stores them locally per site and browser profile.
