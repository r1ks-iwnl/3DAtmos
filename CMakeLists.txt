cmake_minimum_required(VERSION 3.25)
project(3DAtmos)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)


add_executable(cli src/main_cli.cpp
    src/atmos_sim_core/atmos_grid.hpp
    src/atmos_sim_core/atmos_grid.cpp)

#ASAN/UBSAN
if(MSVC)
    add_compile_options(/W4 $<$<CONFIG:Debug>:/fsanitize=address>)
endif()

include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.16.1
)

FetchContent_MakeAvailable(Catch2)


add_executable(unit_test tests/test_atmos_grid.cpp
    src/atmos_sim_core/atmos_grid.hpp
    src/atmos_sim_core/atmos_grid.cpp   )

target_link_libraries(unit_test PRIVATE Catch2::Catch2WithMain)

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
    endif()
endif()