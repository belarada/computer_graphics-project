#include "utils/shader.hpp"

#include <glad/glad.h>
#include <fstream>
#include <iostream>
#include <sstream>

namespace rg{
Shader::Shader(const char *vertex_path, const char *fragment_path) {
    std::ifstream vertex_file(vertex_path);
    std::ifstream fragment_file(fragment_path);

    if(!vertex_file || !fragment_file) {
        std::cerr << "Failed to open shader files: " << vertex_path << ", " << fragment_path << "\n";
        return;
    }

    std::stringstream vertex_stream;
    std::stringstream fragment_stream;
    vertex_stream << vertex_file.rdbuf();
    fragment_stream << fragment_file.rdbuf();

    const std::string vertex_code = vertex_stream.str();
    const std::string fragment_code = fragment_stream.str();

    unsigned int vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_code.c_str());
    if(vertex_shader == 0) {
        return;
    }

    unsigned int fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_code.c_str());
    if(fragment_shader == 0) {
        glDeleteShader(vertex_shader);
        return;
    }

    id = glCreateProgram();
    glAttachShader(id, vertex_shader);
    glAttachShader(id, fragment_shader);
    glLinkProgram(id);

    int success;
    glGetProgramiv(id, GL_LINK_STATUS, &success);
    if(!success){
        char info_log[512];
        glGetProgramInfoLog(id, 512, nullptr, info_log);
        std::cerr << "Shader program linking failed:\n" << info_log << '\n';
        glDeleteProgram(id);
        id = 0;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
}

unsigned int Shader::compile_shader(unsigned int type, const char *source) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if(!success) {
        char info_log[512];
        glGetShaderInfoLog(shader, 512, nullptr, info_log);
        std::cerr << "Shader compilation failed:\n" << info_log << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void Shader::use() const {
    glUseProgram(id);
}

void Shader::set_vec2(const std::string &name, float x, float y) const {
    glUniform2f(glGetUniformLocation(id, name.c_str()), x, y);
}

void Shader::set_vec4(const std::string& name, float x, float y, float z, float w) const {
    glUniform4f(glGetUniformLocation(id, name.c_str()), x, y, z, w);
}

void Shader::set_int(const std::string &name, int value) const {
    glUniform1i(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::set_float(const std::string &name, float value) const {
    glUniform1f(glGetUniformLocation(id, name.c_str()), value);
}

void Shader::destroy() {
    glDeleteProgram(id);
    id = 0;
}
} // namespace rg