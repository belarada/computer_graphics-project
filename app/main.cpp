// @formatter:off
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "utils/shader.hpp"
#include "utils/texture.hpp"
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
// @formatter:on

namespace rg {

// constants
constexpr float PI = 3.14159265358979323846f;

// polygon struct
struct PolygonState {
    int n = 5;
    float radius = 0.5f;

    unsigned int vao = 0;
    unsigned int vbo = 0;
    unsigned int ebo = 0;

    GLsizei index_count = 0;
};

// week3 task implementation 
struct AppState {
    PolygonState polygon;

    float quadrant_colors[4][4] = {
        // pastel colors
        {0.99f, 0.6f, 0.71f, 1.0f},
        {0.75f, 0.76f, 0.89f, 1.0f},
        {0.99f, 0.96, 0.71f, 1.0f},
        {0.97f, 0.96f, 0.92f, 1.0f}
    };

    bool mix_enabled[4] = {false, false, false, false};
    bool linear_filtering = true;
    bool filtering_changed = true;
};

// function declarations
void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void mouse_callback(GLFWwindow *window, int button, int action, int mods);
void cursor_callback(GLFWwindow *window, double x_pos, double y_pos);
void update(GLFWwindow *window);
void create_polygon(int n, float radius, std::vector<float> &vertices, std::vector<unsigned int> &indices);
void update_polygon(PolygonState &polygon);

// settings
constexpr unsigned int SCR_WIDTH = 800;
constexpr unsigned int SCR_HEIGHT = 600;

} // namespace rg

