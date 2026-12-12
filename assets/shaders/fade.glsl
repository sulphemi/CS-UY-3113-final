#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform float u_progress;
uniform vec3 u_color;

out vec4 finalColor;

void main() {
    finalColor = vec4(u_color, clamp(u_progress, 0.0, 1.0)) * fragColor;
}

