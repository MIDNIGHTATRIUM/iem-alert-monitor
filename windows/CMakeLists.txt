cmake_minimum_required(VERSION 3.16)
project(IEMAlertMonitor VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Portable core unit tests (works on Linux, macOS, and Windows)
add_executable(test_core
    src/json_mini.c
    src/core.c
    src/wav_gen.c
    tests/test_core.c
)
if(NOT WIN32)
    target_link_libraries(test_core m)
endif()
if(MSVC)
    target_compile_definitions(test_core PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(test_core PRIVATE /W3)
else()
    target_compile_options(test_core PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME core_tests COMMAND test_core)

# Native Win32 GUI Application targeting Windows 7 SP1 (0x0601) and above
if(WIN32)
    # Static CRT (/MT) so standalone .exe runs on clean Windows 7 SP1 - Windows 11 with zero redistributables!
    if(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()

    add_executable(IEMAlertMonitor WIN32
        src/json_mini.c
        src/core.c
        src/wav_gen.c
        src/win_http.c
        src/win_audio.c
        src/win_app.c
        res/app.rc
    )
    target_compile_definitions(IEMAlertMonitor PRIVATE
        _WIN32_WINNT=0x0601
        WINVER=0x0601
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
    )
    target_link_libraries(IEMAlertMonitor PRIVATE
        comctl32
        comdlg32
        shell32
        advapi32
        winhttp
        winmm
        user32
        gdi32
        ole32
    )
    if(MSVC)
        target_compile_options(IEMAlertMonitor PRIVATE /W3 /utf-8)
        target_link_options(IEMAlertMonitor PRIVATE /SUBSYSTEM:WINDOWS,6.01 /MANIFEST:NO)
    elseif(MINGW)
        target_compile_options(IEMAlertMonitor PRIVATE -Wall -Wextra)
        target_link_options(IEMAlertMonitor PRIVATE -municode -mwindows -static -static-libgcc)
        target_link_libraries(IEMAlertMonitor PRIVATE m)
    endif()
endif()
