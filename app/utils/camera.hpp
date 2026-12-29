#pragma once

#include <glm/glm.hpp>

namespace rg {

class Camera {
public:
    // Position and orientation
    glm::vec3 position = glm::vec3(0.0f, 1.5f, 4.0f);
    glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    float yaw = -90.0f;
    float pitch = 0.0f;

    // Movement mode
    bool ground_mode = false;
    float height = 1.0f;

    // Camera operations
    glm::mat4 get_view_matrix() const;

    void process_mouse_movement(double x_pos, double y_pos);

    void toggle_ground_mode();

    glm::vec3 get_movement_front() const;
    glm::vec3 get_movement_right() const;

private:
    bool first_mouse = true;
    float last_x = 0.0f;
    float last_y = 0.0f;
};
 
} // namespace rg