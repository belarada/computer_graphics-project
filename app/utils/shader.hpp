#pragma once

#include <filesystem>
#include <glm/glm.hpp>
#include <string>

namespace rg {
class Shader {
public:
    unsigned int id = 0;

    Shader(const char *vertex_path, const char *fragment_path);

    void use() const;
    void set_vec2(const std::string &name, float x, float y) const;
    void set_vec4(const std::string &name, float x, float y, float z, float w) const;
    void set_int(const std::string &name, int value) const;
    void set_float(const std::string &name, float value) const;
    void check_for_changes();
    void destroy();
    void set_mat4(const std::string &name, const glm::mat4 &matrix) const;

private:
    std::string vertex_path;
    std::string fragment_path;

    std::filesystem::file_time_type vertex_modified{};
    std::filesystem::file_time_type fragment_modified{};

    bool reload();
    unsigned int compile_shader(unsigned int type, const char *source);
};
}// namespace rg