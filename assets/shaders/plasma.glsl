#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform float u_aspect;
uniform float u_time;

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
    vec2 uv = fragTexCoord * vec2(u_aspect, 1.0);

    // scroll right to left
    vec2 scrollUV = uv * 3.5 + vec2(u_time * 0.15, 0.0);

    // layer two noise octaves at different speeds for organic plasma
    float n1 = tileableNoise(scrollUV);
    float n2 = tileableNoise(scrollUV * 2.0 + vec2(u_time * 0.06, 0.15));
    float plasma = mix(n1, n2, 0.45);

    // deep purple base to hot magenta to white energy crests
    vec3 baseCol = vec3(0.08, 0.02, 0.14);
    float crest = smoothstep(0.35, 0.85, plasma);
    vec3 energyCol = mix(vec3(0.75, 0.1, 0.95), vec3(1.0, 0.95, 1.0), smoothstep(0.65, 0.92, plasma));

    finalColor = vec4(mix(baseCol, energyCol, crest * 0.9), 1.0) * fragColor;
}
