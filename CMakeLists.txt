cmake_minimum_required(VERSION 3.13.0)

# ==========================================
# PROJECT CONFIGURATION
# ==========================================

set(BA67_SOUND_BACKEND "DEFAULT" CACHE STRING "Select feature mode: DEFAULT, NONE")
set_property(CACHE BA67_SOUND_BACKEND PROPERTY STRINGS "DEFAULT" "NONE")
if(${BA67_SOUND_BACKEND} STREQUAL "DEFAULT" )
add_compile_definitions(BA67_SOUND_BACKEND_DEFAULT)
else()
add_compile_definitions(BA67_SOUND_BACKEND_NONE)
endif()

set(BA67_GRAPHICS_CRT_EMULATION "ON" CACHE STRING "CRT emulation for graphics: ON, OFF")
set_property(CACHE BA67_GRAPHICS_CRT_EMULATION PROPERTY STRINGS "ON" "OFF")
if(${BA67_GRAPHICS_CRT_EMULATION} STREQUAL "ON" )
add_compile_definitions(BA67_GRAPHICS_CRT_EMULATION_ON)
else()
add_compile_definitions(BA67_GRAPHICS_CRT_EMULATION_OFF)
endif()

set(BA67_GRAPHICS_ENABLE_OPENGL "ON" CACHE STRING "Enable OpenGL: ON, OFF")
set_property(CACHE BA67_GRAPHICS_ENABLE_OPENGL PROPERTY STRINGS "ON" "OFF")
if(${BA67_GRAPHICS_ENABLE_OPENGL} STREQUAL "ON" )
add_compile_definitions(BA67_GRAPHICS_ENABLE_OPENGL_ON)
else()
add_compile_definitions(BA67_GRAPHICS_ENABLE_OPENGL_OFF)
endif()

set(BA67_GRAPHICS_ENABLE_EMOJI "ON" CACHE STRING "Enable Emoji font: ON, OFF")
set_property(CACHE BA67_GRAPHICS_ENABLE_EMOJI PROPERTY STRINGS "ON" "OFF")
if(${BA67_GRAPHICS_ENABLE_EMOJI} STREQUAL "ON" )
add_compile_definitions(BA67_GRAPHICS_ENABLE_EMOJI)
else()
add_compile_definitions(BA67_GRAPHICS_ENABLE_EMOJI)
endif()


# Minimum required variables/pathes
set(APP_NAME              "BA67") # only set here. Better not change it, then.
message("===========================================================")
message("=== ${APP_NAME} ===")
message("===========================================================")

if (EMSCRIPTEN)
    message("project EMSCRIPTEN")
    project(${APP_NAME} LANGUAGES CXX C)
elseif (WIN32)
    message("project WIN32")
    project(${APP_NAME} LANGUAGES CXX C RC)
else()
    project(${APP_NAME} LANGUAGES CXX C)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (MSVC)
    # this one fixes intellisense
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++20 /Zc:__cplusplus")
    # set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug>:EditAndContinue>")
endif()

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()




add_compile_definitions(_CRT_SECURE_NO_WARNINGS=1)
add_compile_definitions(_UNICODE=1 UNICODE=1) # Windows needs this

# CMake defines NDEBUG for release builds
add_compile_options("$<$<CONFIG:DEBUG>:-DDEBUG>")
add_compile_options("$<$<CONFIG:DEBUG>:-D_DEBUG>")

# Hide all warnings for release builds
# if(CMAKE_BUILD_TYPE STREQUAL "Release")
#     if (MSVC)
#         add_compile_options(/W0)
#     else()
#         add_compile_options(-w)
#     endif()
# endif()

