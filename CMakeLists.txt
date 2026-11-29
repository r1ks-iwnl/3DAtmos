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


#add_executable(unit_test, )
#target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)