cmake_minimum_required(VERSION 3.16)
project(BurnRate VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ------------------------------------------------------------------ game
add_executable(BurnRate
    src/platform/win32_main.cpp
    src/sim/sim.cpp
    src/render/render.cpp
)

if(WIN32)
    target_link_libraries(BurnRate PRIVATE ole32 winmm uuid gdi32 user32)
    set_target_properties(BurnRate PROPERTIES WIN32_EXECUTABLE TRUE)
    target_compile_definitions(BurnRate PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    # static runtime so the exe has no redistributable dependency
    if(MSVC)
        set_property(TARGET BurnRate PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
        target_compile_options(BurnRate PRIVATE /W4 /permissive- /O2 /GL)
        target_link_options(BurnRate PRIVATE /LTCG)
    else()
        target_link_options(BurnRate PRIVATE -static -s)
        target_compile_options(BurnRate PRIVATE -Wall -Wextra -O2)
    endif()
    add_custom_command(TARGET BurnRate POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Built: $<TARGET_FILE:BurnRate>"
        VERBATIM)
else()
    message(WARNING "BURN RATE targets Windows. Use tools/preview.cpp to run the sim headless on Linux/macOS.")
endif()

# ------------------------------------------------------------------ dev tools (linux/mac, for artists & testing)
if(NOT WIN32)
    add_executable(preview tools/preview.cpp src/sim/sim.cpp)
    add_executable(showcase tools/showcase.cpp src/sim/sim.cpp)
endif()