int main() {
    using namespace rg;

    if (!glfwInit()) {
        std::cout << "Failed to init GLFW!\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // GLFW window
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "computer graphics", nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Failed to create a window!\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwSetWindowSizeLimits(window, 200, 150, GLFW_DONT_CARE, GLFW_DONT_CARE);

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_callback);
    glfwSetCursorPosCallback(window, cursor_callback);

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        std::cout << "Failed to init GLAD!\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Load and compile shader files
    Shader shader("resources/shaders/flat_color.vs", "resources/shaders/flat_color.fs");
    if (shader.id == 0) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    shader.use();
    shader.set_int("u_texture", 0);

    // Load quadrant textures
    unsigned int quadrant_textures[4] = {
        load_texture("resources/textures/quadrant_1"),
        load_texture("resources/textures/quadrant_2"),
        load_texture("resources/textures/quadrant_3"),
        load_texture("resources/textures/quadrant_4")
    };
    for (int i = 0; i < 4; i++) {
        if(quadrant_textures[i] == 0) {
            std::cerr << "Failed to load textuer for quadrant " << i + 1 << '\n';
            return EXIT_FAILURE;
        }
    }

    // Load floor texture
    unsigned int floor_texture = load_texture("resources/textures/floor.jpeg");
    if (floor_texture == 0) {
        std::cerr << "Failed to laod floor texture\n";
        return EXIT_FAILURE;
    }

    // Configure vertices and attributes for the unit square
    float vertices[] = {
        // Poisitions       // Texture
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,  // 0
         0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  // 1
         0.5f,  0.5f, 0.0f, 1.0f, 1.0f,  // 2
        -0.5f,  0.5f, 0.0f, 0.0f, 1.0f   // 3
    };

    float axis_vertices[] = {
        -1.0f, 0.0f, 0.0f,               // x axis
         1.0f, 0.0f, 0.0f,
        0.0f, -1.0f, 0.0f,               // y axis 
        0.0f, 1.0f, 0.0f, 
        0.0f, 0.0f, -1.0f,               // z axis
        0.0f, 0.0f, 1.0f
    };

    unsigned int indices[] = {
        0, 1, 2,
        0, 2, 3
    };

    unsigned int vbo;
    unsigned int vao;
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
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    // Texture attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);


    unsigned int axis_vao;
    unsigned int axis_vbo;
   
    glGenVertexArrays(1, &axis_vao);
    glGenBuffers(1, &axis_vbo);
    
    glBindVertexArray(axis_vao);
    glBindBuffer(GL_ARRAY_BUFFER, axis_vbo);
    
    glBufferData(GL_ARRAY_BUFFER, sizeof(axis_vertices), axis_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Polygon geometry
    const int n = 5;
    const float radius = 0.5f;

    std::vector<float> polygon_vertices;
    std::vector<unsigned int> polygon_indices;

    rg::create_polygon(n, radius, polygon_vertices, polygon_indices);

    unsigned int polygon_vao;
    unsigned int polygon_vbo;
    unsigned int polygon_ebo;

    glGenVertexArrays(1, &polygon_vao);
    glGenBuffers(1, &polygon_vbo);
    glGenBuffers(1, &polygon_ebo);

    glBindVertexArray(polygon_vao);
    // vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, polygon_vbo);
    glBufferData(GL_ARRAY_BUFFER, polygon_vertices.size() * sizeof(float), polygon_vertices.data(), GL_STATIC_DRAW);

    // element buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, polygon_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, polygon_indices.size() * sizeof(unsigned int), polygon_indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    AppState app_state;

    PolygonState &polygon = app_state.polygon;

    polygon.n = n;
    polygon.radius = radius;

    polygon.vao = polygon_vao;
    polygon.vbo = polygon_vbo;
    polygon.ebo = polygon_ebo;

    polygon.index_count = static_cast<GLsizei>(polygon_indices.size());

    glfwSetWindowUserPointer(window, &app_state);

    // set initial viewport
    int fb_width;
    int fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    // Render loop
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        // check for shader file changes
        shader.check_for_changes();
        // update texture filtering
        if (app_state.filtering_changed) {
            GLint filter = app_state.linear_filtering ? GL_LINEAR : GL_NEAREST;
            for (int i = 0; i < 4; i++) {
                glBindTexture(GL_TEXTURE_2D, quadrant_textures[i]);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            }
            // update floor texture filtering
            glBindTexture(GL_TEXTURE_2D, floor_texture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            app_state.filtering_changed = false;
        }
        update(window);
        shader.use();
        glBindVertexArray(vao);
        shader.set_int("u_use_texture", 1);
        glm::mat4 identity = glm::mat4(1.0f);
        shader.set_mat4("view", identity);
        shader.set_mat4("projection", identity);
        glActiveTexture(GL_TEXTURE0);
        // I quadrant
        glBindTexture(GL_TEXTURE_2D, quadrant_textures[0]);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.5f, 0.5f, 0.0f));
        shader.set_mat4("model", model);
        shader.set_vec4("ourColor", app_state.quadrant_colors[0][0], app_state.quadrant_colors[0][1], app_state.quadrant_colors[0][2], app_state.quadrant_colors[0][3]);
        shader.set_float("u_mix_factor", app_state.mix_enabled[0] ? 0.5f : 1.0f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        // II quadrant
        glBindTexture(GL_TEXTURE_2D, quadrant_textures[1]);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(-0.5f, 0.5f, 0.0f));
        shader.set_mat4("model", model);
        shader.set_vec4("ourColor", app_state.quadrant_colors[1][0], app_state.quadrant_colors[1][1], app_state.quadrant_colors[1][2], app_state.quadrant_colors[1][3]);
        shader.set_float("u_mix_factor", app_state.mix_enabled[1] ? 0.5f : 1.0f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        // III quadrant
        glBindTexture(GL_TEXTURE_2D, quadrant_textures[2]);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(-0.5f, -0.5f, 0.0f));
        shader.set_mat4("model", model);
        shader.set_vec4("ourColor", app_state.quadrant_colors[2][0], app_state.quadrant_colors[2][1], app_state.quadrant_colors[2][2], app_state.quadrant_colors[2][3]);
        shader.set_float("u_mix_factor", app_state.mix_enabled[2] ? 0.5f : 1.0f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        // IV quadrant
        glBindTexture(GL_TEXTURE_2D, quadrant_textures[3]);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.5f, -0.5f, 0.0f));
        shader.set_mat4("model", model);
        shader.set_vec4("ourColor", app_state.quadrant_colors[3][0], app_state.quadrant_colors[3][1], app_state.quadrant_colors[3][2], app_state.quadrant_colors[3][3]);
        shader.set_float("u_mix_factor", app_state.mix_enabled[3] ? 0.5f : 1.0f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        // regular polygon
        // reset u_use_texture and matrix for regular polygon
        shader.set_int("u_use_texture", 0);
        model = glm::mat4(1.0f);
        shader.set_mat4("model", model);
        glBindVertexArray(polygon_vao);
        shader.set_vec4("ourColor", 0.65f, 0.58f, 0.85f, 1.0f);
        glDrawElements(GL_TRIANGLES, polygon.index_count, GL_UNSIGNED_INT, nullptr);
        // camera and projection
        glm::mat4 view = glm::lookAt(glm::vec3(2.5f, 2.0f, 3.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        int framebuffer_width;
        int framebuffer_height;
        glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);

        float aspect_ratio = static_cast<float>(framebuffer_width) / static_cast<float>(framebuffer_height > 0 ? framebuffer_height : 1);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect_ratio, 0.1f, 100.0f);

        // xy plane
        glBindVertexArray(vao);
        shader.set_int("u_use_texture", 0);
        glm::mat4 plane_model = glm::mat4(1.0f);
        plane_model = glm::scale(plane_model, glm::vec3(2.0f, 2.0f, 1.0f));

        shader.set_mat4("model", plane_model);
        shader.set_mat4("view", view);
        shader.set_mat4("projection", projection);
        shader.set_vec4("ourColor", 0.8f, 0.8f, 0.8f, 1.0f);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)0);

        // textured floor
        glBindVertexArray(vao);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floor_texture);
        shader.set_int("u_texture", 0);
        shader.set_int("u_use_texture", 1);
        shader.set_float("u_mix_factor", 1.0f);
        glm::mat4 floor_model = glm::mat4(1.0f);
        floor_model = glm::rotate(floor_model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        floor_model = glm::scale(floor_model, glm::vec3(4.0f, 4.0f, 1.0f));
        shader.set_mat4("model", floor_model);
        shader.set_mat4("view", view);
        shader.set_mat4("projection", projection);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)0);

        // coordinate axes
        glBindVertexArray(axis_vao);
        shader.set_int("u_use_texture", 0);
        glm::mat4 axis_model = glm::mat4(1.0f);
        shader.set_mat4("model", axis_model);
        shader.set_mat4("view", view);
        shader.set_mat4("projection", projection);
        glLineWidth(2.0f);
        // x axis
        shader.set_vec4("ourColor", 1.0f, 0.0f, 0.0f, 1.0f);
        glDrawArrays(GL_LINES, 0, 2);
        // y axis
        shader.set_vec4("ourColor", 0.0f, 1.0f, 0.0f, 1.0f);
        glDrawArrays(GL_LINES, 2, 2);
        // z axis
        shader.set_vec4("ourColor", 0.0f, 0.0f, 1.0f, 1.0f);
        glDrawArrays(GL_LINES, 4, 2);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(4, quadrant_textures);
    glDeleteTextures(1, &floor_texture);
    shader.destroy();
    glDeleteVertexArrays(1, &polygon_vao);
    glDeleteBuffers(1, &polygon_vbo);
    glDeleteBuffers(1, &polygon_ebo);
    glDeleteVertexArrays(1, &axis_vao);
    glDeleteBuffers(1, &axis_vbo);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

