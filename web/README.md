# Solar Wake in a browser

This target compiles the desktop C++ game to WebAssembly. It uses WebGL 2 with
`EXT_color_buffer_float` for HDR. Enable hardware acceleration in your browser.
The desktop build still uses the bundled GLFW and GLAD.

## Build and play

Use CMake, Ninja and an activated [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)
(7.0.5). On Windows open a VS 2022 x64 Developer Command Prompt, run
`call path\to\emsdk\emsdk_env.bat`, then run these commands from the project root.

```bat
emcmake cmake -S . -B out/build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/web
py -3 -m http.server 8765 --bind 127.0.0.1 --directory out/build/web/site
```

Open [Solar Wake](http://127.0.0.1:8765/) and press Enter. See the
[flight guide](../FLIGHT_GUIDE.md) for controls. Use P to pause, since
Escape can also exit browser fullscreen. The browser keeps scores, settings
and pilot progress in local storage for each site and browser profile.
Return to the main menu from pause, or close the tab to quit.

On a touchscreen, tap Start Flight. Landscape gives the widest view.
Open Settings from the title or pause menu. Choose Joystick or Buttons under
Steering. Sensitivity adjusts the joystick from 0% (gentlest) to 100% (quickest)
in 10% steps. The default is 50%. Both preferences survive a reload.

Drag the left stick sideways to steer, up to jump and down to dive. Small
drags make gentle turns. Drag to the edge for full steering at any setting.
With Buttons, hold the left or right arrow to steer and use up or down for height.
In boss arenas, drag sideways to turn and vertically to change altitude.
Hold Fire or Boost while steering. Tap Roll to dodge, Missile to launch
and the pause icon to open the menu. Portrait also has navigation buttons
below the game. Touch support requires WebGL 2 and the same HDR extension.

The game keeps the 120 Hz simulation, reflections, bloom and other shader
effects. During flight it lowers internal scene resolution when frames
repeatedly take too long, down to a height limit of 270 pixels on touch devices or 480 on desktop. It tries a
higher resolution after sustained smooth play. The HUD stays at canvas
resolution. A smaller browser window can help on slower GPUs.

## Hosting

[Play Solar Wake](https://solarwake-two.vercel.app) on Vercel. The SolarWake
GitHub repository is connected to the solarwake project. Pushes to main
build production automatically. Other branches get preview deployments.

Vercel runs `bash web/build.sh` from the repository root. The script installs
Emscripten 7.0.5 and builds the same Release target as above. Only
`out/build/web/site` is published. Keep generated files out of Git.
