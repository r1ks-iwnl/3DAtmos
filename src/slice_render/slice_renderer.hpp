#pragma once

#include <array>
#include <vector>
#include <glad/glad.h>
#include "../shader/shader.hpp"
#include "../atmos_sim_core/atmos_grid.hpp"

enum class render_mode {
    gas,
    energy,
    pressure,
    temperature
};

const char* render_mode_name(render_mode mode);

class slice_renderer {
        std::vector<shader> shaders;
        GLuint vao;
        GLuint vbo;
        GLuint ebo;
        GLuint tex;

        int width = 800;
        int height = 600;

        int z_level = 1;

        render_mode mode = render_mode::gas;

        /// What color do we display for the cell, each cell owns 3 floats
        std::vector<float> rgb_buffer;
        /// Color corresponding to a gas
        std::array<std::array<float, 3>, gas::COUNT> color_table = {{
            {0.0f, 0.0f, 1.0f},     //O2 Blue
            {1.0f, 0.65f, 0.0f}     //N2 Orange
        }};

        void fill_gas_colors(const atmos_grid& sim);
        void fill_scalar_heatmap(const atmos_grid& sim, const std::vector<float>& field, float max_val, bool log_scale);

    public:
        slice_renderer(int width, int height);
        ~slice_renderer();

        void set_mode(render_mode new_mode);
        render_mode get_mode() const;

        void update(const atmos_grid& sim);
        void draw();

        void offset_z(int z, const atmos_grid& sim);

        slice_renderer(const slice_renderer&) = delete;
        slice_renderer& operator=(const slice_renderer&) = delete;
};
