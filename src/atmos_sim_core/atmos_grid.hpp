#pragma once

#include <cstdint>
#include <vector>

struct atmos_grid{
	int width = 0;
	int height = 0;
	int depth = 0;
	
	//double-buffered so we move only one step at a time
	std::vector<float> oxygen;
	std::vector<float> oxygen_next;
	
	std::vector<uint8_t> solid; //vector<bool> sucks apparently
	
	atmos_grid(int w, int h, int d) :
		width(w), height(h), depth(d), 
		oxygen(w*d*h, 0.0f), oxygen_next(w*d*h, 0.0f),
		solid(w*d*h, 0) {}

	//apparently operator= gets deleted if this is just a regular const
	static constexpr float DIFFUSION_RATE = 0.1f;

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
	coords_struct coords(int index) const;

	bool in_bounds(int x, int y, int z) const{
		if(x >= 0 && x < width && y >= 0 && y < height && z >= 0 && z < depth){
			return true;
		}
		return false;
	}

};

void diffusion(atmos_grid& grid);

void tick(atmos_grid& grid);
