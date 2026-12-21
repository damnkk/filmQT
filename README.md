# FilmQT

Qt 6 Widgets photo editor scaffold based on the [Spektrafilm](https://github.com/andreavolpato/spektrafilm) editor layout.

## Windows build

Use an x64 MSVC developer shell with Ninja and CMake 3.22 or newer. Point CMAKE_PREFIX_PATH at a shared Qt 6.5+ MSVC installation matching the build configuration. The vcpkg manifest supplies OpenImageIO.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=D:/repo/VulkanPlayGround/External/QT6/release -DCMAKE_TOOLCHAIN_FILE=D:/repo/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
.\build\FilmQT.exe
```

The paths above are local examples. No Spektrafilm checkout is needed at runtime.

## Preview

Open a file with Ctrl+O, drag and drop, click the empty canvas or pass a path on the command line. Drag to pan and scroll to zoom around the pointer. Double-click or press Ctrl+0 to fit. Zoom presets use physical screen pixels per image pixel.

The preview reads the first RGB channels or grayscale as 8-bit data. There is no color management, RAW development, film simulation or export yet. Parameter controls contain illustrative values and have no processing connections.

## Vulkan integration

Canvas owns the matte, paper border and interaction. PhotoSurface currently paints a QImage. Its widget geometry follows the canvas only on resize. Canvas::refresh computes the destination in logical coordinates and masks the visible photo region.

For a native Vulkan child window, keep the swapchain extent in viewport physical pixels. Convert the destination to physical pixels for the textured quad, intersect it with the viewport for the scissor, and update the native window clip or use alpha composition to reveal the Qt matte. Scissoring alone does not make an opaque surface transparent. Pan and zoom only change the quad and clip. Recheck the surface extent on actual viewport or DPI changes.