namespace rg {

// ------------------------------------------
// keyboard callback
// ------------------------------------------
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) {
        return;
    }

    // ESC - close window
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, true);
    }

    // SHIFT + digit + R/G/B - change quadrant color
    if ((mods & GLFW_MOD_SHIFT) && (key == GLFW_KEY_R || key == GLFW_KEY_G || key == GLFW_KEY_B)) {
        int quadrant_index = -1;

        for (int digit = 1; digit <= 4; digit++) {
            if (glfwGetKey(window, GLFW_KEY_0 + digit) == GLFW_PRESS) {
                quadrant_index = digit - 1;
                break;
            }
        }

        if (quadrant_index != -1) {
            AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

            if (app_state != nullptr) {
                float *color = app_state->quadrant_colors[quadrant_index];

                color[0] = (key == GLFW_KEY_R) ? 1.0f : 0.0f;
                color[1] = (key == GLFW_KEY_G) ? 1.0f : 0.0f;
                color[2] = (key == GLFW_KEY_B) ? 1.0f : 0.0f;
                color[3] = 1.0f;
            }

            return;
        }
    }

    //  SHIFT + digit + T - toggle color and texture mixing
    if ((mods & GLFW_MOD_SHIFT) && key == GLFW_KEY_T) {
        int quadrant_index = -1;

        for (int digit = 1; digit <= 4; digit++) {
            if (glfwGetKey(window, GLFW_KEY_0 + digit) == GLFW_PRESS) {
                quadrant_index = digit - 1;
                break;
            }
        }

        if (quadrant_index != -1) {
            AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

            if (app_state != nullptr) {
                app_state->mix_enabled[quadrant_index] = !app_state->mix_enabled[quadrant_index];
            }

            return;
        }
    }

    // F - toggle texture filtering
    if (key == GLFW_KEY_F) {
        AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

        if (app_state != nullptr) {
            app_state->linear_filtering = !app_state->linear_filtering;
            app_state->filtering_changed = true;
        }
    }

    // R - red
    if (key == GLFW_KEY_R) {
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    }

    // G - green
    if (key == GLFW_KEY_G) {
        glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    }

    // B - blue
    if (key == GLFW_KEY_B) {
        glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    }

    // CTRL + UP - decrease window height
    if (key == GLFW_KEY_UP && (mods & GLFW_MOD_CONTROL)) {
        int width;
        int height;
        glfwGetWindowSize(window, &width, &height);
        if (height - 25 < 150) {
            height = 150;
        } else {
            height -= 25;
        }
        glfwSetWindowSize(window, width, height);
    }

    // CTRL + DOWN - increase window height
    if (key == GLFW_KEY_DOWN && (mods & GLFW_MOD_CONTROL)) {
        int width;
        int height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetWindowSize(window, width, height + 25);
    }

    // CTRL + LEFT - decrease window width
    if (key == GLFW_KEY_LEFT && (mods & GLFW_MOD_CONTROL)) {
        int width;
        int height;
        glfwGetWindowSize(window, &width, &height);
        if (width - 25 < 200) {
            width = 200;
        } else {
            width -= 25;
        }
        glfwSetWindowSize(window, width, height);
    }

    // CTRL + RIGHT - increase window width
    if (key == GLFW_KEY_RIGHT && (mods & GLFW_MOD_CONTROL)) {
        int width;
        int height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetWindowSize(window, width + 25, height);
    }

    // CTRL + digit - change polygon
    if (key >= GLFW_KEY_3 && key <= GLFW_KEY_9 && (mods & GLFW_MOD_CONTROL)) {
        int new_n = key - GLFW_KEY_0;

        AppState *app_state = static_cast<AppState *>(glfwGetWindowUserPointer(window));

        if (app_state != nullptr) {
            app_state->polygon.n = new_n;
            update_polygon(app_state->polygon);
        }
    }
}

