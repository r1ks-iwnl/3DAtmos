#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "../src/atmos_sim_core/atmos_grid.hpp"

constexpr double ATMOS_TICK = 0.01;

TEST_CASE("Testing if room remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
    }

    int ticks_counted = 0;

	while(ticks_counted <= 1000){
		tick(grid);
        ticks_counted++;
	}

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            INFO("cell " << i << " gas " << gas);
            REQUIRE(grid.gases[gas][i] == 100.0f);
        }
    }
}

TEST_CASE("Testing if mass remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
    }

    int ticks_counted = 0;

	while(ticks_counted <= 1000){
        for(int gas = 0; gas < gas::COUNT; gas++){
            int index1 = std::rand() % 1000;
            int index2 = std::rand() % 1000;
            //hacky stuff that should be ideally solved in diffuse()
            if(grid.gases[gas][index2] >= 10){
                grid.gases[gas][index1] += 10;
                grid.gases[gas][index2] -= 10;
            }
        }
		tick(grid);
        ticks_counted++;
	}

    float total_mols = 0.0f;
    for(int i = 0; i < grid.size(); i++){
        total_mols += grid.total_mols(i);
    }

    REQUIRE(total_mols == Catch::Approx(100000 * gas::COUNT).margin(0.1f));
}
