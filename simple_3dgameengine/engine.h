#pragma once
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
// btw i structured it like this with the engine namespace so its easier to work with
// INFORMATION: after asking github copilot to make a stress test with the program it performed wonderfully you can see the results below

/* [INFO]: === LOS SANTOS BENCHMARK STRESS TEST ===
[WARN]: Lost a wanted star! Evading LSPD...
[WARN]: Lost a wanted star! Evading LSPD...
[WARN]: Lost a wanted star! Evading LSPD...
[INFO]: === SIMULATION SUMMARY ===
[INFO]: X: 0 Y: 0 Z: 1499.92
[INFO]: 14.9999
[INFO]: 12
[INFO]: 0
[INFO]: 6950
[INFO]: === REAL-WORLD EXECUTION TIME (MILLISECONDS) ===
[INFO]: 7.0501 */

// why c++ why...

namespace engine
{
	inline float dt = 0.0166667f; // base set for 60fps

	// time

	namespace time
	{
		struct Timer
		{
			float duration = 1.0f;
			float elapsed = 0.0f;
			bool active = false;

			// user calls this ONCE when an event happens (e.g. button press, taking damage)
			void begin(float newDuration)
			{
				duration = newDuration;
				elapsed = 0.0f;
				active = true;
			}

			// put this in your main loop (does nothing unless active == true)
			void update()
			{
				if (!active) return;

				elapsed += dt;
				if (elapsed >= duration)
				{
					elapsed = duration;
					active = false;
				}
			}

			// checks whether the timer has finished
			bool isDone() const { return !active && elapsed >= duration; }
		};

		struct stopwatch
		{
			float elapsed = 0.0f;
			bool active = false;

			// user calls this ONCE for tracking time (e.g. time taken in a race)
			void activate(float newDuration)
			{
				elapsed = 0.0f;
				active = true;
			}
			// creates a new instance of the stopwatch
			float begin() { if (active) { return elapsed += dt; } }
			// checks wheather the stopwatch is active and running
			bool isRunning() const { return active; }
			// stops stopwatch and returns time elapsed (returns just in case)
			float end() { active = false; return elapsed; }
		};
	}
	// logger
	namespace log
	{
#ifndef NDEBUG
		// just debug colours for the text
		constexpr const char* WHITE = "\033[97m";
		constexpr const char* YELLOW = "\033[93m";
		constexpr const char* RED = "\033[31m";
		constexpr const char* RESET = "\033[0m";

#endif
		template<typename T>
		void simplelog(const T& value)
		{
#ifndef NDEBUG
			std::cout << value << std::endl;
#endif
		}

		template<typename T>
		void info(const T& value)
		{
#ifndef NDEBUG
			std::cout << WHITE << "[INFO]: " << value << RESET << "\n";
#endif
		}

		template<typename T>
		void printloc(T x, T y, T z)
		{
#ifndef NDEBUG
			std::cout << WHITE << "[INFO]: X: " << x << " Y: " << y << " Z: " << z << RESET << "\n";
#endif
		}

		template<typename T>
		void warn(const T& msg)
		{
#ifndef NDEBUG
			std::cout << YELLOW << "[WARN]: " << msg << RESET << std::endl; // use endl so if program crashes it's printed pre-crash
#endif
		}

		template<typename T>
		void error(const T& msg)
		{
#ifndef NDEBUG
			std::cout << RED << "[ERROR]: " << msg << RESET << std::endl; // use endl so if program crashes it's printed pre-crash
#endif
		}
	}

	// math

	namespace math
	{
		// variables
		constexpr float PI = 3.14159265358979323846f;
		constexpr float TWO_PI = PI * 2.0f;
		constexpr float HALF_PI = PI * 0.5f;

		constexpr void setDt(float fps) { dt = 1.0f / fps; }
		constexpr float toRadians(float degrees) { return degrees * (PI / 180.0f); }
		constexpr float toDegrees(float radians) { return radians * (180.0f / PI); }
		constexpr float lerp(float a, float b, float t) { return a + (b - a) * t; }
		constexpr float clamp(float value, float min, float max)
		{
			if (value < min) { return min; }
			if (value > max) { return max; }
			return value;
		}
	}

}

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
		char* message = (char*)_malloca(length * sizeof(char));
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
	glm::vec3 pos = glm::vec3(0.0f, 0.0f, -3.0f);
	glm::vec3 scale = glm::vec3(1.0f, 1.0f, 1.0f);
	glm::vec4 color = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
	float angle = 0.0f;
	float speed = 450.0f;
	float rbwSpeed = 1.5f;
	bool rainbow = true;

	void UpdateRainbow(float dt)
	{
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
		transform = glm::translate(transform, pos);
		transform = glm::rotate(transform, glm::radians(angle), glm::vec3(0.5f, 1.0f, 1.0f));
		transform = glm::scale(transform, scale);

		int loc = glGetUniformLocation(shader, "u_Transform");
		glUniformMatrix4fv(loc, 1, GL_FALSE, &transform[0][0]);

		int colorLoc = glGetUniformLocation(shader, "u_Color");
		glUniform4f(colorLoc, color.r, color.g, color.b, color.a);

		glDrawArrays(GL_TRIANGLES, 0, 18);
	}
};

struct Camera
{
	float yaw = -90.0f;
	float pitch = 0.0f;
	float sensitivity = 0.1f;
	double lastX = 0.0;
	double lastY = 0.0;
	bool firstMouse = true;


	glm::vec3 camPos = glm::vec3(0.0f, 0.0f, 3.0f);
	glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f);
	glm::vec3 camUp = glm::vec3(0.0f, 1.0f, 0.0f);
	float camSpeed = 3.0f;

	void update(GLFWwindow* window, unsigned int shader, float dt)
	{
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) { camPos += camFront * camSpeed * dt; }
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) { camPos -= camFront * camSpeed * dt; }
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { camPos -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed * dt; }
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { camPos -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed * dt; }
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { camPos += glm::normalize(glm::cross(camFront, camUp)) * camSpeed * dt; }

		if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) { camPos.y += camSpeed * dt; }
		if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) { camPos.y -= camSpeed * dt; }

		if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			double xpos, ypos;
			glfwGetCursorPos(window, &xpos, &ypos);
			if (firstMouse)
			{
				lastX = xpos;
				lastY = ypos;
				firstMouse = false;
			}
			float xoffset = (float)(xpos - lastX) * sensitivity;
			float yoffset = (float)(lastY - ypos) * sensitivity;
			lastX = xpos;
			lastY = ypos;
			yaw += xoffset;
			pitch += yoffset;
			pitch = glm::clamp(pitch, -89.0f, 89.0f);
			glm::vec3 direction = glm::vec3(cos(glm::radians(yaw)) * cos(glm::radians(pitch)), sin(glm::radians(pitch)), sin(glm::radians(yaw)) * cos(glm::radians(pitch)));
			camFront = glm::normalize(direction);
		}
		else { glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); firstMouse = true; }

		glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
		glUniformMatrix4fv(glGetUniformLocation(shader, "u_View"), 1, GL_FALSE, &view[0][0]);
	}
};
