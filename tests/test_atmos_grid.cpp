#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <cstdlib>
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

    srand(1);
	while(ticks_counted <= 1000){
        for(int gas = 0; gas < gas::COUNT; gas++){
            int index1 = std::rand() % grid.size();
            int index2 = std::rand() % grid.size();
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

TEST_CASE("Testing if energy remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    
    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
    }
    
    tick(grid);

    float total_energy = 0.0f;
    for(int i = 0; i < grid.size(); i++){
        total_energy += grid.energy[i];
    }

    int ticks_counted = 0;

    srand(1);
	while(ticks_counted <= 1000){
        int index1 = std::rand() % grid.size();
        int index2 = std::rand() % grid.size();

        if(grid.solid[index1] == 1 || grid.solid[index2] == 1){
            continue;
        }

        float delta = std::min(grid.energy[index2], 1000.0f);
        if(delta > 0.0f){
            grid.energy[index1] += delta;
            grid.energy[index2] -= delta;
            grid.temp[index1] = grid.energy[index1] / grid.cell_heatcap(index1);
            grid.temp[index2] = grid.energy[index2] / grid.cell_heatcap(index2);
        }
        
		tick(grid);
        ticks_counted++;
	}

    float final_energy = 0.0f;
    for(int i = 0; i < grid.size(); i++){
        final_energy += grid.energy[i];
    }

    REQUIRE(total_energy == Catch::Approx(final_energy).epsilon(1e-3));
}
