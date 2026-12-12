#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform vec2 u_center;
uniform float u_aspect;
uniform float u_progress; // 0 = untouched, 1 = full screen coverage
uniform vec3 u_color;     // adjustable fill color

out vec4 finalColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float smoothNoise(vec2 uv, float period) {
    vec2 p = uv * period;
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);

    float a = hash21(mod(i, period));
    float b = hash21(mod(i + vec2(1.0, 0.0), period));
    float c = hash21(mod(i + vec2(0.0, 1.0), period));
    float d = hash21(mod(i + vec2(1.0, 1.0), period));

    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float tileableNoise(vec2 uv) {
    float n = 0.0;
    n += 0.55 * smoothNoise(uv, 8.0);
    n += 0.30 * smoothNoise(uv, 16.0);
    n += 0.15 * smoothNoise(uv, 32.0);
    return n;
}

void main() {
    vec2 dir = (fragTexCoord - u_center) * vec2(u_aspect, 1.0);
    float dist = length(dir);

    float angle = (dist > 0.0001) ? (atan(dir.y, dir.x) / 6.2831853 + 0.5) : 0.0;
    vec2 polarUV = vec2(angle * 4.0, dist * 1.2);

    float n1 = tileableNoise(polarUV);
    float n2 = tileableNoise(polarUV * 2.0 + vec2(0.23, 0.41));
    float jagged = mix(n1, n2, 0.45);

    // map progress to radius so 0 is fully clear and 1 covers all corners
    float radius = mix(-0.25, 2.35, u_progress);
    float alpha = smoothstep(radius, radius - 0.05, dist + (jagged - 0.5) * 0.4);

    finalColor = vec4(u_color, alpha) * fragColor;
}
