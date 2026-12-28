// @formatter:off
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <limits>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "utils/shader.hpp"
#include "utils/texture.hpp"
// @formatter:on

namespace rg {

// Window settings
constexpr unsigned int SCR_WIDTH = 800;
constexpr unsigned int SCR_HEIGHT = 600;

// Cube settings
constexpr int CUBE_COUNT = 4;
constexpr float CAMERA_RADIUS = 0.15f;

const glm::vec3 cube_positions[CUBE_COUNT] = {
    glm::vec3(-1.0f, 0.0f, -1.0f),
    glm::vec3(1.0f, 0.0f, -1.0f),
    glm::vec3(-1.0f, 0.0f, 1.0f),
    glm::vec3(1.0f, 0.0f, 1.0f)
};

const float cube_sizes[CUBE_COUNT] = {0.55f, 0.75f, 0.45f, 0.65f};
const float cube_angles[CUBE_COUNT] = {0.0f, 25.0f, 45.0f, 65.0f};

// Application state
struct AppState {
    bool linear_filtering = true;
    bool filtering_changed = true;

    // Camera
    glm::vec3 camera_position = glm::vec3(0.0f, 1.5f, 4.0f);
    glm::vec3 camera_front = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 camera_up = glm::vec3(0.0f, 1.0f, 0.0f);

    float yaw = -90.0f;
    float pitch = 0.0f;

    float last_x = SCR_WIDTH / 2.0f;
    float last_y = SCR_HEIGHT / 2.0f;

    bool first_mouse = true;

    // Camera ground lock
    bool ground_mode = false;
    float camera_height = 1.0f;

    // Red cubes
    bool cube_is_red[CUBE_COUNT] = {false};
};

// Function declarations
void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void process_input(GLFWwindow *window, AppState &app_state, float delta_time);
void mouse_callback(GLFWwindow *window, double x_pos, double y_pos);
bool collides_with_cube(const glm::vec3 &camera_position, const glm::vec3 &cube_position, float cube_size, float cube_angle);
bool collides_with_any_cube(const glm::vec3 &camera_position);
glm::mat4 get_cube_model(int index);
bool ray_intersects_cube(const glm::vec3 &ray_origin, const glm::vec3 &ray_direction, const glm::mat4 &model, float &distance);
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);

} // namespace rg

