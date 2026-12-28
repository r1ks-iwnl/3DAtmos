#pragma once

#include <glad/glad.h>
#include <vector>
#include "../shader/shader.hpp"
#include "../atmos_sim_core/atmos_grid.hpp"

class slice_renderer {
        std::vector<shader> shaders;
        GLuint vao;
        GLuint vbo;
        GLuint ebo;
        GLuint tex;

        int width;
        int height;

        /// What color do we display for the cell, each cell owns 3 floats
        std::vector<float> rgb_buffer;
        /// Color corresponding to a gas
        std::array<std::array<float, 3>, gas::COUNT> color_table = {{
            {0.0f, 0.0f, 1.0f},     //O2
            {1.0f, 0.65f, 0.0f}    //N2
        }};

    public:
        slice_renderer(int width, int height);

        void update(const atmos_grid& sim);
        void draw();

        slice_renderer(const slice_renderer&) = delete;
        slice_renderer& operator=(const slice_renderer&) = delete;
};
