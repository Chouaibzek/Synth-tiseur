cmake_minimum_required(VERSION 3.30)
project(60992)
set(CMAKE_CXX_STANDARD 23)
# define the location of the header files
include_directories(
        ${CMAKE_SOURCE_DIR}/header
        "librairies/imgui/backends"
        "librairies/imgui"
        "librairies/sdl/include"
        "librairies/portaudio/include"

)
add_executable(60992
        Main.cpp
        source/AudioGenerator.cpp
        source/MainWindow.cpp
        source/Oscillator.cpp
        source/Envelope.cpp
        source/Filter.cpp
        source/Delay.cpp
        librairies/imgui/imgui.cpp
        librairies/imgui/imgui_demo.cpp
        librairies/imgui/imgui_draw.cpp
        librairies/imgui/imgui_widgets.cpp
        librairies/imgui/imgui_tables.cpp
        librairies/imgui/backends/imgui_impl_sdl3.cpp
        librairies/imgui/backends/imgui_impl_sdlrenderer3.cpp
)
if (APPLE)
    set(CMAKE_INSTALL_RPATH
            "${CMAKE_SOURCE_DIR}/../librairies/sdl/lib/macos/SDL3.framework")
    target_link_libraries(60992 PRIVATE
            "-framework CoreFoundation"
            "-framework AudioToolbox"
            "-framework CoreAudio"
            "-framework Carbon"
            "${CMAKE_SOURCE_DIR}/librairies/sdl/lib/macos/SDL3.framework"
            "${CMAKE_SOURCE_DIR}/librairies/portaudio/lib/macos/libportaudio.a")
elseif (WIN32)
    target_link_libraries(60992 PRIVATE
            "${CMAKE_SOURCE_DIR}/librairies/sdl/lib/win32/sdl3.dll"
            "${CMAKE_SOURCE_DIR}/librairies/portaudio/lib/win32/portaudio_x64.dll")
    # post-build command to copy the DLLs
    add_custom_command(TARGET 60992 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/librairies/sdl/lib/win32/sdl3.dll"
            "${CMAKE_CURRENT_SOURCE_DIR}/librairies/portaudio/lib/win32/portaudio_x64.dll"
            "$<TARGET_FILE_DIR:60992>"
    )
elseif (UNIX)
    target_link_libraries(60992 PRIVATE
            "-ldl"
            "-ljack"
            "${CMAKE_SOURCE_DIR}/librairies/portaudio/lib/linux-x86_64/libportaudio.a"
            "${CMAKE_SOURCE_DIR}/librairies/sdl/lib/linux-x86_64/libSDL3.a"
    )
endif()