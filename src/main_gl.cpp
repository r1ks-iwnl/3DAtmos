#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>

#include "slice_render/slice_renderer.hpp"
#include "atmos_sim_core/atmos_grid.hpp"
#include "util/frame_clock.hpp"

constexpr double ATMOS_TICK = 0.01;

struct app_state {
    slice_renderer* renderer;
    atmos_grid* sim;
    bool* updated;
    int last_fps;
};

void update_window_title(GLFWwindow* window, render_mode mode, int fps){
    std::string title = std::string("3DAtmos | Mode: ") + render_mode_name(mode)
                      + " | FPS: " + std::to_string(fps);
    glfwSetWindowTitle(window, title.c_str());
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods){
    if(action != GLFW_PRESS) return;

    auto* state = static_cast<app_state*>(glfwGetWindowUserPointer(window));
    if(!state) return;

    render_mode next_mode = state->renderer->get_mode();
    switch(key){
        case GLFW_KEY_1: next_mode = render_mode::gas; break;
        case GLFW_KEY_2: next_mode = render_mode::energy; break;
        case GLFW_KEY_3: next_mode = render_mode::pressure; break;
        case GLFW_KEY_4: next_mode = render_mode::temperature; break;

        case GLFW_KEY_Q: state->renderer->offset_z(-1, *state->sim);
        case GLFW_KEY_E: state->renderer->offset_z(1, *state->sim);
        default: return;
    }

    state->renderer->set_mode(next_mode);
    *state->updated = true;
    update_window_title(window, next_mode, state->last_fps);
}

void error_callback(int errorcode, const char* description){
    std::cout << errorcode << ": " << description << std::endl;
}

int main(){
    glfwSetErrorCallback(error_callback);
    
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    GLFWwindow* window = glfwCreateWindow(800, 600, "3DAtmos", NULL, NULL);
    if(window == NULL){
        std::cout << "GLFW: Failure to create window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, 800, 600);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    atmos_grid sim(10, 10, 4, ATMOS_TICK);
    slice_renderer renderer(sim.width, sim.height);
    frame_clock clock(ATMOS_TICK, 0.05);
    
    sim.gases[gas::O2][250] = 2500;
    sim.gases[gas::N2][0] = 2000;

    bool updated = true;
    app_state state{ &renderer, &sim, &updated, 0 };
    glfwSetWindowUserPointer(window, &state);
    glfwSetKeyCallback(window, key_callback);
    update_window_title(window, renderer.get_mode(), state.last_fps);

    while(!glfwWindowShouldClose(window)){
        glClear(GL_COLOR_BUFFER_BIT); 

        if(updated){
            renderer.update(sim);
        }

        updated = false;

        renderer.draw();
        
        glfwSwapBuffers(window);
        glfwPollEvents();

        int ticks = clock.tick();

		while(ticks){
            tick(sim);
            updated = true;
			ticks--;
		}

        if(auto fps = clock.fps()){
            state.last_fps = *fps;
            update_window_title(window, renderer.get_mode(), state.last_fps);
        }
    }

    glfwTerminate();

    return 0;
}
