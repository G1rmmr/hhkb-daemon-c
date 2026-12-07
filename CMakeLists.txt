cmake_minimum_required(VERSION 3.20)
project(hhkb-daemon-c VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
else()
    add_compile_options(-Wall -Wextra)
endif()

add_library(hhkbd_core STATIC
    src/core/Config.c
    src/core/Ini.c
    src/core/KeyName.c
    src/core/Remap.c
    src/core/Rule.c)
target_include_directories(hhkbd_core PUBLIC include)

if(WIN32)
    set(HHKBD_PLATFORM_SOURCES
        src/win32/EntryWin32.c
        src/win32/HookWin32.c
        src/win32/InstanceWin32.c
        src/win32/KeyWin32.c
        src/win32/PathsWin32.c
        src/win32/RunLoopWin32.c
        src/win32/TrayWin32.c)
elseif(APPLE)
    enable_language(OBJC)
    set(HHKBD_PLATFORM_SOURCES
        src/macos/EntryMacOS.m
        src/macos/HookMacOS.m
        src/macos/InstanceMacOS.c
        src/macos/KeyMacOS.m
        src/macos/PathsMacOS.c
        src/macos/RunLoopMacOS.m
        src/macos/TrayMacOS.m)
else()
    message(FATAL_ERROR "hhkb-daemon has no backend for this platform yet")
endif()

add_executable(hhkb-daemon src/Main.c ${HHKBD_PLATFORM_SOURCES})
target_link_libraries(hhkb-daemon PRIVATE hhkbd_core)

if(WIN32)
    set_target_properties(hhkb-daemon PROPERTIES WIN32_EXECUTABLE ON)
    target_link_libraries(hhkb-daemon PRIVATE user32 shell32)
elseif(APPLE)
    set_target_properties(hhkb-daemon PROPERTIES MACOSX_BUNDLE ON)
    target_link_libraries(hhkb-daemon PRIVATE
        "-framework Cocoa"
        "-framework Carbon"
        "-framework CoreFoundation"
        "-framework CoreGraphics"
        "-framework ApplicationServices")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(TestRemap tests/TestRemap.c tests/PlatformStub.c)
    target_link_libraries(TestRemap PRIVATE hhkbd_core)
    target_compile_definitions(TestRemap PRIVATE
        EXAMPLE_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config.example.ini")
    add_test(NAME remap COMMAND TestRemap)
endif()