# DEBUG and _DEBUG preprocessor defines. NDEBUG is set for release mode by CMake.
if( ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug") OR ("${CMAKE_BUILD_TYPE}" STREQUAL "DEBUG"))
    add_compile_definitions(DEBUG=1 _DEBUG=1)
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/bin")

if (EMSCRIPTEN)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/bin/html")
endif()

# Unicode build (for Windows runtime)
if (MSVC)
    # add_compile_options("/bigobj") add_compile_options -> does not seem to work. Must use CMAKE_CXX_FLAGS
    # add_compile_options("/MP")
    # set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /bigobj") # Increase Number of Sections in .Obj file
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP") # multi-processor compiling
endif()


# === App Source ===
file(GLOB APP_SOURCES # cpp files
    "src/*.cpp"
    )
file(GLOB JS_SOURCES # js files
    "web-app/*.js"
    )
file(GLOB APP_HEADERS # headers
    "src/*.h"
    )

file(GLOB_RECURSE SOLOUD_CPP 
    ./soloud/src/audiosource/*.cpp
    ./soloud/src/audiosource/*.c
    ./soloud/src/backend/miniaudio/*.cpp
    ./soloud/src/core/*.cpp
    ./soloud/src/filter/*.cpp
    )

file(GLOB_RECURSE SERIAL_CPP 
    ./serial-io/*.cpp
    )

# FPL takes care of wWinMain and calls main
add_executable(${APP_NAME} "${APP_SOURCES}" "${APP_HEADERS}" "${JS_SOURCES}")
# includes
include_directories(AFTER ./src)
include_directories(AFTER ./final_platform_layer)

# precompiled headers (CMake 3.16.0-RC2 and greater)
if(${CMAKE_VERSION} VERSION_GREATER_EQUAL "3.16.0")
    target_precompile_headers(${APP_NAME} PUBLIC src/stdafx.h "$<$<COMPILE_LANGUAGE:CXX>:cxx_only.h>")
    target_precompile_headers(${APP_NAME} PUBLIC src/stdafx.h "$<$<COMPILE_LANGUAGE:C>:c_only.h>")
endif()

# SoLoud
add_compile_definitions(WITH_MINIAUDIO=1)

if (CMAKE_SYSTEM_PROCESSOR MATCHES "(i386)|(i686)")
    add_compile_definitions(DISABLE_SIMD=1) # error: inlining failed ... __mm_load_ps because processor has no SSE2
endif()

add_library(lib_soloud OBJECT "${SOLOUD_CPP}")
include_directories(AFTER ./soloud/include)
target_link_libraries(${APP_NAME} PUBLIC lib_soloud)

# Minifetch
add_subdirectory(./minifetch)
target_link_libraries(${APP_NAME} PRIVATE minifetch)


# OpenGL
if(${BA67_GRAPHICS_ENABLE_OPENGL} STREQUAL "ON" )
find_package(OpenGL)
TARGET_LINK_LIBRARIES(${APP_NAME} PRIVATE OpenGL::GL)
endif()

# GLAD
if(${BA67_GRAPHICS_ENABLE_OPENGL} STREQUAL "ON" )
include_directories(AFTER ./glad/include)
target_sources(${APP_NAME} PUBLIC glad/src/glad.cpp)
endif()

# serial-io
add_library(lib_serial OBJECT "${SERIAL_CPP}")
include_directories(AFTER ./serial-io)
target_link_libraries(${APP_NAME} PUBLIC lib_serial)


# Bluetooth on Linux
# if(${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
#     target_link_libraries(${APP_NAME} PRIVATE bluetooth)
# endif()


# find_package() can use cmake/FindXXXX.cmake
# set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")


# OpenMP (parallel computing)
if(NOT EMSCRIPTEN)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(${APP_NAME} PUBLIC OpenMP::OpenMP_CXX)
    endif()
endif()

# Windows Icon
if (WIN32)
    add_library(windows_resource_lib OBJECT "resources/resource.rc")
    target_link_libraries(${APP_NAME} PUBLIC windows_resource_lib)
endif()

# Website
add_custom_command(
    TARGET ${APP_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_LIST_DIR}/readme.md" "${CMAKE_CURRENT_LIST_DIR}/www.ba67.org/"
)


# Emscripten specific
if (EMSCRIPTEN)
    # Emscripten-specific flags

    # -sEXPORTED_FUNCTIONS='[_main,_emscripten_push_key,_emscripten_set_mouse]' \
    # -sEXTRA_EXPORTED_RUNTIME_METHODS='[\"ccall\",\"cwrap\"]' \

    # Tell Emscripten to output HTML instead of JS
    set_target_properties(${APP_NAME} PROPERTIES
        SUFFIX ".html"
    )
    set_target_properties(${APP_NAME} PROPERTIES
        TARGET_FILE_BASE_NAME "ba67"
    )


    set_target_properties(${APP_NAME} PROPERTIES
    COMPILE_FLAGS "-std=c++20 -fexceptions  -O2 -sUSE_SDL=2"
    )

    set_target_properties(${APP_NAME} PROPERTIES
    LINK_FLAGS "\
    -emrun \
    -fexceptions \
    -O2 \
    -sEXPORT_ALL \
    -sWASM=1 \
    -sWASM_BIGINT \
    -sFETCH \
    -sUSE_SDL=2 \
    -sASYNCIFY \
    -sEXPORTED_FUNCTIONS=[_ba67_push_sdl_textinput,_main,_malloc] \
    -sEXPORTED_RUNTIME_METHODS=ccall,cwrap \
    -sSTACK_SIZE=1048576 \
    -sFORCE_FILESYSTEM=1 \
    -sMINIFY_HTML=0 \
    -lidbfs.js \
    --shell-file \"${CMAKE_CURRENT_LIST_DIR}/web-app/shell.html\"  \
    "
    )
# These should be added


# these are not required
#    -sMODULARIZE=1 \
#    -std=c++20 \

    # Copy PWA/HTML assets to build output
    file(GLOB HTML_ASSETS
    # "${CMAKE_CURRENT_LIST_DIR}/web-app/*.json"
    "${CMAKE_CURRENT_LIST_DIR}/web-app/*.css"
    "${CMAKE_CURRENT_LIST_DIR}/web-app/*.js"
    "${CMAKE_CURRENT_LIST_DIR}/web-app/*.png"
    "${CMAKE_CURRENT_LIST_DIR}/web-app/*.ico"
    )
    foreach(asset ${HTML_ASSETS})
        add_custom_command(
            TARGET ${APP_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${asset}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/"
        )
    endforeach()
endif()



# Test
if (EMSCRIPTEN)

else()
    enable_testing()
    add_test(NAME MATH
    COMMAND "${APP_NAME}" "${CMAKE_CURRENT_LIST_DIR}/test/general.bas"
    )
endif()





