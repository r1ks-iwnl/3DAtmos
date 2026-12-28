#pragma once

#include <string>

class shader{
    private:
        unsigned int program;
        unsigned int vert;
        unsigned int frag;

        std::string fragPath;
        std::string vertPath;

    public:
        shader(std::string vertPath, std::string fragPath);

        void use();

        void setUniform(std::string name, float value) const;
        void setUniform(std::string name, bool value) const;
        void setUniform(std::string name, int value) const;
};