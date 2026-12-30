#include <algorithm>
#include <cmath>
#include "../shader/shader.hpp"
#include "slice_renderer.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {
std::array<float, 3> heatmap_color(float normalized_value) {
    normalized_value = std::clamp(normalized_value, 0.0f, 1.0f);
    constexpr std::array<std::array<float, 3>, 5> stops = {{
        {0.05f, 0.05f, 0.25f}, //blue
        {0.0f,  0.65f, 0.85f}, //cyan
        {0.1f,  0.85f, 0.25f}, //green
        {0.95f, 0.9f,  0.1f},  //yellow
        {0.95f, 0.15f, 0.1f}   //red
    }};

    float stop_position = normalized_value * static_cast<float>(stops.size() - 1);
    std::size_t stop_index = static_cast<std::size_t>(stop_position);
    if (stop_index >= stops.size() - 1) {
        return stops.back();
    }

    float blend_factor = stop_position - static_cast<float>(stop_index);
    return {
        stops[stop_index][0] + (stops[stop_index + 1][0] - stops[stop_index][0]) * blend_factor,
        stops[stop_index][1] + (stops[stop_index + 1][1] - stops[stop_index][1]) * blend_factor,
        stops[stop_index][2] + (stops[stop_index + 1][2] - stops[stop_index][2]) * blend_factor
    };
}
}

const char* render_mode_name(render_mode mode) {
    switch (mode) {
        case render_mode::gas:         return "Gas";
        case render_mode::energy:      return "Energy";
        case render_mode::pressure:    return "Pressure";
        case render_mode::temperature: return "Temperature";
    }
    return "Unknown";
}

slice_renderer::slice_renderer(int width, int height){
    this->width = width;
    this->height = height;

    rgb_buffer.resize(static_cast<std::size_t>(width) * height * 3);

    float vertices[] = { //coords, texture coords
        -1.0f, -1.0f, 0.0f,     0.0f, 0.0f, //bl
        -1.0f, 1.0f, 0.0f,      0.0f, 1.0f, //tl
        1.0f, -1.0f, 0.0f,      1.0f, 0.0f, //br
        1.0f, 1.0f, 0.0f,       1.0f, 1.0f, //tr
    };

    unsigned indices[] = {
        0, 1, 2,
        1, 2, 3
    };

    shaders.emplace_back("src/shader/shaders/base.vert","src/shader/shaders/base.frag");
    shaders[0].use();
    shaders[0].setUniform("uSlice", 0);

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glGenTextures(1, &tex);
    glBindVertexArray(vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glBindTexture(GL_TEXTURE_2D, tex);
    
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, width, height, 0, GL_RGB, GL_FLOAT, nullptr);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

slice_renderer::~slice_renderer(){
    glDeleteTextures(1, &tex);
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void slice_renderer::set_mode(render_mode new_mode){
    mode = new_mode;
}

render_mode slice_renderer::get_mode() const{
    return mode;
}

void slice_renderer::draw(){
    shaders[0].use();
    glBindVertexArray(vao);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void slice_renderer::fill_gas_colors(const atmos_grid& sim){
    for(int idx : sim.cells_on_z(z_level)){
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;

        if(sim.solid[idx] == 1){
            r = 0.1f; g = 0.1f; b = 0.1f;
        } else if(sim.vacuum[idx] != 1){
            float total_mols = sim.total_mols(idx);
            if(total_mols > 1e-6f){
                for(int gas = 0; gas < gas::COUNT; gas++){
                    float frac = sim.gases[gas][idx] / total_mols;
                    r += frac * color_table[gas][0];
                    g += frac * color_table[gas][1];
                    b += frac * color_table[gas][2];
                }
            }

            float falloff = 0.5f;
            float blend_factor = 1.0f - std::exp(-total_mols * falloff);

            r = 0.4f * (1.0f - blend_factor) + r * blend_factor;
            g = 0.4f * (1.0f - blend_factor) + g * blend_factor;
            b = 0.4f * (1.0f - blend_factor) + b * blend_factor;
        }

        const auto c = sim.coords(idx);
        int texture_idx = c.y * width + c.x;
        rgb_buffer[texture_idx * 3 + 0] = r;
        rgb_buffer[texture_idx * 3 + 1] = g;
        rgb_buffer[texture_idx * 3 + 2] = b;
    }
}

void slice_renderer::fill_scalar_heatmap(const atmos_grid& sim, const std::vector<float>& field, float max_val, bool log_scale){
    float denom = log_scale ? std::log1p(max_val) : max_val;

    for(int idx : sim.cells_on_z(z_level)){
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;

        if(sim.solid[idx] == 1){
            r = 0.1f; g = 0.1f; b = 0.1f;
        } else if(sim.vacuum[idx] != 1){
            float val = std::max(field[idx], 0.0f);

            if(val <= 1e-6f){
                r = 0.02f; g = 0.02f; b = 0.04f;
            } 
            else {
                float normalized_value = log_scale ? (std::log1p(val) / denom) : (val / denom);
                auto color = heatmap_color(normalized_value);
                r = color[0]; g = color[1]; b = color[2];
            }
        }

        const auto c = sim.coords(idx);
        int texture_idx = c.y * width + c.x;
        rgb_buffer[texture_idx * 3 + 0] = r;
        rgb_buffer[texture_idx * 3 + 1] = g;
        rgb_buffer[texture_idx * 3 + 2] = b;
    }
}

void slice_renderer::update(const atmos_grid& sim){
    switch (mode) {
        case render_mode::gas:
            fill_gas_colors(sim);
            break;
        case render_mode::energy:
            fill_scalar_heatmap(sim, sim.energy, 1e6f, true);
            break;
        case render_mode::pressure:
            fill_scalar_heatmap(sim, sim.pressure, 5e5f, true);
            break;
        case render_mode::temperature:
            fill_scalar_heatmap(sim, sim.temp, 600.0f, false);
            break;
    }

    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_FLOAT, rgb_buffer.data());
}

void slice_renderer::offset_z(int offset, const atmos_grid& sim){
    z_level = std::clamp(z_level + offset, 0, sim.depth - 1);
}
