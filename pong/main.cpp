#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#include "engine.h"

struct ShaderProgramSource
{
    std::string VertexSource;
    std::string FragmentSorce;
};

static ShaderProgramSource ParseShader(const std::string& filepath)
{
    std::ifstream stream(filepath);
    if (!stream.is_open()) { std::cout << "ERROR: Failed to open file at: " << filepath << std::endl; }

    enum class ShaderType
    {
        NONE = -1, VERTEX = 0, FRAGMENT = 1
    };

    std::string line;
    std::stringstream ss[2];
    ShaderType type = ShaderType::NONE;

    while (getline(stream, line))
    {
        if (line.find("#shader") != std::string::npos)
        {
            if (line.find("vertex") != std::string::npos)
                type = ShaderType::VERTEX;
            else if (line.find("fragment") != std::string::npos)
                type = ShaderType::FRAGMENT;
        }
        else if (type != ShaderType::NONE)
        {
            ss[(int)type] << line << "\n";
        }
    }

    return { ss[0].str(), ss[1].str() };
}

static unsigned int CompileShader(unsigned int type, const std::string& source)
{
    unsigned int id = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);

    int result;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    if (result == GL_FALSE)
    {
        int length;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
        char* message = (char*)alloca(length * sizeof(char));
        glGetShaderInfoLog(id, length, &length, message);
        std::cout << "Failed to Compile " << (type == GL_VERTEX_SHADER ? "vertex" : "fragment") << " Shader!" << std::endl;
        engine::log::error(message);
        glDeleteShader(id);
        return 0;
    }

    return id;
}

static unsigned int CreateShader(const std::string& vertexShader, const std::string& fragmentShader)
{
    unsigned int program = glCreateProgram();
    unsigned int vs = CompileShader(GL_VERTEX_SHADER, vertexShader);
    unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glValidateProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

struct Square
{
    glm::vec2 pos = glm::vec2(0.0f, 0.0f);
    glm::vec2 scale = glm::vec2(50.0f, 50.0f);
    glm::vec4 color = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    float angle = 0.0f;
    float speed = 450.0f;
    float rbwSpeed = 1.5f;
    bool rainbow = false;

    void UpdateRainbow(float dt)
    {
        if (!rainbow) return;

        float colorSpeed = rbwSpeed * dt;
        if (color.r > 0.0f && color.b <= 0.0f) {
            color.r -= colorSpeed;
            color.g += colorSpeed;
        }
        else if (color.g > 0.0f && color.r <= 0.0f) {
            color.g -= colorSpeed;
            color.b += colorSpeed;
        }
        else if (color.b > 0.0f && color.g <= 0.0f) {
            color.b -= colorSpeed;
            color.r += colorSpeed;
        }
    }

    void Draw(unsigned int shader) const
    {
        glm::mat4 transform = glm::mat4(1.0f);
        transform = glm::translate(transform, glm::vec3(pos, 0.0f));
        transform = glm::rotate(transform, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
        transform = glm::scale(transform, glm::vec3(scale, 1.0f));

        int loc = glGetUniformLocation(shader, "u_Transform");
        glUniformMatrix4fv(loc, 1, GL_FALSE, &transform[0][0]);

        int colorLoc = glGetUniformLocation(shader, "u_Color");
        glUniform4f(colorLoc, color.r, color.g, color.b, color.a);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
};

bool CheckCollision(const Square& a, const Square& b)
{
    bool overlapX = std::abs(a.pos.x - b.pos.x) < (a.scale.x * 0.5f + b.scale.x * 0.5f);
    bool overlapY = std::abs(a.pos.y - b.pos.y) < (a.scale.y * 0.5f + b.scale.y * 0.5f);
    return overlapX && overlapY;
}

int main(void)
{
    const float SCREEN_WIDTH = 800.0f;
    const float SCREEN_HEIGHT = 600.0f;

    if (!glfwInit())
        return -1;

    GLFWwindow* window = glfwCreateWindow((int)SCREEN_WIDTH, (int)SCREEN_HEIGHT, "VIEWPORT", NULL, NULL);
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

    float positions[12] =
    {
        -0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f, -0.5f,

         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f
    };

    unsigned int vertexBuffer;
    glGenBuffers(1, &vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, 12 * sizeof(float), positions, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);

    ShaderProgramSource source = ParseShader("res/shaders/basic.shader");
    unsigned int shader = CreateShader(source.VertexSource, source.FragmentSorce);
    glUseProgram(shader);

    glm::mat4 projection = glm::ortho(0.0f, SCREEN_WIDTH, 0.0f, SCREEN_HEIGHT, -1.0f, 1.0f);
    int projLoc = glGetUniformLocation(shader, "u_Projection");
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);

    Square player;
    player.pos = glm::vec2(50.0f, SCREEN_HEIGHT / 2.0f);
    player.scale = glm::vec2(20.0f, 120.0f);
    player.rainbow = true;

    Square ball;
    ball.pos = glm::vec2(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f);
    ball.scale = glm::vec2(20.0f, 20.0f);
    ball.rainbow = true;
    ball.rbwSpeed = 2.5f;

    Square enemy;
    enemy.pos = glm::vec2(750.0f, SCREEN_HEIGHT / 2.0f);
    enemy.scale = glm::vec2(20.0f, 120.0f);
    enemy.rainbow = true;

    glm::vec2 ballVel(-350.0f, 220.0f);
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {

        float currentFrame = (float)glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        glClear(GL_COLOR_BUFFER_BIT);

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        {
            player.pos.y += player.speed * deltaTime;
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        {
            player.pos.y -= player.speed * deltaTime;
        }

        enemy.pos.y = ball.pos.y;

        float halfHeight = player.scale.y * 0.5f;
        player.pos.y = glm::clamp(player.pos.y, halfHeight, SCREEN_HEIGHT - halfHeight);
        enemy.pos.y = glm::clamp(enemy.pos.y, halfHeight, SCREEN_HEIGHT - halfHeight);

        ball.pos += ballVel * deltaTime;


        if (ball.pos.y + 10.0f >= SCREEN_HEIGHT || ball.pos.y - 10.0f <= 0.0f)
        {
            ballVel.y = -ballVel.y;
        }
        if (CheckCollision(ball, player) && ballVel.x < 0.0f)
        {
            ballVel.x = -ballVel.x;
        }

        if (CheckCollision(ball, enemy) && ballVel.x > 0.0f)
        {
            ballVel.x = -ballVel.x;
        }

        if (ball.pos.x - 10.0f <= 0.0f || ball.pos.x + 10.0f >= SCREEN_WIDTH)
        {
            ball.pos = glm::vec2(SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f);
            ballVel = glm::vec2(-350.0f, 220.0f);
        }


        player.UpdateRainbow(deltaTime);
        ball.UpdateRainbow(deltaTime);
        enemy.UpdateRainbow(deltaTime);
        player.Draw(shader);
        ball.Draw(shader);
        enemy.Draw(shader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(shader);
    glfwTerminate();

    return 0;
}
