#include <algorithm>
#include <chrono>
#include <thread>
#include "atmos_sim_core/atmos_grid.hpp"
#include <iostream>

constexpr double ATMOS_TICK = 0.1; //10 ticks/s
void render_grid_console(const atmos_grid& grid, float max_o2);

int main(){
	auto last_time = std::chrono::steady_clock::now();
	double accumulated = 0.0;

	atmos_grid grid = atmos_grid(3, 3, 1, ATMOS_TICK);
	grid.gases[gas::O2][0] = 50;
    grid.gases[gas::O2][1] = 50;
    grid.gases[gas::O2][2] = 50;

    grid.gases[gas::O2][3] = 50;
    grid.gases[gas::O2][4] = 50;
    grid.gases[gas::O2][5] = 50;

    grid.gases[gas::O2][6] = 50;
    grid.gases[gas::O2][7] = 50;
    grid.gases[gas::O2][8] = 50;

    int ticks_counted = 0;
	while(true){
		std::cout << "\033[2J\033[?25l";
		auto now = std::chrono::steady_clock::now();

		double frame_dt = std::chrono::duration<double>(now - last_time).count();
		last_time = now;

		frame_dt = std::clamp(frame_dt, 0.0, 0.3001); //IEE-754 memes
		accumulated += frame_dt;
		while(accumulated >= ATMOS_TICK){
			tick(grid);
            for(int i = 0; i < grid.size(); i++){
                std::cout << grid.gases[O2][i] << "/" << grid.temp[i] << "/" << grid.pressure[i] << " ";
                if((i + 1) % 3 == 0){
                    std::cout << std::endl;
                }
                if(grid.gases[O2][i] < 0){
                    std::cout << i << std::endl;
                }
            }
            if(ticks_counted == 10){
                //grid.gases[gas::O2][0] += 50;
                grid.temp[0] += 1500;
                grid.gases[gas::O2][8] -= 50;
            }
			std::cout << std::endl;
			accumulated -= ATMOS_TICK;
            ticks_counted += 1;
		}
		
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}

	return 0;
}

void render_grid_console(const atmos_grid& grid, float max_gas) {
    // 9-step ASCII density ramp from low ('.') to dense ('@')
    static constexpr std::string_view RAMP = ".:-=+*#%@";

    std::string frame;
    frame.reserve(grid.height * (grid.depth * (grid.width * 2 + 3) + 1) + 64);

    // Move cursor to top-left (home) without clearing screen to prevent flicker
    frame += "\033[H";

    // Slice headers
    for (int z = 0; z < grid.depth; ++z) {
        char header[32];
        std::snprintf(header, sizeof(header), "z=%-3d", z);
        frame += header;
        int pad = grid.width * 2 - 5;
        if (pad > 0) frame.append(pad, ' ');
        if (z < grid.depth - 1) frame += " | ";
    }
    frame += '\n';

    // Render all Z-slices side-by-side, row by row
    for (int y = 0; y < grid.height; ++y) {
        for (int z = 0; z < grid.depth; ++z) {
            for (int x = 0; x < grid.width; ++x) {
                int idx = grid.index(x, y, z);

                if (grid.solid[idx] == 1) {
                    frame += "[]"; // Solid wall
                } else {
                    float total_gas = 0.0f;
                    for (const auto& gas : grid.gases) {
                        total_gas += gas[idx];
                    }

                    float norm = std::clamp(total_gas / max_gas, 0.0f, 1.0f);
                    size_t ramp_idx = static_cast<size_t>(norm * (RAMP.size() - 1));
                    char ch = RAMP[ramp_idx];

                    // Double character keeps grid cells roughly square in terminal fonts
                    frame += ch;
                    frame += ch;
                }
            }
            if (z < grid.depth - 1) {
                frame += " | ";
            }
        }
        frame += '\n';
    }

    std::cout << frame << std::flush;
}
