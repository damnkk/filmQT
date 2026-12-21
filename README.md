# FilmQT

Qt 6 Widgets photo editor scaffold based on the [Spektrafilm](https://github.com/andreavolpato/spektrafilm) editor layout.

## Windows build

Use an x64 MSVC developer shell with Ninja and CMake 3.22 or newer. Point CMAKE_PREFIX_PATH at a shared Qt 6.5+ MSVC installation matching the build configuration. The vcpkg manifest supplies OpenImageIO.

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
| FilmEngine | Image storage, OIIO decode, parameter types, renderer contract and CPU preview | OpenImageIO |
| FilmEditor | Document state, request scheduling and result selection | FilmEngine |
| FilmUI | Qt widgets, form bindings, viewport manipulation and presentation | FilmEditor, Qt Widgets |
| FilmQT | Chooses the renderer and matching surface in [main.cpp](src/app/main.cpp) | FilmUI |

Run `ctest --test-dir build --output-on-failure` after building. Set `-DFILMQT_BUILD_UI=OFF` in a separate build directory for the Qt-free editor and tests.

## From a widget to the renderer

1. [Controls.cpp](src/ui/Controls.cpp) binds each control to a field of a local [Parameters](src/engine/Parameters.h) draft. For example, the middle input in halation strength writes `halation.halation_strength[1]`. Qt object names are for inspection and testing. The renderer receives typed values, including stable profile names without their display prefixes.
2. [MainWindow.cpp](src/ui/MainWindow.cpp) forwards the edited draft to [Editor](src/editor/Editor.cpp) on the GUI thread. File import decodes synchronously. Each successful open advances sourceId. Every submission advances revision and captures a by-value parameter snapshot and a shared immutable source. Both IDs are local to one editor session.
3. Implement [Renderer::submit](src/engine/Renderer.h) in a backend. Move the request into your queue if rendering asynchronously. Cache source uploads by sourceId within a session. Complete the newest request with a Frame or RenderError. Completion can run on any thread. The editor accepts only the latest submitted revision. A callback after editor destruction is ignored. MainWindow checks inline completion immediately and polls every 8 ms only while waiting.
4. Convert CPU fields to per-pass shader data in the backend. For example, copy the three strength values into float lanes and use an explicit integer for the active flag. Choose push constants or a per-frame UBO according to your pipeline layout. Parameters contains strings, doubles and bools and has no shader ABI. A request revision tracks application state and provides no GPU synchronization.

## From a renderer to the viewport

- A CPU Frame carries shared Gray8 or RGB8 storage with byte stride. [RasterSurface](src/ui/RasterSurface.cpp) borrows it for each paint. A GPU backend can derive its texture lease from GpuFrame and return a shared pointer in Frame::data. Frame dimensions describe the photo.
- Supply a matching [PhotoSurface](src/ui/PhotoSurface.h) factory alongside the renderer at startup. It can capture the same device context. The surface receives present(frame) on the GUI thread and setView(view) when the frame or view changes. The current raster surface accepts CPU frames only.
- [Canvas](src/ui/Canvas.cpp) owns the gray matte, white border, zoom and pan. Viewport values are physical pixels relative to the canvas. Use extent for surface size, destination for the textured quad and clip for the scissor. Zoom and pan call setView without scheduling film processing. A native opaque child also needs clipping or compositing to expose the surrounding Qt matte.
- The Vulkan backend owns image layout transitions, cross-queue synchronization and retirement. Keep the texture alive until the last GPU consumer finishes. A shared pointer only covers CPU ownership. Dropped results may release their last reference on a worker, so route GPU destruction to the backend. Ensure the device outlives both surface and renderer.
