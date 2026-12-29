#include "camera.hpp"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace rg {
// Calculate the view matrix
glm::mat4 Camera::get_view_matrix() const {
    return glm::lookAt(position, position + front, up);
}

// Update the camera direction using mouse movement
void Camera::process_mouse_movement(double x_pos, double y_pos) {
    if (first_mouse) {
        last_x = static_cast<float>(x_pos);
        last_y = static_cast<float>(y_pos);
        first_mouse = false;
        return;
    }
    float x_offset = static_cast<float>(x_pos) - last_x;
    float y_offset = last_y - static_cast<float>(y_pos);

    last_x = static_cast<float>(x_pos);
    last_y = static_cast<float>(y_pos);

    const float sensitivity = 0.1f;

    x_offset *= sensitivity;
    y_offset *= sensitivity;

    yaw += x_offset;
    pitch += y_offset;

    if (pitch > 89.0f) {
        pitch = 89.0f;
    }

    if (pitch < -89.0f) {
        pitch = -89.0f;
    }

    glm::vec3 direction;
    direction.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
    direction.y = std::sin(glm::radians(pitch));
    direction.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));

    front = glm::normalize(direction);
}

// Toggle between free movement and ground movement
void Camera::toggle_ground_mode() {
    ground_mode = !ground_mode;

    if (ground_mode) {
        position.y = height;
    }
}

// Direction for moving forward/backward
glm::vec3 Camera::get_movement_front() const {
    glm::vec3 movement_front = front;

    if (ground_mode) {
        movement_front.y = 0.0f;
        movement_front = glm::normalize(movement_front);
    }

    return movement_front;
}

// Direction for moving right/left
glm::vec3 Camera::get_movement_right() const {
    return glm::normalize(glm::cross(get_movement_front(), up));
}

} // namespace rg