cmake_minimum_required(VERSION 3.16)
project(ETS2_DualSense_Extender VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MINGW)
    add_compile_options(
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Release>:-ffunction-sections>
        $<$<CONFIG:Release>:-fdata-sections>
        $<$<CONFIG:MinSizeRel>:-Os>
        $<$<CONFIG:MinSizeRel>:-ffunction-sections>
        $<$<CONFIG:MinSizeRel>:-fdata-sections>
    )
elseif(MSVC)
    add_compile_options(/utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

#------------------------------------------------------------------------------
# 1. DualSenseWindows Shared Library (ds5w_x64.dll)
#------------------------------------------------------------------------------
set(DS5W_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/DualSense-Windows/VS19_Solution/DualSenseWindows")

add_library(DualSenseWindows SHARED
    "${DS5W_DIR}/src/DualSenseWindows/IO.cpp"
    "${DS5W_DIR}/src/DualSenseWindows/DS5_Input.cpp"
    "${DS5W_DIR}/src/DualSenseWindows/DS5_Output.cpp"
    "${DS5W_DIR}/src/DualSenseWindows/DS_CRC32.cpp"
    "${DS5W_DIR}/src/DualSenseWindows/Helpers.cpp"
)

target_compile_definitions(DualSenseWindows PRIVATE DS5W_BUILD_DLL UNICODE _UNICODE)
target_include_directories(DualSenseWindows PUBLIC
    "${DS5W_DIR}/include"
    "${DS5W_DIR}/src"
)
target_link_libraries(DualSenseWindows PRIVATE hid setupapi)

set_target_properties(DualSenseWindows PROPERTIES
    PREFIX ""
    OUTPUT_NAME "ds5w_x64"
    IMPORT_PREFIX ""
    IMPORT_SUFFIX ".lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

if(MINGW)
    target_link_options(DualSenseWindows PRIVATE
        -static-libgcc -static-libstdc++ -static
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,--gc-sections>
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-s>
    )
endif()

#------------------------------------------------------------------------------
# 2. Dear ImGui Static Library (Core + Win32 + DirectX 11 Backends)
#------------------------------------------------------------------------------
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui")

add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp"
)

target_include_directories(imgui PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)
target_compile_definitions(imgui
    PUBLIC UNICODE _UNICODE
    PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS IMGUI_IMPL_WIN32_DISABLE_GAMEPAD
)

#------------------------------------------------------------------------------
# 3. Core Modular Engine Library (Shared by GUI App and Automated Tests)
#------------------------------------------------------------------------------
set(SCS_TELEMETRY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/scs-sdk-plugin")

add_library(ets2_ds_core STATIC
    "src/core/AppLogger.cpp"
    "src/core/Settings.cpp"
    "src/i18n/I18n.cpp"
    "src/i18n/I18nDe.cpp"
    "src/i18n/I18nFr.cpp"
    "src/i18n/I18nEs.cpp"
    "src/i18n/I18nRu.cpp"
    "src/i18n/I18nZh.cpp"
    "src/telemetry/ScsTelemetryReader.cpp"
    "src/audio/AudioSyncEngine.cpp"
    "src/hal/DualSenseDevice.cpp"
    "src/hal/UsbAudioHaptics.cpp"
    "src/input/KeyInjector.cpp"
    "src/input/ControllerMacroProcessor.cpp"
    "src/haptics/effects/TrailerEffect.cpp"
    "src/haptics/effects/SurfaceEffect.cpp"
    "src/haptics/effects/ShiftEffect.cpp"
    "src/haptics/effects/StarterEngineEffect.cpp"
    "src/haptics/effects/ChassisDriveEffect.cpp"
    "src/haptics/effects/CrashEffect.cpp"
    "src/haptics/effects/LedEffect.cpp"
    "src/haptics/effects/CabinAuxEffect.cpp"
    "src/haptics/HapticCoordinator.cpp"
    "src/engine/HapticEngine.cpp"
    "src/installer/installer.cpp"
)

target_include_directories(ets2_ds_core PUBLIC
    "src"
    "external"
    "${DS5W_DIR}/include"
    "${SCS_TELEMETRY_DIR}/scs-telemetry/inc"
    "${SCS_TELEMETRY_DIR}/scs_sdk/include"
)

target_compile_definitions(ets2_ds_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)

target_link_libraries(ets2_ds_core PUBLIC
    DualSenseWindows
    ole32
    uuid
    shlwapi
)

#------------------------------------------------------------------------------
# 4. Main GUI Application: ETS2_DualSense_Extender
#------------------------------------------------------------------------------
add_executable(ETS2_DualSense_Extender WIN32
    "src/app/main.cpp"
    "src/ui/HubUi.cpp"
    "src/app/app.rc"
)

target_link_libraries(ETS2_DualSense_Extender PRIVATE
    ets2_ds_core
    imgui
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    shell32
    windowscodecs
)

set_target_properties(ETS2_DualSense_Extender PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MINGW)
    target_link_options(ETS2_DualSense_Extender PRIVATE
        -static -static-libgcc -static-libstdc++
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,--gc-sections>
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-s>
    )
elseif(MSVC)
    target_link_options(ETS2_DualSense_Extender PRIVATE /MANIFEST:NO)
endif()

#------------------------------------------------------------------------------
# 5. Automated Unit Test Suite: ETS2_DualSense_Tests
#------------------------------------------------------------------------------
add_executable(ETS2_DualSense_Tests
    "tests/test_main.cpp"
)

target_link_libraries(ETS2_DualSense_Tests PRIVATE
    ets2_ds_core
)

set_target_properties(ETS2_DualSense_Tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(MINGW)
    target_link_options(ETS2_DualSense_Tests PRIVATE
        -static -static-libgcc -static-libstdc++
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,--gc-sections>
        $<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-s>
    )
endif()

#------------------------------------------------------------------------------
# 6. Post-Build Runtime Dependency Placement Beside Root Executable
#------------------------------------------------------------------------------
set(PREBUILT_SCS_DLL "${CMAKE_CURRENT_SOURCE_DIR}/external/scs_release_bin/release_v_1_12_1/Win64/scs-telemetry.dll")

add_custom_command(TARGET ETS2_DualSense_Extender POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:DualSenseWindows>" "${CMAKE_BINARY_DIR}/bin/ds5w_x64.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PREBUILT_SCS_DLL}" "${CMAKE_BINARY_DIR}/bin/scs-telemetry.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PREBUILT_SCS_DLL}" "${CMAKE_CURRENT_SOURCE_DIR}/scs-telemetry.dll"
)
