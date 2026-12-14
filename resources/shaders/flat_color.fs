#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform vec4 ourColor;
uniform sampler2D u_texture;
uniform bool u_use_texture;
uniform float u_mix_factor;

void main() {
    if (u_use_texture) {
        vec4 tex_color = texture(u_texture, TexCoord);
        FragColor = mix(ourColor, tex_color, u_mix_factor);
    } else {
        FragColor = ourColor;
    }
}