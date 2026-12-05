cmake_minimum_required(VERSION 3.16)
project(UniversalEmojiPacker LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ---- Dear ImGui ----
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# ---- SDL2 ----
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    sdl2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(sdl2)

set(IMGUI_DIR ${imgui_SOURCE_DIR})
add_library(imgui_lib STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC SDL2::SDL2-static)

add_executable(universal_emoji_packer
    src/main.cpp
    src/packer.cpp
    src/filedialog.cpp
)

if(WIN32)
    target_link_libraries(universal_emoji_packer PRIVATE imgui_lib opengl32 comdlg32 shell32 ole32)
    set_target_properties(universal_emoji_packer PROPERTIES WIN32_EXECUTABLE ON)
elseif(APPLE)
    find_library(COCOA_LIBRARY Cocoa)
    target_link_libraries(universal_emoji_packer PRIVATE imgui_lib ${COCOA_LIBRARY})
    target_link_libraries(universal_emoji_packer PRIVATE "-framework OpenGL")
    set_target_properties(universal_emoji_packer PROPERTIES MACOSX_BUNDLE ON)
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(universal_emoji_packer PRIVATE imgui_lib OpenGL::GL dl)
endif()

target_compile_definitions(universal_emoji_packer PRIVATE
    IMGUI_DEFINE_MATH_OPERATORS)

install(TARGETS universal_emoji_packer RUNTIME DESTINATION .)
