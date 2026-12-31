#pragma once

#include "shader.hpp"

class Crosshair
{
public:
    Crosshair();
    ~Crosshair();

    void draw();

private:
    GLuint VAO = 0;
    GLuint VBO = 0;

    Shader* shader = nullptr;
};
