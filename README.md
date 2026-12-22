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

The preview reads the first RGB channels or grayscale as 8-bit data. There is no color management, RAW development, film simulation or export yet. The five tabs follow the Spektrafilm 3bb2c2d factory settings. The 120 parameter rows and three footer flags update typed state. Auto preview submits changes immediately. With it off, PREVIEW submits the current state. The three passes currently forward the original image. Rotation, configuration actions, scan, export and the layer model remain unimplemented.

## Preview flow

[MainWindow](src/ui/MainWindow.cpp) passes the controls directly to [Engine::dispatchCompute](src/engine/Engine.cpp). An open decodes and uploads one image. Manual preview always runs with the current input. An edit runs only when Auto Preview is enabled. With no input, edits and manual preview do nothing.

When dispatch returns true, the window gives `engine.getResultImage()` to [Canvas](src/ui/Canvas.cpp). Canvas positions the Vulkan widget and keeps the current zoom until a new file opens.

Run `ctest --test-dir build --output-on-failure` after building. Set `-DFILMQT_BUILD_UI=OFF` in a separate build directory for the Qt-free engine and tests.

## Vulkan preview

[Engine](src/engine/Engine.h) borrows the Qt device and graphics queue through [VulkanContext](src/ui/VulkanContext.cpp). Compute and transfer use the same queue on the GUI thread. The engine owns a command pool, a command buffer, a fence and its images. Dispatch records the upload only for a new source, records the passes, submits once and waits for the fence. Long passes can block the UI.

Write film logic in [pass1, pass2 and pass3](src/engine/Engine.cpp). Each receives the previous image and the current parameters, records into `m_commandBuffer` and returns its output. The three initial implementations forward the input unchanged. A compute pass writing a new image can start with

```cpp
auto output = createImage(input->m_extent);
input->transition(m_commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
output->transition(m_commandBuffer, VK_IMAGE_LAYOUT_GENERAL,
                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT);
// Bind pipeline and descriptors using input->m_view and output->m_view, then dispatch.
return output;
```

Pack the relevant Parameters fields for each shader. The final output must be single-level RGBA8 UNORM with TRANSFER_SRC usage. The default createImage settings include sampled, storage and both transfer usages. Image::transition tracks layout, stage and access. destroyImage drops a shared reference. Images created during recording stay alive through the fence. The engine releases remaining allocations before Qt tears down the device.

[VulkanSurface](src/ui/VulkanSurface.cpp) calls copyPreview only for a new result or a recreated Qt texture. The copy transitions the result to TRANSFER_SRC_OPTIMAL, the widget image to TRANSFER_DST_OPTIMAL and then the widget image to SHADER_READ_ONLY_OPTIMAL. Qt samples the texture directly. Pan and zoom change widget geometry without dispatching passes. QRhi uses private headers, so rebuild with the matching Qt version.

Run `build/Debug/UiTests.exe --vulkan` with an unobstructed desktop to check the composited pixels. Only tests read back pixels. Run `build/Debug/UiTests.exe --window-preview` to verify import, manual preview, texture pixels, upload reuse and device cleanup.

## Profile JSON

`film::loadJson` in [Json.h](src/engine/Json.h) takes a filesystem path and returns a nlohmann JSON document. Use `profile.at("data").at("log_sensitivity")` for the sensitivity rows. Check `is_null()` before converting missing samples. File and parse errors throw std::runtime_error with the path. No profile is loaded automatically. Run `build/EngineTests.exe ../spektrafilm/src/spektrafilm/data/profiles` to parse a local profile directory.
