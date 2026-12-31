# MQ2AutoSize for the Hailstone client (https://github.com/projecthailstone/hailstone-client). See README.md here.
cmake_minimum_required(VERSION 3.25)
project(MQ2AutoSizeHailstone LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "MQ2AutoSize uses the Windows ini functions and builds for Windows only")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(HAILSTONE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../hailstone-client" CACHE PATH "A hailstone-client checkout (its sdk/ is used)")
if(NOT EXISTS "${HAILSTONE_DIR}/sdk/hailstone_plugin.h")
  message(FATAL_ERROR "No sdk/hailstone_plugin.h in HAILSTONE_DIR (${HAILSTONE_DIR})")
endif()

# Dear ImGui for the settings window: the client shares its context, so this has to be the client's own version
# (hailstone-client/cmake/Dependencies.cmake) with the same options.
include(FetchContent)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG c1aaac65e896a45f81f47a4d68f9959e0f86c859 # v1.93.0
  SOURCE_SUBDIR not-a-subproject)
FetchContent_MakeAvailable(imgui)
add_library(imgui STATIC ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp ${imgui_SOURCE_DIR}/imgui_tables.cpp
                         ${imgui_SOURCE_DIR}/imgui_widgets.cpp ${imgui_SOURCE_DIR}/imgui_demo.cpp)
target_compile_features(imgui PUBLIC cxx_std_20)
target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR})

add_library(MQ2AutoSize MODULE ../MQ2AutoSize.cpp MQCompat.h Exports.h)
target_compile_features(MQ2AutoSize PRIVATE cxx_std_20)
target_compile_definitions(MQ2AutoSize PRIVATE HAILSTONE_BUILD _CRT_SECURE_NO_WARNINGS)
target_compile_options(MQ2AutoSize PRIVATE /W3 /utf-8)
target_include_directories(MQ2AutoSize PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${HAILSTONE_DIR}/sdk)
target_compile_definitions(MQ2AutoSize PRIVATE MQCOMPAT_IMGUI)
target_link_libraries(MQ2AutoSize PRIVATE imgui)

# cmake --install <build> --prefix <Hailstone's folder, the one with hailstone.exe>
install(TARGETS MQ2AutoSize LIBRARY DESTINATION plugins)
