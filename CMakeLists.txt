cmake_minimum_required(VERSION 3.22.1)
project(cripta)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED ANDROID_NDK)
    set(NATIVE_APP_GLUE_DIR "${ANDROID_NDK}/sources/android/native_app_glue")
elseif(DEFINED CMAKE_ANDROID_NDK)
    set(NATIVE_APP_GLUE_DIR "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")
else()
    message(FATAL_ERROR "No se pudo localizar Android NDK")
endif()

add_library(native_app_glue STATIC
    "${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c")
target_include_directories(native_app_glue PUBLIC "${NATIVE_APP_GLUE_DIR}")

add_library(cripta SHARED main.cpp)
target_include_directories(cripta PRIVATE "${NATIVE_APP_GLUE_DIR}")
target_link_libraries(cripta
    native_app_glue
    android
    log
    EGL
    GLESv2)
