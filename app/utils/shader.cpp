#include "utils/shader.hpp"

#include <fstream>
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>

namespace rg {
Shader::Shader(const char *vertex_path, const char *fragment_path)
    : vertex_path(vertex_path)
    , fragment_path(fragment_path) {
    reload();

    std::error_code error;

    vertex_modified = std::filesystem::last_write_time(vertex_path, error);

    if (error) {
        vertex_modified = {};
        error.clear();
    }

    fragment_modified = std::filesystem::last_write_time(fragment_path, error);

    if (error) {
        fragment_modified = {};
    }
}

bool Shader::reload() {
    // reload shader source files
    std::ifstream vertex_file(vertex_path);
    std::ifstream fragment_file(fragment_path);

    if (!vertex_file || !fragment_file) {
        std::cerr << "Failed to open shader files\n";
        return false;
    }

    std::stringstream vertex_stream;
    std::stringstream fragment_stream;

    vertex_stream << vertex_file.rdbuf();
    fragment_stream << fragment_file.rdbuf();

    const std::string vertex_code = vertex_stream.str();
    const std::string fragment_code = fragment_stream.str();

    // compile shaders
    unsigned int vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_code.c_str());
    if (vertex_shader == 0) {
        return false;
    }
    unsigned int fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_code.c_str());
    if (fragment_shader == 0) {
        glDeleteShader(vertex_shader);
        return false;
    }

    unsigned int new_program = glCreateProgram();
    glAttachShader(new_program, vertex_shader);
    glAttachShader(new_program, fragment_shader);
    glLinkProgram(new_program);

    int success;
    glGetProgramiv(new_program, GL_LINK_STATUS, &success);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    if (!success) {
        char info_log[512];

        glGetProgramInfoLog(new_program, 512, nullptr, info_log);
        std::cerr << "Shader program linking failed: \n"
                  << info_log << '\n';
        glDeleteProgram(new_program);
        return false;
    }
    // replace the old program only after successful linking
    unsigned int old_program = id;
    id = new_program;
    if (old_program != 0) {
        glDeleteProgram(old_program);
    }

    std::cout << "Shader program loaded successfully\n";

    return true;
}

void Shader::check_for_changes() {
    std::error_code error;
    auto current_vertex_time = std::filesystem::last_write_time(vertex_path, error);
    if (error) {
        return;
    }
    auto current_fragment_time = std::filesystem::last_write_time(fragment_path, error);
    if (error) {
        return;
    }

    if (current_vertex_time != vertex_modified || current_fragment_time != fragment_modified) {
        vertex_modified = current_vertex_time;
        fragment_modified = current_fragment_time;

        reload();
    }
}

unsigned int Shader::compile_shader(unsigned int type, const char *source) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char info_log[512];
        glGetShaderInfoLog(shader, 512, nullptr, info_log);
        std::cerr << "Shader compilation failed:\n"
                  << info_log << '\n';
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

void Shader::set_vec4(const std::string &name, float x, float y, float z, float w) const {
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

void Shader::set_mat4(const std::string &name, const glm::mat4 &matrix) const {
    glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(matrix));
}
}// namespace rg