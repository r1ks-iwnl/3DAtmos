#include <fstream>
#include <iostream>
#include <sstream>
#include <glad/glad.h>
#include "shader.hpp"

shader::shader(std::string vertPath, std::string fragPath){
    this->vertPath = vertPath;
    this->fragPath = fragPath;

    std::ifstream vertIn;
    std::ifstream fragIn;
    std::string vertSrc;
    std::string fragSrc;

    vertIn.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fragIn.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    
    try{
        vertIn.open(vertPath);
        fragIn.open(fragPath);
        std::stringstream vertBuf, fragBuf;
        
        vertBuf << vertIn.rdbuf();
        fragBuf << fragIn.rdbuf();

        vertIn.close();
        fragIn.close();

        vertSrc = vertBuf.str();
        fragSrc = fragBuf.str();
    }
    catch(std::ifstream::failure e){
        std::cout << "Shader initialization failure: " << e.what() <<std::endl;
    }

    const char* vertCode = vertSrc.c_str();
    const char* fragCode = fragSrc.c_str();

    vert = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert, 1, &vertCode, NULL);
    glCompileShader(vert);

    int success;
    char infoLog[512];
    glGetShaderiv(vert, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        glGetShaderInfoLog(vert, 512, NULL, infoLog);
        std::cout << "Vertex shader compilation failed\n" << infoLog << std::endl;
    };

    frag = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag, 1, &fragCode, NULL);
    glCompileShader(frag);

    glGetShaderiv(frag, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        glGetShaderInfoLog(frag, 512, NULL, infoLog);
        std::cout << "Fragment shader compilation failed\n" << infoLog << std::endl;
    };

    program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);
}

void shader::use(){
    glUseProgram(program);
}

void shader::setUniform(std::string name, bool value) const{
    glUniform1i(glGetUniformLocation(program, name.c_str()), (int)value);
}

void shader::setUniform(std::string name, int value) const{
    glUniform1i(glGetUniformLocation(program, name.c_str()), value);
}

void shader::setUniform(std::string name, float value) const{
    glUniform1f(glGetUniformLocation(program, name.c_str()), value);
}
