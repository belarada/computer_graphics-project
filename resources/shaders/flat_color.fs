#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform vec4 ourColor;
uniform sampler2D u_texture;
uniform bool u_use_texture;

void main() {
    if (u_use_texture) {
        FragColor = texture(u_texture, TexCoord);
    } else {
        FragColor = ourColor;
    }
}