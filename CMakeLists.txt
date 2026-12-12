cmake_minimum_required(VERSION 3.16)
project(WhatRemains CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(NOT WIN32)
    message(FATAL_ERROR "WHAT REMAINS is a Win32 application. Build it with MSVC or MinGW.")
endif()

add_executable(WhatRemains WIN32
    src/platform/win32_main.cpp
    src/game/game.cpp
)

target_include_directories(WhatRemains PRIVATE src)
target_compile_options(WhatRemains PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/O2 /W3 /EHsc>)
target_link_libraries(WhatRemains PRIVATE gdi32 user32 ole32 winmm uuid)

set_target_properties(WhatRemains PROPERTIES
    OUTPUT_NAME "WhatRemains"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
