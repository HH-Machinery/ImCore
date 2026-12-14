cmake_minimum_required(VERSION 3.25)

project(ImCore VERSION 0.1.0 LANGUAGES C CXX)

# Inputs. Set these before add_subdirectory(ImCore):
#   IMCORE_IMGUI_DIR    Dear ImGui checkout (docking branch)
#   IMCORE_STB_DIR      directory containing stb_image.h
#   IMCORE_SDL3_TARGET  SDL3 target to link, e.g. SDL3::SDL3 or SDL3::SDL3-shared
set(IMCORE_IMGUI_DIR "" CACHE PATH "Dear ImGui source directory")
set(IMCORE_STB_DIR "" CACHE PATH "Directory containing stb_image.h")
set(IMCORE_SDL3_TARGET "SDL3::SDL3" CACHE STRING "SDL3 target to link against")

foreach(required_dir IMCORE_IMGUI_DIR IMCORE_STB_DIR)
    if(NOT ${required_dir} OR NOT IS_DIRECTORY "${${required_dir}}")
        message(FATAL_ERROR "ImCore: ${required_dir} must point to an existing directory (got '${${required_dir}}')")
    endif()
endforeach()

find_package(Vulkan REQUIRED)

add_library(imcore_imgui STATIC
    ${IMCORE_IMGUI_DIR}/imgui.cpp
    ${IMCORE_IMGUI_DIR}/imgui_draw.cpp
    ${IMCORE_IMGUI_DIR}/imgui_tables.cpp
    ${IMCORE_IMGUI_DIR}/imgui_widgets.cpp
    ${IMCORE_IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
    ${IMCORE_IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
)

target_include_directories(imcore_imgui
    PUBLIC
        ${IMCORE_IMGUI_DIR}
        ${IMCORE_IMGUI_DIR}/backends
)

target_link_libraries(imcore_imgui
    PUBLIC
        Vulkan::Vulkan
        ${IMCORE_SDL3_TARGET}
)

add_library(imcore STATIC
    src/about_window.cpp
    src/application.cpp
    src/icon_manager.cpp
    src/navbar.cpp
    src/shortcut_manager.cpp
    src/theme_manager.cpp
    src/vulkan_runtime.cpp
    src/window_icon.cpp
    src/window_mode.cpp
    src/window_registry.cpp
    src/workspace_browser_window.cpp
    src/workspace_hosts.cpp
)
add_library(imcore::imcore ALIAS imcore)

target_include_directories(imcore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${IMCORE_STB_DIR}
)

target_link_libraries(imcore
    PUBLIC
        imcore_imgui
)

target_compile_features(imcore PUBLIC cxx_std_20)
