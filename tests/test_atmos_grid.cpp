#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <cmath>
#include <random>
#include "../src/atmos_sim_core/atmos_grid.hpp"

constexpr double ATMOS_TICK = 0.01;

TEST_CASE("Testing if room remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
    }

    float expected_pressure = (100.0f * static_cast<float>(gas::COUNT)) * R_GAS * T20C;

    int ticks_counted = 0;
    while(ticks_counted < 1000){
        tick(grid);
        ticks_counted++;
    }

    for(int i = 0; i < grid.size(); i++){
        INFO("cell " << i);
        REQUIRE(grid.temp[i] == T20C);
        REQUIRE(grid.pressure[i] == Catch::Approx(expected_pressure));
        for(int gas = 0; gas < gas::COUNT; gas++){
            INFO("cell " << i << " gas " << gas);
            REQUIRE(grid.gases[gas][i] == 100.0f);
        }
    }
}

TEST_CASE("Testing if mass remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    double initial_mols = 0.0;
    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
        initial_mols += grid.total_mols(i);
    }

    std::mt19937 rng(1);
    std::uniform_int_distribution<int> dist(0, grid.size() - 1);

    int ticks_counted = 0;
    while(ticks_counted < 1000){
        for(int gas = 0; gas < gas::COUNT; gas++){
            int index1 = dist(rng);
            int index2 = dist(rng);

            if(grid.gases[gas][index2] >= 10){
                grid.gases[gas][index1] += 10;
                grid.gases[gas][index2] -= 10;
            }
        }
        tick(grid);
        ticks_counted++;
    }

    double total_mols = 0.0;
    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            INFO("cell " << i << " gas " << gas);
            REQUIRE(std::isfinite(grid.gases[gas][i]));
            REQUIRE(grid.gases[gas][i] >= 0.0f);
        }
        total_mols += grid.total_mols(i);
    }

    REQUIRE(total_mols == Catch::Approx(initial_mols).margin(0.1));
}

TEST_CASE("Testing if energy remains stable", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(10, 10, 10, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 100;
        }
    }

    tick(grid);

    double total_energy = 0.0;
    for(int i = 0; i < grid.size(); i++){
        total_energy += grid.energy[i];
    }

    std::mt19937 rng(1);
    std::uniform_int_distribution<int> dist(0, grid.size() - 1);

    int ticks_counted = 0;
    while(ticks_counted < 1000){
        int index1 = dist(rng);
        int index2 = dist(rng);

        if(index1 != index2 && grid.solid[index1] != 1 && grid.solid[index2] != 1){
            float heatcap1 = grid.cell_heatcap(index1);
            float heatcap2 = grid.cell_heatcap(index2);
            float delta = std::min(grid.energy[index2], 1000.0f);
            if(delta > 0.0f && heatcap1 > 1e-6f && heatcap2 > 1e-6f){
                grid.energy[index1] += delta;
                grid.energy[index2] -= delta;
                grid.temp[index1] = grid.energy[index1] / heatcap1;
                grid.temp[index2] = grid.energy[index2] / heatcap2;
            }
        }

        tick(grid);
        ticks_counted++;
    }

    double final_energy = 0.0;
    for(int i = 0; i < grid.size(); i++){
        INFO("cell " << i);
        REQUIRE(std::isfinite(grid.energy[i]));
        REQUIRE(grid.energy[i] >= 0.0f);
        REQUIRE(std::isfinite(grid.temp[i]));
        REQUIRE(grid.temp[i] >= 0.0f);
        final_energy += grid.energy[i];
    }

    REQUIRE(final_energy == Catch::Approx(total_energy).epsilon(1e-4));
}

TEST_CASE("Testing if vacuum drains room", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(3, 3, 1, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 50.0f;
        }
    }

    int vacuum_idx = grid.size() - 1;
    grid.vacuum[vacuum_idx] = 1;

    float prev_mols = 0.0f;
    for(int i = 0; i < grid.size(); i++){
        prev_mols += grid.total_mols(i);
    }

    int ticks_counted = 0;
    while(ticks_counted < 1000){
        tick(grid);

        REQUIRE(grid.total_mols(vacuum_idx) == 0.0f);
        REQUIRE(grid.temp[vacuum_idx] == 0.0f);
        REQUIRE(grid.pressure[vacuum_idx] == 0.0f);

        float current_mols = 0.0f;
        for(int i = 0; i < grid.size(); i++){
            current_mols += grid.total_mols(i);
        }

        // Vacuum should only ever remove mass, never create it
        REQUIRE(current_mols <= prev_mols + 1e-4f);
        prev_mols = current_mols;
        ticks_counted++;
    }

    REQUIRE(prev_mols == Catch::Approx(0.0f).margin(0.01f));
}

TEST_CASE("Testing if vacuumed room can be refilled", "[atmos_grid]"){
    atmos_grid grid = atmos_grid(3, 3, 1, ATMOS_TICK);

    for(int i = 0; i < grid.size(); i++){
        for(int gas = 0; gas < gas::COUNT; gas++){
            grid.gases[gas][i] = 50.0f;
        }
    }

    int vacuum_idx = grid.size() - 1;
    grid.vacuum[vacuum_idx] = 1;

    // vacuum the room
    for(int ticks = 0; ticks < 1000; ticks++){
        tick(grid);
    }

    double mols_after_vacuum = 0.0;
    for(int i = 0; i < grid.size(); i++){
        mols_after_vacuum += grid.total_mols(i);
    }
    REQUIRE(mols_after_vacuum == Catch::Approx(0.0).margin(0.01));

    // seal the vacuum and refill
    grid.vacuum[vacuum_idx] = 0;
    double injected_o2 = 100.0 * grid.size();
    grid.gases[gas::O2][0] += static_cast<float>(injected_o2);
    grid.temp[0] = T20C;

    double expected_o2 = 0.0;
    for(int i = 0; i < grid.size(); i++){
        expected_o2 += grid.gases[gas::O2][i];
    }

    for(int ticks = 0; ticks < 1000; ticks++){
        tick(grid);
    }

    double final_o2 = 0.0;
    for(int i = 0; i < grid.size(); i++){
        INFO("cell " << i);
        REQUIRE(std::isfinite(grid.gases[gas::O2][i]));
        REQUIRE(grid.gases[gas::O2][i] == Catch::Approx(100.0f).margin(0.5f));
        REQUIRE(grid.gases[gas::N2][i] == Catch::Approx(0.0f).margin(0.01f));
        REQUIRE(std::isfinite(grid.temp[i]));
        REQUIRE(grid.temp[i] == Catch::Approx(T20C).margin(0.5f));
        REQUIRE(grid.pressure[i] > 0.0f);
        final_o2 += grid.gases[gas::O2][i];
    }

    REQUIRE(final_o2 == Catch::Approx(expected_o2).margin(0.1));
}
