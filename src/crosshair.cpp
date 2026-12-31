#include "crosshair.hpp"

Crosshair::Crosshair()
{
    // Crosshair dimensions in normalized device coordinates.
    // NDC ranges from -1.0 to 1.0.
    const float vertices[] = {
        // Horizontal line
        -0.015f,  0.0f,
         0.015f,  0.0f,

        // Vertical line
         0.0f, -0.025f,
         0.0f,  0.025f
    };

    // Create and bind VAO
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // Create and bind VBO
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    // Configure vertex attribute 0
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    // Unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    shader = new Shader(
        "shaders/crosshair.vs",
        "shaders/crosshair.fs"
    );
}

Crosshair::~Crosshair()
{
    delete shader;

    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Crosshair::draw()
{
    // Draw UI over the 3D scene
    glDisable(GL_DEPTH_TEST);

    shader->bind();

    glBindVertexArray(VAO);

    glDrawArrays(GL_LINES, 0, 4);

    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
}
