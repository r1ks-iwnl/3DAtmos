#include <vector>

struct atmos_grid{
    int width = 0;
    int height = 0;
    int depth = 0;
    
    //double-buffered so we move only one step at a time
    std::vector<float> oxygen;
    std::vector<float> oxygen_next;

    ///Which cell are we in?
    int index(int x, int y, int z){
        return x + y * width + height * width * z;
    };

};


void tick(atmos_grid& grid){

};