// ------------------------------------------
// mouse callback
// ------------------------------------------
void mouse_callback(GLFWwindow *window, int button, int action, int mods) {
    // MOUSE LEFT - random window color
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        float r = static_cast<float>(std::rand()) / RAND_MAX;
        float g = static_cast<float>(std::rand()) / RAND_MAX;
        float b = static_cast<float>(std::rand()) / RAND_MAX;

        glClearColor(r, g, b, 1.0f);
    }
}

// ------------------------------------------
// cursor callback
// ------------------------------------------
void cursor_callback(GLFWwindow *window, double x_pos, double y_pos) {
    bool shift_pressed = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    if (!shift_pressed) {
        return;
    }

    int width;
    int height;
    glfwGetWindowSize(window, &width, &height);

    if (width <= 0 || height <= 0) {
        return;
    }

    double x = x_pos / width;
    double y = 1.0 - y_pos / height;

    glClearColor(static_cast<float>(x), static_cast<float>(y), 0.0f, 1.0f);
}
// ------------------------------------------
// framebuffer callback
// ------------------------------------------
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
}

// ------------------------------------------
// update
// ------------------------------------------
void update(GLFWwindow *window) {
    glClear(GL_COLOR_BUFFER_BIT);
}

// ------------------------------------------
// create polygon
// ------------------------------------------
void create_polygon(int n, float radius, std::vector<float> &vertices, std::vector<unsigned int> &indices) {
    vertices.clear();
    indices.clear();

    if (n < 3) {
        return;
    }

    // center
    vertices.insert(vertices.end(), {0.0f, 0.0f, 0.0f});

    // polygon vertices
    for (int i = 0; i < n; i++) {
        float angle = PI / 2.0f + 2.0f * PI * i / n;

        float x = radius * std::cos(angle);
        float y = radius * std::sin(angle);

        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
    }
    // triangle indices
    for (int i = 0; i < n; i++) {
        indices.push_back(0);
        indices.push_back(i + 1);
        indices.push_back((i + 1) % n + 1);
    }
}

// ------------------------------------------
// update polygon
// ------------------------------------------
void update_polygon(PolygonState &polygon) {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    create_polygon(polygon.n, polygon.radius, vertices, indices);

    // update vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, polygon.vbo);

    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    // update element buffer
    glBindVertexArray(polygon.vao);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, polygon.ebo);

    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_DYNAMIC_DRAW);

    polygon.index_count = static_cast<GLsizei>(indices.size());

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
} // namespace rg