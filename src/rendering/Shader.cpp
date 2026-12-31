#include "rendering/Shader.hpp"

#include <glad/gl.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vortex2d {

Shader::Shader(Shader&& other) noexcept : program_(std::exchange(other.program_, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept
{
    if (this != &other) {
        destroy();
        program_ = std::exchange(other.program_, 0);
    }
    return *this;
}

Shader::~Shader()
{
    destroy();
}

void Shader::loadFromFiles(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
{
    const std::string vertexSource = readTextFile(vertexPath);
    const std::string fragmentSource = readTextFile(fragmentPath);

    const unsigned int vertexShader = compile(GL_VERTEX_SHADER, vertexSource, vertexPath);
    const unsigned int fragmentShader = compile(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);

    const unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        int length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length) + 1);
        glGetProgramInfoLog(program, length, nullptr, log.data());
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(program);
        throw std::runtime_error("Shader link failed: " + std::string(log.data()));
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    destroy();
    program_ = program;
}

void Shader::use() const
{
    glUseProgram(program_);
}

void Shader::setInt(const std::string& name, int value) const
{
    glUniform1i(uniformLocation(name), value);
}

void Shader::setFloat(const std::string& name, float value) const
{
    glUniform1f(uniformLocation(name), value);
}

void Shader::setVec2(const std::string& name, float x, float y) const
{
    glUniform2f(uniformLocation(name), x, y);
}

void Shader::setVec3(const std::string& name, float x, float y, float z) const
{
    glUniform3f(uniformLocation(name), x, y, z);
}

void Shader::setMat4(const std::string& name, const std::array<float, 16>& value) const
{
    glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, value.data());
}

void Shader::destroy() noexcept
{
    if (program_ != 0) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}

std::string Shader::readTextFile(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open shader file: " + path.string());
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

unsigned int Shader::compile(unsigned int shaderType, const std::string& source, const std::filesystem::path& path)
{
    const unsigned int shader = glCreateShader(shaderType);
    const char* sourcePtr = source.c_str();
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        int length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length) + 1);
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile failed for " + path.string() + ": " + std::string(log.data()));
    }

    return shader;
}

int Shader::uniformLocation(const std::string& name) const
{
    const int location = glGetUniformLocation(program_, name.c_str());
    if (location < 0) {
        throw std::runtime_error("Uniform not found in shader: " + name);
    }
    return location;
}

} // namespace vortex2d
