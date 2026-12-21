cmake_minimum_required(VERSION 3.22)
project(FilmQT VERSION 0.1.0 LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
find_package(OpenImageIO CONFIG REQUIRED)

set(CMAKE_AUTOMOC ON)
qt_add_executable(FilmQT WIN32
    src/main.cpp
    src/Canvas.cpp src/Canvas.h
    src/Controls.cpp src/Controls.h
)
target_compile_features(FilmQT PRIVATE cxx_std_17)
target_link_libraries(FilmQT PRIVATE Qt6::Widgets OpenImageIO::OpenImageIO)
if(MSVC)
    target_compile_options(FilmQT PRIVATE /utf-8)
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
