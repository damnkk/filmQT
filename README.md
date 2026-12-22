# FilmQT

Qt 6 Widgets photo editor scaffold based on the [Spektrafilm](https://github.com/andreavolpato/spektrafilm) editor layout.

## Windows build

Use an x64 MSVC developer shell with Ninja and CMake 3.22 or newer. Point CMAKE_PREFIX_PATH at a shared Vulkan-enabled Qt 6.8+ MSVC installation matching the build configuration, including GuiPrivate. Install the Vulkan SDK. The vcpkg manifest supplies OpenImageIO and nlohmann-json.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DFILMQT_QT_ROOT=D:/repo/VulkanPlayGround/External/QT6 -DCMAKE_TOOLCHAIN_FILE=D:/repo/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
.\build\Debug\FilmQT.exe
```

For separate MSVC Qt builds, FILMQT_QT_ROOT points to the parent of the debug and release prefixes. For a combined Qt installation use CMAKE_PREFIX_PATH instead. Release binaries go into build/Release. No Spektrafilm checkout is needed at runtime.

## Preview

Open a file with Ctrl+O, drag and drop, click the empty canvas or pass a path on the command line. Drag to pan and scroll to zoom around the pointer. Double-click or press Ctrl+0 to fit. Zoom presets use physical screen pixels per image pixel.

The preview reads the first RGB channels or grayscale as 8-bit data. There is no color management, RAW development, film simulation or export yet. The five tabs follow the Spektrafilm 3bb2c2d factory settings. The 120 parameter rows and three footer flags update typed state. Auto preview submits changes immediately. With it off, PREVIEW submits the current state. The built-in renderer passes the original pixels through unchanged. Rotation, configuration actions, scan, export and the layer model remain unimplemented.

## Targets and ownership

| Target | Responsibility | Dependencies |
| --- | --- | --- |
| FilmEngine | Image storage, OIIO decode, parameter types, JSON loading and request scheduling interface | OpenImageIO, nlohmann-json |
| FilmEditor | Document state, request scheduling and result selection | FilmEngine |
| FilmUI | Qt widgets, form bindings, viewport manipulation and presentation | FilmEditor, Qt Widgets, GuiPrivate, Vulkan |
| FilmQT | Chooses the renderer and matching surface in [main.cpp](src/app/main.cpp) | FilmUI |

Run `ctest --test-dir build --output-on-failure` after building. Set `-DFILMQT_BUILD_UI=OFF` in a separate build directory for the Qt-free editor and tests.

## From a widget to the renderer

1. [Controls.cpp](src/ui/Controls.cpp) binds each control to a field of a local [Parameters](src/engine/Parameters.h) draft. For example, the middle input in halation strength writes `halation.halation_strength[1]`. Qt object names are for inspection and testing. The renderer receives typed values, including stable profile names without their display prefixes.
2. [MainWindow.cpp](src/ui/MainWindow.cpp) forwards the edited draft to [Editor](src/editor/Editor.cpp) on the GUI thread. File import decodes synchronously. Each successful open advances sourceId. Every submission advances revision and captures a by-value parameter snapshot and a shared immutable source. Both IDs are local to one editor session.
3. Implement [Renderer::submit](src/engine/Renderer.h) in a backend. Move the request into your queue if rendering asynchronously. Cache source uploads by sourceId within a session. Complete the newest request with the prepared RenderRequest or RenderError. This acknowledges CPU preparation only. Completion can run on any thread. The editor accepts only the latest submitted revision. A callback after editor destruction is ignored. MainWindow checks inline completion immediately and polls every 8 ms only while waiting.
4. Convert CPU fields to per-pass shader data in the backend. For example, copy the three strength values into float lanes and use an explicit integer for the active flag. Choose push constants or a per-frame UBO according to your pipeline layout. Parameters contains strings, doubles and bools and has no shader ABI. A request revision tracks application state and provides no GPU synchronization.

## Vulkan preview

[Canvas](src/ui/Canvas.cpp) positions the photo over the matte. [VulkanSurface](src/ui/VulkanSurface.cpp) uses a QRhiWidget with a fixed photo-sized RGBA8 color texture. Qt owns the device, command buffer, preview image and submission. On import the widget expands RGB8 or Gray8 to RGBA8 and uploads it once. Panning and zooming change the composition geometry. Preview requests can coalesce before the next paint.

Record film passes in [recordPreview](src/engine/VulkanPreview.cpp) on the borrowed command buffer. The current pass-through calls `target.copyFrom(target.source)`. Substitute the final VkImage once it is ready for transfer reads in TRANSFER_SRC_OPTIMAL. It must be on the same device, accessible to the graphics queue, single-sampled RGBA8 UNORM, the same size as the preview, with TRANSFER_SRC usage. Restore the cached input to TRANSFER_SRC_OPTIMAL. Keep any temporary resources alive through execution.

`copyFrom` transitions the widget texture from its tracked layout to TRANSFER_DST_OPTIMAL, copies the result, then transitions to SHADER_READ_ONLY_OPTIMAL. The widget reports the layouts back to QRhi. Qt samples the preview directly. There is no application readback. Qt 6.9 uses a synchronous offscreen submission for QRhiWidget, so long GPU passes may still stall the UI. QRhi uses private headers. Rebuild and test with the matching Qt version.

Run `build/Debug/UiTests.exe --vulkan` with an unobstructed desktop to check the composited pixels. The test alone captures the screen region. The raster surface remains a test reference.

## Profile JSON

`film::loadJson` in [Json.h](src/engine/Json.h) takes a filesystem path and returns a nlohmann JSON document. Use `profile.at("data").at("log_sensitivity")` for the sensitivity rows. Check `is_null()` before converting missing samples. File and parse errors throw std::runtime_error with the path. No profile is loaded automatically. Run `build/EditorTests.exe ../spektrafilm/src/spektrafilm/data/profiles` to parse a local profile directory.
