cmake_minimum_required(VERSION 3.20)

# SDK path is taken from the WM_IOT_SDK_PATH environment variable
# (it is set by scripts/env.ps1).
if(NOT SDK_PATH)
    if(DEFINED ENV{WM_IOT_SDK_PATH})
        set(SDK_PATH $ENV{WM_IOT_SDK_PATH})
    endif()
endif()

if(NOT SDK_PATH)
    message(FATAL_ERROR "WM_IOT_SDK_PATH is not set. Run scripts/env.ps1 first (see README).")
endif()

if(NOT EXISTS ${SDK_PATH})
    message(FATAL_ERROR "SDK path does not exist: ${SDK_PATH}")
endif()

include(${SDK_PATH}/tools/cmake/project.cmake)

# Project name = directory name of the example (blink, ball, myapp, ...)
get_filename_component(project_dir_name ${CMAKE_CURRENT_SOURCE_DIR} NAME)
set(PROJECT_NAME ${project_dir_name})

message(STATUS "PROJECT_NAME: ${PROJECT_NAME}")
project(${PROJECT_NAME})
