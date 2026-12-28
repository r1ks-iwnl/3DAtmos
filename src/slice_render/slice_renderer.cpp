#include "../shader/shader.hpp"
#include "slice_renderer.hpp"

slice_renderer::slice_renderer(int width, int height){
    this->width = width;
    this->height = height;

    rgb_buffer.resize(width * height * 3);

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

void slice_renderer::draw(){
    glBindVertexArray(vao);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void slice_renderer::update(const atmos_grid& sim){
    std::fill(rgb_buffer.begin(), rgb_buffer.end(), 0.0f);

    for(int gas = 0; gas < gas::COUNT; gas++){
        for(int idx = 0; idx < sim.gases[0].size(); idx++){
            float total_mols = sim.total_mols(idx);
            if(total_mols <= 1e-6f) continue;

            float amount = sim.gases[gas][idx];
            float r = amount * color_table[gas][0] / total_mols;
            float g = amount * color_table[gas][1] / total_mols;
            float b = amount * color_table[gas][2] / total_mols;

            rgb_buffer[idx * 3 + 0] += r;
            rgb_buffer[idx * 3 + 1] += g;
            rgb_buffer[idx * 3 + 2] += b;
        }
    }

    for(int idx = 0; idx < sim.gases[0].size(); idx++){
        float total_mols = sim.total_mols(idx);
        float r = rgb_buffer[idx * 3 + 0];
        float g = rgb_buffer[idx * 3 + 1];
        float b = rgb_buffer[idx * 3 + 2];

        float falloff = 0.5f;
        float blend_factor = 1.0f - std::exp(-total_mols * falloff);

        r = 0.4f * (1.0f - blend_factor) + r * blend_factor;
        g = 0.4f * (1.0f - blend_factor) + g * blend_factor;
        b = 0.4f * (1.0f - blend_factor) + b * blend_factor;

        if(sim.vacuum[idx] == 1){
            r = 0.0f; g = 0.0f; b = 0.0f;
        }
        if(sim.solid[idx] == 1){
            r = 0.1f; g = 0.1f; b = 0.1f;
        }
        rgb_buffer[idx * 3 + 0] = r;
        rgb_buffer[idx * 3 + 1] = g;
        rgb_buffer[idx * 3 + 2] = b;
    }

    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_FLOAT, rgb_buffer.data());
}
