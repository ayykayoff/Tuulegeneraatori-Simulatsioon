cmake_minimum_required(VERSION 3.21)
project(Tuulegeneraator LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

option(BUILD_SIMULATOR "Build the OpenGL application" ON)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use a separate build directory, e.g. cmake -S . -B build-local")
endif()

set(app "${CMAKE_CURRENT_SOURCE_DIR}/Tuulegeneraator")
set(imgui "${app}/third_party/imgui")

# The calculation can also be built without a window or graphics driver.
add_library(turbine_physics STATIC "${app}/TurbinePhysics.cpp")
target_include_directories(turbine_physics PUBLIC "${app}" "${app}/Libraries/include")
target_sources(turbine_physics PRIVATE "${app}/BemRotor.cpp")

include(CTest)
if(BUILD_TESTING)
    add_executable(bem_check tools/bem/check.cpp)
    target_link_libraries(bem_check PRIVATE turbine_physics)
    add_test(NAME bem_loads COMMAND bem_check)

    add_executable(control_check tools/bem/control_check.cpp)
    target_link_libraries(control_check PRIVATE turbine_physics)
    add_test(NAME turbine_controls COMMAND control_check)
endif()
add_executable(experiment tools/bem/experiment.cpp)
target_link_libraries(experiment PRIVATE turbine_physics)

if(NOT BUILD_SIMULATOR)
    return()
endif()

# MSVC Release must not link to a GLFW binary built against the debug CRT.
if(WIN32)
    set(USE_SYSTEM_GLFW OFF)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    option(USE_SYSTEM_GLFW "Use an installed GLFW library" ON)
else()
    message(FATAL_ERROR "For calculations only, configure with -DBUILD_SIMULATOR=OFF.")
endif()

if(USE_SYSTEM_GLFW)
    find_library(glfw_lib NAMES glfw glfw3 REQUIRED)
else()
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
    add_subdirectory("${app}/third_party/glfw" "${CMAKE_CURRENT_BINARY_DIR}/glfw" EXCLUDE_FROM_ALL)
    set(glfw_lib glfw)
endif()

foreach(path IN ITEMS Libraries/include/GLFW/glfw3.h Libraries/include/GLFW/glfw3native.h
                      Libraries/include/glad/glad.h third_party/imgui/imgui.cpp
                      glad.c stb_image.cpp models/turbine/turbine.gltf models/turbine/turbine.bin
                      default.vert default.frag)
    if(NOT EXISTS "${app}/${path}")
        message(FATAL_ERROR "Missing Tuulegeneraator/${path}. Check the source archive and bundled libraries.")
    endif()
endforeach()

add_executable(Tuulegeneraator
    Tuulegeneraator/main.cpp Tuulegeneraator/Interface.cpp Tuulegeneraator/Camera.cpp
    Tuulegeneraator/EBO.cpp Tuulegeneraator/VAO.cpp Tuulegeneraator/VBO.cpp
    Tuulegeneraator/Model.cpp Tuulegeneraator/Mesh.cpp Tuulegeneraator/Texture.cpp
    Tuulegeneraator/WakeParticles.cpp Tuulegeneraator/shaderClass.cpp
    Tuulegeneraator/glad.c Tuulegeneraator/stb_image.cpp
    "${imgui}/imgui.cpp" "${imgui}/imgui_draw.cpp" "${imgui}/imgui_tables.cpp"
    "${imgui}/imgui_widgets.cpp" "${imgui}/backends/imgui_impl_glfw.cpp"
    "${imgui}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(Tuulegeneraator PRIVATE "${imgui}" "${imgui}/backends")
target_compile_definitions(Tuulegeneraator PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(Tuulegeneraator PRIVATE turbine_physics "${glfw_lib}" ${CMAKE_DL_LIBS})
if(WIN32)
    target_link_libraries(Tuulegeneraator PRIVATE opengl32)
elseif(USE_SYSTEM_GLFW)
    # The system library may provide GLFW 3.3 while the bundled headers are 3.4.
    include(CheckLibraryExists)
    check_library_exists("${glfw_lib}" glfwGetPlatform "" GLFW_HAS_PLATFORM_QUERY)
    if(NOT GLFW_HAS_PLATFORM_QUERY)
        target_compile_definitions(Tuulegeneraator PRIVATE IMGUI_IMPL_GLFW_DISABLE_WAYLAND=)
    endif()
endif()
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT Tuulegeneraator)
set_target_properties(Tuulegeneraator PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Tuulegeneraator>")

# Update the resources even when only a shader or a model has changed.
file(GLOB assets CONFIGURE_DEPENDS "${app}/*.vert" "${app}/*.frag" "${app}/*.geom"
                                  "${app}/*.jpg" "${app}/*.jpeg" "${app}/*.png")
add_custom_target(simulator_assets
    COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:Tuulegeneraator>"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${app}/models/turbine" "$<TARGET_FILE_DIR:Tuulegeneraator>/models/turbine"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${assets} "$<TARGET_FILE_DIR:Tuulegeneraator>"
    VERBATIM
)
# Copy initial UI settings once. Keep the saved window layout between builds.
if(EXISTS "${app}/imgui.ini")
    add_custom_command(TARGET Tuulegeneraator POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -DINPUT_FILE=${app}/imgui.ini
                -DOUTPUT_FILE=$<TARGET_FILE_DIR:Tuulegeneraator>/imgui.ini
                -P "${CMAKE_CURRENT_BINARY_DIR}/init_imgui.cmake" VERBATIM)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/init_imgui.cmake" [=[
if(NOT EXISTS "${OUTPUT_FILE}")
    file(COPY_FILE "${INPUT_FILE}" "${OUTPUT_FILE}")
endif()
]=])
endif()
add_dependencies(Tuulegeneraator simulator_assets)
