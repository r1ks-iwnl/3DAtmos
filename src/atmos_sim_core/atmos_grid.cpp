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

	//CPU cache-hit-maxxing or something
	for(int z = 0; z < grid.depth; z++){
		for(int y = 0; y < grid.height; y++){
			for(int x = 0; x < grid.width; x++){
				int index = grid.index(x, y, z);

				if(grid.solid[index] == 1){
					continue;
				}
				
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

					for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
						float flow = (grid.gases[our_gas][next_index] - grid.gases[our_gas][index]) * grid.FLOW_RATE;
						grid.gases_next[our_gas][index] += flow;
					}
				}
			}
		}
	}

	std::swap(grid.gases, grid.gases_next);
}

void tick(atmos_grid& grid){
	diffusion(grid);
};
