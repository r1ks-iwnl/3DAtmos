cmake_minimum_required(VERSION 3.25)
project(3DAtmos)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.16.1
)

FetchContent_Declare(
    GLFW
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.93.1
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(Catch2)
FetchContent_MakeAvailable(GLFW)
FetchContent_MakeAvailable(imgui)
FetchContent_MakeAvailable(glm)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})

add_library(glad STATIC src/external/glad/glad.c)
target_include_directories(glad PUBLIC src/external/glad/include)

add_executable(cli 
src/main_cli.cpp
src/atmos_sim_core/atmos_grid.cpp
)

add_executable(unit_test 
tests/test_atmos_grid.cpp
src/atmos_sim_core/atmos_grid.cpp
)

add_executable(3datmos
src/main_gl.cpp
src/atmos_sim_core/atmos_grid.cpp
src/slice_render/slice_renderer.cpp
src/shader/shader.cpp
)

target_link_libraries(3datmos PRIVATE imgui glad glfw opengl32 glm)
target_link_libraries(unit_test PRIVATE Catch2::Catch2WithMain)

#ASAN/UBSAN
if(MSVC)
add_compile_options(/W4 $<$<CONFIG:Debug>:/fsanitize=address>)
endif()

if(MSVC)
    get_filename_component(_msvc_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    file(GLOB _asan_dlls "${_msvc_bin_dir}/clang_rt.asan*.dll")
    if(_asan_dlls)
        add_custom_command(TARGET unit_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_asan_dlls}
                $<TARGET_FILE_DIR:unit_test>
            COMMENT "Copying MSVC ASan runtime DLLs to output directory"
        )
        add_custom_command(TARGET cli POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_asan_dlls}
                $<TARGET_FILE_DIR:cli>
            COMMENT "Copying MSVC ASan runtime DLLs to output directory"
        )
        add_custom_command(TARGET 3datmos POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_asan_dlls}
                $<TARGET_FILE_DIR:3datmos>
            COMMENT "Copying MSVC ASan runtime DLLs to output directory"
        )
    endif()
endif()
