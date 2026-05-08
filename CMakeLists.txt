cmake_minimum_required(VERSION 3.20)

project(Tuulegeneraator LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Tuulegeneraator")

set(LIBRARIES_DIR "${APP_DIR}/Libraries")
set(IMGUI_DIR "${APP_DIR}/third_party/imgui")

file(GLOB APP_SOURCES CONFIGURE_DEPENDS
    "${APP_DIR}/*.cpp"
    "${APP_DIR}/*.c"
)

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

add_executable(Tuulegeneraator
    ${APP_SOURCES}
    ${IMGUI_SOURCES}
)

target_include_directories(Tuulegeneraator PRIVATE
    "${APP_DIR}"
    "${LIBRARIES_DIR}/include"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

target_compile_definitions(Tuulegeneraator PRIVATE
    GLM_ENABLE_EXPERIMENTAL
)

target_link_libraries(Tuulegeneraator PRIVATE
    "${LIBRARIES_DIR}/lib/glfw3.lib"
    opengl32
)

set_target_properties(Tuulegeneraator PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${APP_DIR}"
)

# Copy models folder
add_custom_command(TARGET Tuulegeneraator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${APP_DIR}/models"
        "$<TARGET_FILE_DIR:Tuulegeneraator>/models"
)

# Copy shader files and texture/image files from Tuulegeneraator/ to build/Debug/
file(GLOB RESOURCE_FILES CONFIGURE_DEPENDS
    "${APP_DIR}/*.vert"
    "${APP_DIR}/*.frag"
    "${APP_DIR}/*.geom"
    "${APP_DIR}/*.jpg"
    "${APP_DIR}/*.jpeg"
    "${APP_DIR}/*.png"
    "${APP_DIR}/*.ini"
)

foreach(RESOURCE_FILE ${RESOURCE_FILES})
    add_custom_command(TARGET Tuulegeneraator POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${RESOURCE_FILE}"
            "$<TARGET_FILE_DIR:Tuulegeneraator>"
    )
endforeach()