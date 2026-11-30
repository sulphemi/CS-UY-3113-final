#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 u_center;
uniform float u_aspect;
uniform float u_time;
uniform float u_startup;
uniform float u_scale;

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
    vec2 uv = fragTexCoord;
    float scale = max(u_scale, 0.001);
    vec2 dir = (uv - u_center) * vec2(u_aspect, 1.0) * scale;
    float dist = length(dir);
    vec2 normDir = dist > 0.0001 ? dir / dist : vec2(0.0);

    // polar uvs scrolling continuously outward
    float angle = (dist > 0.0001) ? (atan(dir.y, dir.x) / 6.2831853 + 0.5) : 0.0;
    vec2 polarUV = vec2(angle * 3.0, dist * 1.5 - u_time * 0.6);

    // layer two noise octaves at different speeds for organic plasma
    float n1 = tileableNoise(polarUV);
    float n2 = tileableNoise(polarUV * 2.0 + vec2(0.15, -u_time * 0.3));
    float plasma = mix(n1, n2, 0.45);

    // startup expansion mask
    float activeMask = smoothstep(u_startup, u_startup - 0.25, dist + (plasma - 0.5) * 0.2);

    // radial uv distortion and chromatic aberration
    float strength = plasma * 0.06 * activeMask / scale;
    vec2 warpedUV = uv - normDir * strength;

    float r = texture(texture0, clamp(warpedUV + normDir * strength * 0.35, 0.0, 1.0)).r;
    float g = texture(texture0, clamp(warpedUV, 0.0, 1.0)).g;
    float b = texture(texture0, clamp(warpedUV - normDir * strength * 0.35, 0.0, 1.0)).b;
    vec3 bgCol = vec3(r, g, b);

    // purple to hot magenta to white energy crests
    float crest = smoothstep(0.35, 0.85, plasma) * activeMask;
    vec3 energyCol = mix(vec3(0.75, 0.1, 0.95), vec3(1.0, 0.95, 1.0), smoothstep(0.65, 0.92, plasma));

    finalColor = vec4(mix(bgCol, energyCol, crest * 0.9), 1.0) * fragColor;
}
