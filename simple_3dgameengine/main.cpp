#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include "engine.h"

int main(void)
{
    const float SCREEN_WIDTH = 2560.0f;
    const float SCREEN_HEIGHT = 1440.0f;

    if (!glfwInit())
        return -1;


    GLFWmonitor* mon = glfwGetPrimaryMonitor();
    const GLFWvidmode* vm = glfwGetVideoMode(mon);
    glfwWindowHint(GLFW_REFRESH_RATE, vm->refreshRate);
    GLFWwindow* window = glfwCreateWindow(vm->width, vm->height, "VIEWPORT", mon, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (glewInit() != GLEW_OK)
    {
        std::cout << "error has occured, error: glew could not init" << std::endl;
        return -1;
    }

    std::cout << glGetString(GL_VERSION) << std::endl;

    glEnable(GL_DEPTH_TEST);

    float cubePositions[] =
    {
         0.0000f,  0.5000f,  0.0000f,
        -0.5000f, -0.5000f,  0.5000f,
         0.5000f, -0.5000f,  0.5000f,
         0.0000f,  0.5000f,  0.0000f,
         0.5000f, -0.5000f,  0.5000f,
         0.5000f, -0.5000f, -0.5000f,
         0.0000f,  0.5000f,  0.0000f,
         0.5000f, -0.5000f, -0.5000f,
        -0.5000f, -0.5000f, -0.5000f,
         0.0000f,  0.5000f,  0.0000f,
        -0.5000f, -0.5000f, -0.5000f,
        -0.5000f, -0.5000f,  0.5000f,
        -0.5000f, -0.5000f,  0.5000f,
        -0.5000f, -0.5000f, -0.5000f,
         0.5000f, -0.5000f, -0.5000f,
        -0.5000f, -0.5000f,  0.5000f,
         0.5000f, -0.5000f, -0.5000f,
         0.5000f, -0.5000f,  0.5000f
    };

    unsigned int vertexBuffer;
    glGenBuffers(1, &vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubePositions), cubePositions, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), 0);

    ShaderProgramSource source = ParseShader("res/shaders/basic.shader");
    unsigned int shader = CreateShader(source.VertexSource, source.FragmentSorce);
    glUseProgram(shader);

    glm::mat4 projection = glm::perspective(glm::radians(45.0f), SCREEN_WIDTH / SCREEN_HEIGHT, 0.1f, 100.0f);
    glUniformMatrix4fv(glGetUniformLocation(shader, "u_Projection"), 1, GL_FALSE, &projection[0][0]);

    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    Square cube;
    Camera camera;

    float lastFrame = 0.0f; // for deltaTime



    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        float deltaTime = glm::min(currentFrame - lastFrame, 0.05f);
        lastFrame = currentFrame;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader);
        camera.update(window, shader, deltaTime);

        cube.Draw(shader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &vertexBuffer);
    glDeleteProgram(shader);
    glfwTerminate();

    return 0;
}
