#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;

const int MAX_SLASHES = 16;
uniform int slashCount;

// xy = point on slash line (uv space), z = angle (radians), w = shift amount
// z should be in range [0, pi)
uniform vec4 slashes[MAX_SLASHES];

out vec4 finalColor;

void main() {
    vec2 uv = fragTexCoord;
    vec2 totalShift = vec2(0.0);

    // if the shift direction has been inverted at this pixel
    float flipSign = 1.0;

    int count = clamp(slashCount, 0, MAX_SLASHES);

    // going from newest to oldest
    for (int i = count - 1; i >= 0; i--) {
        vec2 origin = slashes[i].xy;
        float angle = slashes[i].z;
        float shift = slashes[i].w;

        vec2 tangent = vec2(cos(angle), sin(angle));
        vec2 perpendicular = vec2(-sin(angle), cos(angle));
        float signedDist = dot(uv - origin, perpendicular);

        float sideSign = (signedDist >= 0.0) ? 1.0 : -1.0;

        totalShift += tangent * (sideSign * shift * flipSign);

        // if this pixel is to the right of slash i,
        // invert the shift directions of older slashes
        if (signedDist < 0.0) {
            flipSign *= -1.0;
        }
    }

    vec2 sampleUV = uv + totalShift;

    vec4 texel = vec4(0.0, 0.0, 0.0, 1.0);
    if (sampleUV.x >= 0.0 && sampleUV.x <= 1.0 && sampleUV.y >= 0.0 && sampleUV.y <= 1.0) {
        texel = texture(texture0, sampleUV);
    }

    finalColor = texel;
}