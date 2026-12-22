cmake_minimum_required(VERSION 3.22)
project(FilmQT VERSION 0.1.0 LANGUAGES CXX)

option(FILMQT_BUILD_UI "Build the Qt editor" ON)
include(CTest)
find_package(OpenImageIO CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(FilmEngine STATIC
    src/engine/Json.cpp src/engine/Json.h
    src/engine/Image.h src/engine/Image.cpp
    src/engine/Parameters.h src/engine/Renderer.h src/engine/PreviewRenderer.cpp
)
target_compile_features(FilmEngine PUBLIC cxx_std_17)
target_include_directories(FilmEngine PUBLIC src)
target_link_libraries(FilmEngine PUBLIC nlohmann_json::nlohmann_json PRIVATE OpenImageIO::OpenImageIO)

add_library(FilmEditor STATIC src/editor/Editor.h src/editor/Editor.cpp)
target_link_libraries(FilmEditor PUBLIC FilmEngine)

if(BUILD_TESTING)
    add_executable(EditorTests tests/EditorTests.cpp)
    target_link_libraries(EditorTests PRIVATE FilmEditor)
    add_test(NAME editor COMMAND EditorTests)
endif()

if(NOT FILMQT_BUILD_UI)
    return()
endif()

# A split MSVC Qt installation has separate debug/ and release/ prefixes.
# Select the matching prefix before Qt resolves its cached component packages.
set(FILMQT_QT_ROOT "" CACHE PATH "Parent of separate Qt debug and release installations")
if(MSVC AND NOT CMAKE_CONFIGURATION_TYPES)
    set(_qt_root "${FILMQT_QT_ROOT}")
    if(NOT _qt_root)
        foreach(_prefix IN LISTS CMAKE_PREFIX_PATH)
            get_filename_component(_parent "${_prefix}" DIRECTORY)
            if(_prefix MATCHES "/(release|debug)/?$" AND
               EXISTS "${_parent}/debug/lib/cmake/Qt6/Qt6Config.cmake" AND
               EXISTS "${_parent}/release/lib/cmake/Qt6/Qt6Config.cmake")
                set(_qt_root "${_parent}")
                break()
            endif()
        endforeach()
    endif()
    if(_qt_root)
        set(_qt_prefix "${_qt_root}/release")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(_qt_prefix "${_qt_root}/debug")
        endif()
        if(NOT Qt6_DIR STREQUAL "${_qt_prefix}/lib/cmake/Qt6")
            get_cmake_property(_cache_vars CACHE_VARIABLES)
            foreach(_key IN LISTS _cache_vars)
                if(_key MATCHES "^Qt6.*_DIR$")
                    unset(${_key} CACHE)
                endif()
            endforeach()
        endif()
        list(PREPEND CMAKE_PREFIX_PATH "${_qt_prefix}")
        set(Qt6_DIR "${_qt_prefix}/lib/cmake/Qt6" CACHE PATH "Qt package for this build type" FORCE)
    endif()
endif()

find_package(Vulkan REQUIRED)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets GuiPrivate)
if(MSVC AND NOT CMAKE_CONFIGURATION_TYPES)
    foreach(_module Core Gui Widgets QWindowsIntegrationPlugin)
        get_target_property(_configs Qt6::${_module} IMPORTED_CONFIGURATIONS)
        if((CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT "DEBUG" IN_LIST _configs) OR
           (NOT CMAKE_BUILD_TYPE STREQUAL "Debug" AND _configs STREQUAL "DEBUG"))
            message(FATAL_ERROR "Qt6::${_module} (${_configs}) does not match ${CMAKE_BUILD_TYPE}. Check FILMQT_QT_ROOT.")
        endif()
    endforeach()
endif()
add_library(FilmUI STATIC
    src/ui/Canvas.cpp src/ui/Canvas.h
    src/ui/Controls.cpp src/ui/Controls.h
    src/ui/MainWindow.cpp src/ui/MainWindow.h
    src/ui/PhotoSurface.h src/ui/RasterSurface.cpp src/ui/VulkanSurface.cpp
    src/engine/VulkanPreview.h src/engine/VulkanPreview.cpp
)
set_target_properties(FilmUI PROPERTIES AUTOMOC ON)
target_link_libraries(FilmUI PUBLIC FilmEditor Qt6::Widgets PRIVATE Qt6::GuiPrivate Vulkan::Vulkan)

# Keep the deployed Qt DLLs and platform plugins separate across configurations.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
qt_add_executable(FilmQT WIN32 src/app/main.cpp)
target_link_libraries(FilmQT PRIVATE FilmUI)

if(BUILD_TESTING)
    add_executable(UiTests tests/UiTests.cpp)
    target_link_libraries(UiTests PRIVATE FilmUI)
    add_test(NAME ui COMMAND UiTests)
    if(WIN32)
        # Both executables share the deployed Qt DLLs and platform plugin.
        add_dependencies(UiTests FilmQT)
    endif()
endif()

if(WIN32)
    add_custom_command(TARGET FilmQT POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::Core> $<TARGET_FILE:Qt6::Gui> $<TARGET_FILE:Qt6::Widgets>
            $<TARGET_FILE_DIR:FilmQT>
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:FilmQT>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin> "$<TARGET_FILE_DIR:FilmQT>/platforms"
        VERBATIM)
endif()
