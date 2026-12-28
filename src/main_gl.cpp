#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <chrono>
#include <algorithm>
#include <string>

#include "slice_render/slice_renderer.hpp"
#include "atmos_sim_core/atmos_grid.hpp"
#include "util/frame_clock.hpp"

constexpr double ATMOS_TICK = 0.01;

void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);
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

    atmos_grid sim(100, 100, 1, ATMOS_TICK);
    slice_renderer renderer = slice_renderer(sim.width, sim.height);
    frame_clock clock(ATMOS_TICK, 0.05);
    
    sim.gases[gas::O2][2500] = 2500;
    sim.gases[gas::N2][0] = 2000;

    bool updated = true;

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
            std::string title = "3DAtmos | FPS: " + std::to_string(*fps);
            glfwSetWindowTitle(window, title.c_str());
        }
    }

    glfwTerminate();

    return 0;
}