int main() {
    using namespace rg;

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW!\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Create window
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "computer graphics", nullptr, nullptr);

    if (window == nullptr) {
        std::cerr << "Failed to create window!\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);

    glfwSetWindowSizeLimits(window, 200, 150, GLFW_DONT_CARE, GLFW_DONT_CARE);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD!\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    int fb_width;
    int fb_height;

    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    // OpenGL settings
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.12f, 0.14f, 0.18f, 1.0f);

    // Shader
    Shader shader("resources/shaders/flat_color.vs", "resources/shaders/flat_color.fs");

    if (shader.id == 0) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Floor texture
    unsigned int floor_texture = load_texture("resources/textures/floor.jpeg");

    if (floor_texture == 0) {
        std::cerr << "Failed to load floor texture!\n";
        shader.destroy();
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Cube texture
    unsigned int cube_texture = load_texture("resources/textures/cube");

    if (cube_texture == 0) {
        std::cerr << "Failed to load cube texture!\n";
        glDeleteTextures(1, &floor_texture);
        shader.destroy();
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Square geometry: positions and texture coordinates
    float vertices[] = {
        // Position             // Texture
        -0.5f, -0.5f, 0.0f,     0.0f, 0.0f,
         0.5f, -0.5f, 0.0f,     1.0f, 0.0f,
         0.5f,  0.5f, 0.0f,     1.0f, 1.0f,
        -0.5f,  0.5f, 0.0f,     0.0f, 1.0f
    };

    unsigned int indices[] = {
        0, 1, 2,
        0, 2, 3
    };

    // Cube geometry: positions and texture coordinates
    float cube_vertices[] = {
        // Back face
        -0.5f, -0.5f, -0.5f, 0.0f, 0.0f,
         0.5f, -0.5f, -0.5f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f, 1.0f, 1.0f,
         0.5f,  0.5f, -0.5f, 1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, 0.0f,

        // Front face
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f,
         0.5f, -0.5f,  0.5f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f, 1.0f, 1.0f,
         0.5f,  0.5f,  0.5f, 1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f, 0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f,

        // Left face
        -0.5f,  0.5f,  0.5f, 1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, 1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, 1.0f, 0.0f,

        // Right face
         0.5f,  0.5f,  0.5f, 1.0f, 0.0f,
         0.5f,  0.5f, -0.5f, 1.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
         0.5f, -0.5f,  0.5f, 0.0f, 0.0f,
         0.5f,  0.5f,  0.5f, 1.0f, 0.0f,

        // Bottom face
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,
         0.5f, -0.5f, -0.5f, 1.0f, 1.0f,
         0.5f, -0.5f,  0.5f, 1.0f, 0.0f,
         0.5f, -0.5f,  0.5f, 1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f, 0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f, 0.0f, 1.0f,

        // Top face
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f,
         0.5f,  0.5f, -0.5f, 1.0f, 1.0f,
         0.5f,  0.5f,  0.5f, 1.0f, 0.0f,
         0.5f,  0.5f,  0.5f, 1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, 0.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, 0.0f, 1.0f
    };

    // Coordinate axes
    float axis_vertices[] = {
        // X axis
        -1.0f,  0.0f,  0.0f,
         1.0f,  0.0f,  0.0f,

        // Y axis
         0.0f, -1.0f,  0.0f,
         0.0f,  1.0f,  0.0f,

        // Z axis
         0.0f,  0.0f, -1.0f,
         0.0f,  0.0f,  1.0f
    };

    // Floor VAO, VBO and EBO
    unsigned int vao;
    unsigned int vbo;
    unsigned int ebo;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    // Coordinate axes VAO and VBO
    unsigned int axis_vao;
    unsigned int axis_vbo;

    glGenVertexArrays(1, &axis_vao);
    glGenBuffers(1, &axis_vbo);

    glBindVertexArray(axis_vao);

    glBindBuffer(GL_ARRAY_BUFFER, axis_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axis_vertices), axis_vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Cube VAO and VBO
    unsigned int cube_vao;
    unsigned int cube_vbo;

    glGenVertexArrays(1, &cube_vao);
    glGenBuffers(1, &cube_vbo);

    glBindVertexArray(cube_vao);

    glBindBuffer(GL_ARRAY_BUFFER, cube_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_vertices), cube_vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Application state
    AppState app_state;
    glfwSetWindowUserPointer(window, &app_state);

    // Render loop
    float last_frame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float current_frame = static_cast<float>(glfwGetTime());
        float delta_time = current_frame - last_frame;
        last_frame = current_frame;

        glfwPollEvents();

        process_input(window, app_state, delta_time);

        // Shader reloading
        shader.check_for_changes();

        // Texture filtering
        if (app_state.filtering_changed) {
            GLint filter = app_state.linear_filtering ? GL_LINEAR : GL_NEAREST;

            glBindTexture(GL_TEXTURE_2D, floor_texture);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

            // Cube texture filtering
            glBindTexture(GL_TEXTURE_2D, cube_texture);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

            app_state.filtering_changed = false;
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        shader.set_int("u_texture", 0);

        // View matrix
        glm::mat4 view = glm::lookAt(app_state.camera_position, app_state.camera_position + app_state.camera_front, app_state.camera_up);

        // Projection matrix
        int framebuffer_width;
        int framebuffer_height;

        glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);

        float aspect_ratio = static_cast<float>(framebuffer_width) / static_cast<float>(framebuffer_height > 0 ? framebuffer_height : 1);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect_ratio, 0.1f, 100.0f);

        shader.set_mat4("view", view);
        shader.set_mat4("projection", projection);

        // Textured floor
        glBindVertexArray(vao);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floor_texture);

        shader.set_int("u_use_texture", 1);

        glm::mat4 floor_model = glm::mat4(1.0f);

        floor_model = glm::rotate(floor_model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

        floor_model = glm::scale(floor_model, glm::vec3(4.0f, 4.0f, 1.0f));

        shader.set_mat4("model", floor_model);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

        // Textured cubes
        glBindVertexArray(cube_vao);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, cube_texture);

        shader.set_int("u_texture", 0);

        for (int i = 0; i < CUBE_COUNT; i++) {
            glm::mat4 model = get_cube_model(i);
            shader.set_mat4("model", model);
            
            if (app_state.cube_is_red[i]) {
                shader.set_int("u_use_texture", 0);
                shader.set_vec4("ourColor", 1.0f, 0.0f, 0.0f, 1.0f);
            } else {
                shader.set_int("u_use_texture", 1);
            }
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        // Coordinate axes
        glDisable(GL_DEPTH_TEST);

        glBindVertexArray(axis_vao);

        shader.set_int("u_use_texture", 0);
        shader.set_mat4("model", glm::mat4(1.0f));

        glLineWidth(2.0f);

        // X axis
        shader.set_vec4("ourColor", 1.0f, 0.0f, 0.0f, 1.0f);
        glDrawArrays(GL_LINES, 0, 2);

        // Y axis
        shader.set_vec4("ourColor", 0.0f, 1.0f, 0.0f, 1.0f);
        glDrawArrays(GL_LINES, 2, 2);

        // Z axis
        shader.set_vec4("ourColor", 0.0f, 0.0f, 1.0f, 1.0f);
        glDrawArrays(GL_LINES, 4, 2);

        glEnable(GL_DEPTH_TEST);

        glBindVertexArray(0);

        glfwSwapBuffers(window);
    }

    // Cleanup
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);

    glDeleteVertexArrays(1, &axis_vao);
    glDeleteBuffers(1, &axis_vbo);

    glDeleteTextures(1, &floor_texture);

    glDeleteVertexArrays(1, &cube_vao);
    glDeleteBuffers(1, &cube_vbo);

    glDeleteTextures(1, &cube_texture);

    shader.destroy();

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}

