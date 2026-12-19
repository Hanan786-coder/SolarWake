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

The game keeps the 120 Hz simulation, reflections, bloom and other shader
effects. During flight it lowers internal scene resolution when frames
repeatedly take too long, down to a 480-pixel height limit. It tries a
higher resolution after sustained smooth play. The HUD stays at canvas
resolution. A smaller browser window can help on slower GPUs.

## Hosting

Only the contents of `out/build/web/site` are needed. Serve the files over
HTTP or HTTPS together, with `.wasm` served as `application/wasm`. No backend
or database is required. For Vercel, use the built site folder as a static
project with the Other preset and no build command. This folder is ignored
by Git, so rebuild it locally after changes before publishing a new version.
