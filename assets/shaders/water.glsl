#version 330

const float DARKEN_FACTOR = 0.55f;
const float EDGE_FADE_DIST = 0.25f;
const float LINE_WIDTH = 0.005f;

in vec2 fragTexCoord;

uniform sampler2D texture0;

// water surface (uv space)
uniform float waterY;

// surface start and end
uniform vec2 waterRange;

out vec4 finalColor;

void main() {
    vec2 uv = fragTexCoord;
    vec4 original = texture(texture0, uv);

    if (uv.y > waterY || uv.x < waterRange.x || uv.x > waterRange.y) {
        finalColor = texture(texture0, uv);
        return;
    }

    vec2 sampleUV = uv;

    // reflect across horizontal at waterY
    float yDistance = waterY - uv.y;
    sampleUV.y = waterY + yDistance;

    vec4 texel = vec4(0.0, 0.0, 0.0, 1.0);
    if (sampleUV.x >= 0.0 && sampleUV.x <= 1.0 && sampleUV.y >= 0.0 && sampleUV.y <= 1.0) {
        texel = texture(texture0, sampleUV);
    }

    vec4 reflected = vec4(texel.rgb * DARKEN_FACTOR, texel.a);
    if (yDistance <= LINE_WIDTH) {
        float lineFade = 1.0 - (yDistance / LINE_WIDTH);
        reflected = mix(reflected, vec4(1.0), lineFade);
    }

    float edgeDist = min(uv.x - waterRange.x, waterRange.y - uv.x);
    if (edgeDist < EDGE_FADE_DIST) {
        float edgeFade = edgeDist / EDGE_FADE_DIST;
        vec4 original = texture(texture0, uv);
        finalColor = mix(original, reflected, edgeFade);
    } else {
        finalColor = reflected;
    }
}
