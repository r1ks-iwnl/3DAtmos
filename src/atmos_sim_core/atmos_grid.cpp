#include "atmos_grid.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

constexpr int DIRS[6][3] = {//diagonals...
	{1, 0, 0}, {-1, 0, 0},
	{0, 1, 0}, {0, -1, 0},
	{0, 0, 1}, {0, 0, -1}
};

void diffuse_pair(atmos_grid &grid, int index, float &cell_energy){
	auto c = grid.coords(index);

	for(const auto& d : DIRS){
		int nx = c.x + d[0];
		int ny = c.y + d[1];
		int nz = c.z + d[2];

		if(!grid.in_bounds(nx, ny, nz)){
			continue;
		}

		int next_index = grid.index(nx, ny, nz);

		if(grid.solid[next_index] == 1){
			continue;
		}

		float pressure_delta = grid.pressure[next_index] - grid.pressure[index];
		float donor_pressure = pressure_delta > 0 ? grid.pressure[next_index] : grid.pressure[index];
		float flow = 0.0f;

		if(donor_pressure > 1e-6f){
			float pressure_ratio = pressure_delta / donor_pressure;
			flow = pressure_ratio * grid.FLOW_RATE;
		}

		for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
			//Bulk gas movement from pressure delta
			float delta_mols = 0.0f;
			if(pressure_delta > 0){// gas enters index cell
				delta_mols += flow * grid.gases[our_gas][next_index];
			}
			if(pressure_delta < 0){// gas leaves index cell
				delta_mols += flow * grid.gases[our_gas][index];
			}

			//Gases diffusing among themselves
			delta_mols += (grid.gases[our_gas][next_index] - grid.gases[our_gas][index])
				* DIFFUSION_RATE[our_gas];

			grid.gases_next[our_gas][index] += delta_mols;

			float donor_temp = delta_mols > 0 ? grid.temp[next_index] : grid.temp[index];

			cell_energy += delta_mols * HEAT_CAP[our_gas] * donor_temp;
		}
	}
}

void diffusion(atmos_grid& grid){
	for(int i = 0; i < grid.size(); i++){
		if(grid.vacuum[i] == 1){
			for(int gas = 0; gas < gas::COUNT; gas++){
				grid.gases[gas][i] = 0.0f;
			}
			grid.temp[i] = 0.0f;
		}
	}

	//Sync the buffers
	grid.gases_next = grid.gases;
	grid.energy_next = grid.energy;
	grid.temp_next = grid.temp;

	for(int i = 0; i < grid.size(); i++){
		grid.pressure[i] = grid.total_mols(i) * R_GAS * grid.temp[i];
	}

	for(int index = 0; index < grid.size(); index++){

		if(grid.solid[index] == 1 || grid.vacuum[index] == 1){
			continue;
		}

		float cell_heat_capacity = grid.cell_heatcap(index);

		float cell_energy = cell_heat_capacity * grid.temp[index];

		diffuse_pair(grid, index, cell_energy);
				
		grid.energy_next[index] = cell_energy;

		float end_heat_capacity = grid.cell_heatcap(index, grid.gases_next);

		if(end_heat_capacity > 1e-6f){
			grid.temp_next[index] = cell_energy / end_heat_capacity;
		} else grid.temp_next[index] = 0.0f;
	}

	std::swap(grid.gases, grid.gases_next);
	std::swap(grid.energy, grid.energy_next);
	std::swap(grid.temp, grid.temp_next);
}

float sutherland_conductivity(const atmos_grid &grid, int index, int gas){
	float temp_ratio = std::max(grid.temp[index] / T20C, 0.0f);
	temp_ratio = temp_ratio * std::sqrt(temp_ratio);
	float sutherland_temp = (T20C + SUTHERLAND[gas]) / (grid.temp[index] + SUTHERLAND[gas]);
	return CONDUCTIVITY[gas] * temp_ratio * sutherland_temp;
}

// J
float fourier_law(const atmos_grid &grid, float sutherland_cond, float nsutherland_cond, int index, int nindex){
	float temp_delta = std::abs(grid.temp[nindex] - grid.temp[index]);
	if(sutherland_cond + nsutherland_cond <= 1e-6){
		return 0.0f;
	}
	float face_conductivity = (2 * sutherland_cond * nsutherland_cond) / (sutherland_cond + nsutherland_cond);
	//face area / face length = face length
	return static_cast<float>(face_conductivity * TILE_SIZE * grid.tickrate * temp_delta);
}

void conduct_pairs(atmos_grid &grid, int index, float index_gas_heatcap, float sutherland_cond){
	float index_energy = index_gas_heatcap * grid.temp[index];
	auto c = grid.coords(index);

	for(const auto& d : DIRS){
		int nx = c.x + d[0];
		int ny = c.y + d[1];
		int nz = c.z + d[2];

		if(!grid.in_bounds(nx, ny, nz)){
			continue;
		}
		int next_index = grid.index(nx, ny, nz);

		if(grid.solid[next_index] == 1){
			continue;
		}

		float nindex_gas_heatcap = grid.cell_heatcap(next_index);
		float nindex_energy = 0.0f;
		float nsutherland_cond = 0.0f;

		if(nindex_gas_heatcap <= 1e-6){
			continue;
		}

		float total_mols = grid.total_mols(next_index);
		if(total_mols <= 1e-6){
			continue;
		}

		for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
			float gas_ratio = grid.gases[our_gas][next_index] / total_mols;
			nsutherland_cond += sutherland_conductivity(grid, next_index, our_gas) * gas_ratio;
		}

		nindex_energy += nindex_gas_heatcap * grid.temp[next_index];
		float thermal_equilibrium = 0.0f;
		if(index_gas_heatcap + nindex_gas_heatcap >= 1e-6){
			thermal_equilibrium = (index_energy + nindex_energy) / (index_gas_heatcap + nindex_gas_heatcap);
		}

		float delta_energy = std::min(
			fourier_law(grid, sutherland_cond, nsutherland_cond, index, next_index),
			1.0f/6.0f * index_gas_heatcap * std::abs(thermal_equilibrium - grid.temp[index]));

		delta_energy = std::copysign(delta_energy, grid.temp[next_index] - grid.temp[index]);

		grid.energy_next[index] += delta_energy;
	}
}

void conduct_heat(atmos_grid& grid){
	grid.energy_next = grid.energy;
	for(int index = 0; index < grid.size(); index++){
		if(grid.solid[index] == 1 || grid.vacuum[index] == 1){
			continue;
		}

		float index_gas_heatcap = grid.cell_heatcap(index);
		float sutherland_cond = 0.0f;

		if(index_gas_heatcap <= 1e-6){
			continue;
		}

		float total_mols = grid.total_mols(index);
		if(total_mols <= 1e-6){
			continue;
		}

		for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
			float gas_ratio = grid.gases[our_gas][index] / total_mols;
			sutherland_cond += sutherland_conductivity(grid, index, our_gas) * gas_ratio;
		}

		grid.energy_next[index] = index_gas_heatcap * grid.temp[index];

		conduct_pairs(grid, index, index_gas_heatcap, sutherland_cond);
	}

	for(int i = 0; i < grid.size(); i++){
		float heatcap = grid.cell_heatcap(i);
		if(heatcap <= 1e-6){
			grid.temp[i] = 0.0f;
			continue;
		}

		grid.temp[i] = grid.energy_next[i] / heatcap;
	}
	std::swap(grid.energy, grid.energy_next);
}

void tick(atmos_grid& grid){
	diffusion(grid); //need thermal conduction cause temp stays constant if there's no inflow
	conduct_heat(grid);
}
