#include "atmos_grid.hpp"
#include <utility>

constexpr int DIRS[6][3] = {
	{1, 0, 0}, {-1, 0, 0},
	{0, 1, 0}, {0, -1, 0},
	{0, 0, 1}, {0, 0, -1}
};

void diffusion(atmos_grid& grid){
	//Sync the buffers
	grid.gases_next = grid.gases;
	grid.temp_next = grid.temp;

	for(int i = 0; i < grid.size(); i++){
		grid.pressure[i] = grid.total_mols(i) * R_GAS * grid.temp[i];
	}

	//CPU cache-hit-maxxing or something
	for(int z = 0; z < grid.depth; z++){ //the nesting is FUCKED
		for(int y = 0; y < grid.height; y++){
			for(int x = 0; x < grid.width; x++){
				int index = grid.index(x, y, z);

				if(grid.solid[index] == 1){
					continue;
				}
				float cell_heat_capacity = 0.0f;
				for(int gas = 0; gas < gas::COUNT; gas++){
					cell_heat_capacity += grid.gases[gas][index] * HEAT_CAP[gas];
				}
				float cell_energy = cell_heat_capacity * grid.temp[index];
				
				for(const auto& d : DIRS){
					int nx = x + d[0];
					int ny = y + d[1];
					int nz = z + d[2];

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

				float end_heat_capacity = 0.0f;

				for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
					end_heat_capacity += grid.gases_next[our_gas][index] * HEAT_CAP[our_gas];
				}

				if(end_heat_capacity > 1e-6f){
					grid.temp_next[index] = cell_energy / end_heat_capacity;
				} else grid.temp_next[index] = 0.0f;		
			}
		}
	}

	std::swap(grid.gases, grid.gases_next);
	std::swap(grid.temp, grid.temp_next);
}

void tick(atmos_grid& grid){
	diffusion(grid);
};