namespace rg {

// Keyboard callback
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) {
        return;
    }

    // ESC - close window
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, true);
        return;
    }

    // F - toggle texture filtering
    if (key == GLFW_KEY_F) {
        AppState *app_state =
            static_cast<AppState *>(glfwGetWindowUserPointer(window));

        if (app_state != nullptr) {
            app_state->linear_filtering = !app_state->linear_filtering;
            app_state->filtering_changed = true;
        }
    }

    // G - toggle camera ground lock
    if (key == GLFW_KEY_G) {
        AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

        if (app_state != nullptr) {
            app_state->ground_mode = !app_state->ground_mode;

            if (app_state->ground_mode) {
                app_state->camera_position.y = app_state->camera_height;
            }

            std::cout << "Camera mode: " << (app_state->ground_mode ? "ground" : "free") << "\n";
        }
    }
}

// Framebuffer callback
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Input callback
void process_input(GLFWwindow *window, AppState &app_state, float delta_time) {
    const float camera_speed = 2.5f;
    float velocity = camera_speed * delta_time;

    glm::vec3 front = app_state.camera_front;

    // Restrict movement to the ground plane
    if (app_state.ground_mode) {
        front.y = 0.0f;
        front = glm::normalize(front);
    }

    glm::vec3 right = glm::normalize(glm::cross(front, app_state.camera_up));

    // Calculate desired movement
    glm::vec3 movement(0.0f);

    // Forward
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        movement += front;
    }

    // Backward
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        movement -= front;
    }

    // Left
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        movement -= right;
    }

    // Right
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        movement += right;
    }

    // Vertical movement only in free mode
    if (!app_state.ground_mode) {
        // Up
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
            movement += app_state.camera_up;
        }
    
        // Down
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            movement -= app_state.camera_up;
        }
    }

    // Normalize
    if (glm::length(movement) > 0.0f) {
        movement = glm::normalize(movement) * velocity;
    }

    // No collision detection in free mode
    if (!app_state.ground_mode) {
        app_state.camera_position += movement;
        return ;
    }
    // Check collision in ground mode
    glm::vec3 new_position = app_state.camera_position;
    new_position.x += movement.x;

    if (!collides_with_any_cube(new_position)) {
        app_state.camera_position.x = new_position.x;
    }

    new_position = app_state.camera_position;
    new_position.z += movement.z;

    if (!collides_with_any_cube(new_position)) {
        app_state.camera_position.z = new_position.z;
    }
}

// Cursor callback
void mouse_callback(GLFWwindow *window, double x_pos, double y_pos) {
    AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

    if (app_state == nullptr) {
        return ;
    }

    if (app_state->first_mouse) {
        app_state->last_x = static_cast<float>(x_pos);
        app_state->last_y = static_cast<float>(y_pos);
        app_state->first_mouse = false;
    }

    float x_offset = static_cast<float>(x_pos) - app_state->last_x;
    float y_offset = app_state->last_y - static_cast<float>(y_pos);

    app_state->last_x = static_cast<float>(x_pos);
    app_state->last_y = static_cast<float>(y_pos);

    const float sensitivity = 0.1f;

    x_offset *= sensitivity;
    y_offset *= sensitivity;

    app_state->yaw += x_offset;
    app_state->pitch += y_offset;

    if (app_state->pitch > 89.0f) {
        app_state->pitch = 89.0f;
    }

    if (app_state->pitch < -89.0f) {
        app_state->pitch = -89.0f;
    }

    glm::vec3 direction;

    direction.x = cos(glm::radians(app_state->yaw)) * cos(glm::radians(app_state->pitch));
    direction.y = sin(glm::radians(app_state->pitch));
    direction.z = sin(glm::radians(app_state->yaw)) * cos(glm::radians(app_state->pitch));

    app_state->camera_front = glm::normalize(direction);
}

