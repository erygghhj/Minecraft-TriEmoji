cmake_minimum_required(VERSION 3.18)
project(UniversalEmojiPacker C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SDL2 source tree is copied here by CI
add_subdirectory(SDL)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_compile_definitions(imgui PUBLIC IMGUI_DEFINE_MATH_OPERATORS)
target_include_directories(imgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/SDL/include)
target_link_libraries(imgui PUBLIC SDL2::SDL2)

add_library(main SHARED
    src/main.cpp
    src/packer.cpp
    src/filedialog.cpp
    src/android_picker.cpp
)
target_include_directories(main PRIVATE ${IMGUI_DIR} ${IMGUI_DIR}/backends ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(main PRIVATE IMGUI_DEFINE_MATH_OPERATORS)
target_link_libraries(main imgui SDL2::SDL2 GLESv2 log android)
