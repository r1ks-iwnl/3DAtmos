#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <array>

enum gas { O2, N2, COUNT };

constexpr float TILE_SIZE = 1.0f;
constexpr float T20C = 293.15f; //K
constexpr float R_GAS = 8.3144f; //Molar gas constant

// J/(mol * K); Molar heat capacity C_{v,m}, constant volume
constexpr float HEAT_CAP[gas::COUNT] = {
	21.0f, //O2
	20.8f,  //N2
};

// g/mol
constexpr float MOLAR_MASS[gas::COUNT] = {
	31.998f, //O2
	28.0134f, //N2
};

// K
constexpr float SUTHERLAND[gas::COUNT] = {
	139.0f, //O2
	107.0f, //N2
};

// W/m*k; at 293.15K & 1atm
constexpr float CONDUCTIVITY[gas::COUNT] = {
	0.0260f, //O2
	0.0255f, //N2
};

constexpr float BASE_DIFFUSION_RATE = 0.03f;
constexpr float LIGHTEST_MOLAR_MASS = *std::min_element(MOLAR_MASS, MOLAR_MASS + gas::COUNT);

// Based on Graham's Law
inline const std::array<float, gas::COUNT> DIFFUSION_RATE = [](){
	std::array<float, gas::COUNT> rates;
	
	for(int i = 0; i < gas::COUNT; i++){
		rates[i] = BASE_DIFFUSION_RATE * std::sqrt(LIGHTEST_MOLAR_MASS / MOLAR_MASS[i]);
	}
	return rates;
}();

inline const float HIGHEST_DIFFUSION_RATE = *std::max_element(DIFFUSION_RATE.begin(), DIFFUSION_RATE.end());


struct atmos_grid{
	int width = 0;
	int height = 0;
	int depth = 0;
	double tickrate = 0.0;
	
	//double-buffered so we move only one step at a time
	std::array<std::vector<float>, gas::COUNT> gases;
	std::array<std::vector<float>, gas::COUNT> gases_next;
	
	std::vector<float> energy;
	std::vector<float> energy_next;
	
	std::vector<uint8_t> solid; //vector<bool> sucks apparently
	std::vector<uint8_t> vacuum;

	std::vector<float> temp;
	std::vector<float> temp_next;
	std::vector<float> pressure;
	
	atmos_grid();
	atmos_grid(int w, int h, int d, double t) : width(w), height(h), depth(d), tickrate(t),
		energy(size(), 0.0f), energy_next(size(), 0.0f),
		solid(size(), 0), vacuum(size(), 0),
		temp(size(), T20C), temp_next(size(), T20C), 
		pressure(size(), 0.0f) 
	{
		for(auto& gas : gases){
			gas.resize(size(), 0.0f);
		}
		for(auto& gas : gases_next){
			gas.resize(size(), 0.0f);
		}
	}

	//apparently operator= gets deleted if this is just a regular const
	static constexpr float FLOW_RATE = 0.12f;

	//How many mols are on this cell?
	float total_mols(int index) const{
		float total = 0.0f;
		for(auto& gas : gases){
			total += gas[index];
		}
		return total;
	}
	///Which cell are we in?
	int index(int x, int y, int z) const{
		return x + y * width + height * width * z;
	}

	///How many cells we have.
	int size() const{
		return width * height * depth;
	}

	struct coords_struct{
		int x; int y; int z;
	};

	///What are the coordinates of our cell?
	coords_struct coords(int index) const{
		int slice = width * height;
		int z = index / slice;
		int rem = index % slice;
		int y = rem / width;
		int x = rem % width;
		return {x, y, z};
	}

	///Are we still inside the grid?
	bool in_bounds(int x, int y, int z) const{
		if(x >= 0 && x < width && y >= 0 && y < height && z >= 0 && z < depth){
			return true;
		}
		return false;
	}

	///Heat capacity of this cell
	float cell_heatcap(int index, const std::array<std::vector<float>, gas::COUNT>& our_gases) const{
		float heatcap = 0.0f;
		for(int our_gas = 0; our_gas < gas::COUNT; our_gas++){
			heatcap += our_gases[our_gas][index] * HEAT_CAP[our_gas];
		}
		return heatcap;
	}
	
	///Heat capacity of this cell
	float cell_heatcap(int index) const{
		return cell_heatcap(index, gases);
	}

	///Indexes on this z level
	std::vector<int> cells_on_z(int z) const{
    	std::vector<int> cells;
		cells.reserve(width * height);
    	for(int y = 0; y < height; y++){
    	    for(int x = 0; x < width; x++){
    	        cells.push_back(index(x, y, z));
    	    }
    	}
		return cells;
	}
};

void diffusion(atmos_grid& grid);
void conduct_heat(atmos_grid& grid);
void tick(atmos_grid& grid);
