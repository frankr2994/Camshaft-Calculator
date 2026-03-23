cmake_minimum_required(VERSION 3.10)
project(CamCalcStandalone)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui/backends
    ${CMAKE_CURRENT_SOURCE_DIR}/implot
)

set(IMGUI_SOURCES
    imgui/imgui.cpp
    imgui/imgui_demo.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_glfw.cpp
    imgui/backends/imgui_impl_opengl3.cpp
)

set(IMPLOT_SOURCES
    implot/implot.cpp
    implot/implot_demo.cpp
    implot/implot_items.cpp
)

add_executable(CamCalcApp
    main.cpp
    CamAppUI.cpp
    CamAppAnimation.cpp
    ${IMGUI_SOURCES}
    ${IMPLOT_SOURCES}
)

target_link_libraries(CamCalcApp PRIVATE
    glfw
    OpenGL::GL
)
