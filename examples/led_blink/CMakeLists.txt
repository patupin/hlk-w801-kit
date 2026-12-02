cmake_minimum_required(VERSION 3.20)

# SDK path: either the WM_IOT_SDK_PATH environment variable (if set),
# or the folder two levels up (when the example lives in <sdk>/examples/<name>).
if(NOT SDK_PATH)
    get_filename_component(SDK_PATH ../../ ABSOLUTE)
    if(EXISTS $ENV{WM_IOT_SDK_PATH})
        set(SDK_PATH $ENV{WM_IOT_SDK_PATH})
    endif()
endif()

if(NOT EXISTS ${SDK_PATH})
    message(FATAL_ERROR "SDK path Error, Please set WM_IOT_SDK_PATH variable")
endif()

include(${SDK_PATH}/tools/cmake/project.cmake)

# Project name = directory name of the example
get_filename_component(project_dir_name ${CMAKE_CURRENT_SOURCE_DIR} NAME)
set(PROJECT_NAME ${project_dir_name})

message(STATUS "PROJECT_NAME: ${PROJECT_NAME}")
project(${PROJECT_NAME})
