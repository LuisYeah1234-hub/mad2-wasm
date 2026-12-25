# mad2 - ReXGlue Recompiled Project
#
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(mad2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MAD2_WEB "Build for the browser (Emscripten, WebAssembly + WebGPU)" OFF)
if(MAD2_WEB)
    if(NOT EMSCRIPTEN)
        message(FATAL_ERROR "MAD2_WEB needs Emscripten's toolchain: "
                            "source ~/emsdk/emsdk_env.sh && emcmake cmake --preset web-wasm64-release")
    endif()
    include(mad2_wasm.cmake)
    return()
endif()

include(generated/rexglue.cmake)


# Sources
set(MAD2_SOURCES
    src/main.cpp
)

if(WIN32)
    add_executable(mad2 WIN32 ${MAD2_SOURCES})
else()
    add_executable(mad2 ${MAD2_SOURCES})
endif()

# Native WebGPU renderer plugin (docs/webgpu-renderer/README.md), the default
# renderer; the Vulkan one (xenos) is always built too, as the fallback. Needs
# Dawn: tools/build_dawn.sh installs it to out/dawn-install, and the first
# configure runs it when no Dawn is found. -DMAD2_WEBGPU=OFF skips it.
option(MAD2_WEBGPU "Build the WebGPU renderer plugin (rexgpu-webgpu)" ON)
set(MAD2_GPU_PLUGINS xenos)
if(MAD2_WEBGPU)
    find_package(Threads REQUIRED)  # Dawn's exported targets reference Threads::Threads
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/out/dawn-install")
    find_package(Dawn QUIET)
    if(NOT Dawn_FOUND)
        message(STATUS "Dawn not found: building it with tools/build_dawn.bat (first configure only; "
                       "downloads Dawn and takes a while)")
        if(WIN32)
            execute_process(COMMAND cmd /c "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_dawn.bat"
                            RESULT_VARIABLE _dawn_result)
        else()
            execute_process(COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_dawn.sh"
                            RESULT_VARIABLE _dawn_result)
        endif()
        if(NOT _dawn_result EQUAL 0)
            message(FATAL_ERROR "Building Dawn failed (see above). Configure with "
                                "-DMAD2_WEBGPU=OFF to build with the Vulkan renderer only.")
        endif()
        find_package(Dawn REQUIRED)
    endif()
    # Must exist before rexglue_setup_target, which stages in-tree plugins.
    add_subdirectory(src/gpu_webgpu)
    list(APPEND MAD2_GPU_PLUGINS webgpu)
endif()

rexglue_setup_target(mad2 GPU_PLUGINS ${MAD2_GPU_PLUGINS})