bool collides_with_cube(const glm::vec3 &camera_position, const glm::vec3 &cube_position, float cube_size, float cube_angle) {
    // Camera position relative to the cube center
    float dx = camera_position.x - cube_position.x;
    float dz = camera_position.z - cube_position.z;

    // Transform into the cube's local coordinate system
    float angle = glm::radians(cube_angle);

    float c = std::cos(angle);
    float s = std::sin(angle);

    float local_x = c * dx - s * dz;
    float local_z = s * dx + c * dz;

    // Cube bounds in local coordinates
    float half_size = cube_size / 2.0f;
    // Closest point on the square to the camera
    float closest_x = std::clamp(local_x, -half_size, half_size);
    float closest_z = std::clamp(local_z, -half_size, half_size);
    // Distance from camera to closest point
    float distance_x = local_x - closest_x;
    float distance_z = local_z - closest_z;

    float distance_squared = distance_x * distance_x + distance_z * distance_z;
    
    return distance_squared < CAMERA_RADIUS * CAMERA_RADIUS;
}

bool collides_with_any_cube(const glm::vec3 &camera_position) {
    for (int i = 0; i < CUBE_COUNT; i++) {
        if (collides_with_cube(camera_position, cube_positions[i], cube_sizes[i], cube_angles[i])) {
            return true;
        }
    }

    return false;
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) {
        return;
    }

    AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

    if (app_state == nullptr) {
        return;
    }
    // Ray starts at camera position and follows its viewing direction
    glm::vec3 ray_origin = app_state->camera_position;
    glm::vec3 ray_direction = glm::normalize(app_state->camera_front);

    int selected_cube = -1;
    float closest_distance = std::numeric_limits<float>::infinity();

    // Find the closest intersected cube
    for (int i = 0; i < CUBE_COUNT; i++) {
        float distance;
        if (ray_intersects_cube(ray_origin, ray_direction, get_cube_model(i), distance)) {
            if (distance < closest_distance) {
                closest_distance = distance;
                selected_cube = i;
            }
        }
    }

    // Toggle selected cube's color
    if (selected_cube != -1) {
        app_state->cube_is_red[selected_cube] = !app_state->cube_is_red[selected_cube];
    }
}

glm::mat4 get_cube_model(int index) {
    glm::mat4 model = glm::mat4(1.0f);

    // Translation
    model = glm::translate(model, glm::vec3(cube_positions[index].x, cube_sizes[index] / 2.0f, cube_positions[index].z));
    // Rotation
    model = glm::rotate(model, glm::radians(cube_angles[index]), glm::vec3(0.0f, 1.0f, 0.0f));
    // Scaling
    model = glm::scale(model, glm::vec3(cube_sizes[index]));

    return model;
}

bool ray_intersects_cube(const glm::vec3 &ray_origin, const glm::vec3 &ray_direction, const glm::mat4 &model, float &distance) {
    // Transform ray into cube's local coordinates
    glm::mat4 inverse_model = glm::inverse(model);
    glm::vec3 origin = glm::vec3(inverse_model * glm::vec4(ray_origin, 1.0f));
    glm::vec3 direction = glm::vec3(inverse_model * glm::vec4(ray_direction, 0.0f));

    float t_min = 0.0f;
    float t_max = std::numeric_limits<float>::infinity();

    // Check intersection with all three pairs of planes
    for (int axis = 0; axis < 3; axis++) {
        if (std::abs(direction[axis]) < 1e-6f) {
            if (origin[axis] < -0.5f || origin[axis] > 0.5f) {
                return false;
            }

            continue;
        }

        float t1 = (-0.5f - origin[axis]) / direction[axis];
        float t2 = (0.5f - origin[axis]) / direction[axis];

        if (t1 > t2) {
            std::swap(t1, t2);
        }

        t_min = std::max(t_min, t1);
        t_max = std::min(t_max, t2);

        if (t_min > t_max) {
            return false;
        }
    }

    distance = t_min;
    return true;
}

} // namespace rg