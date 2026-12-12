#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform float u_aspect;
uniform float u_time;
uniform vec2 u_offset;

out vec4 finalColor;

#define R            0.50
#define SPIN         0.85
#define TWIST        2.2
#define WIND         0.35

#define WIND_START   0.45
#define WIND_TEAR    3.5
#define WIND_NOISE   5.0
#define OUTFLOW      0.40
#define SMEAR_OUT    0.25
#define FLOW_SLIP    0.35

#define CHURN        0.16
#define WARP_LOW     0.070
#define WARP_CORE    0.090
#define WARP_HIGH    0.010
#define WARP_TEAR    0.011

#define SMEAR        0.80
#define SMEAR_AMOUNT 1.00

#define RIPPLE_FREQ   2.6
#define RIPPLE_SPEED  0.55
#define RIPPLE_PUSH   0.07

const float WHITE = 0.90;
const float BLACK = 0.0;

mat2 rot(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }

float hash21(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float hash31(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}

float noise3(vec3 x)
{
    vec3 i = floor(x), f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash31(i),                   n100 = hash31(i + vec3(1, 0, 0));
    float n010 = hash31(i + vec3(0, 1, 0)),   n110 = hash31(i + vec3(1, 1, 0));
    float n001 = hash31(i + vec3(0, 0, 1)),   n101 = hash31(i + vec3(1, 0, 1));
    float n011 = hash31(i + vec3(0, 1, 1)),   n111 = hash31(i + vec3(1, 1, 1));
    return mix(mix(mix(n000, n100, f.x), mix(n010, n110, f.x), f.y),
               mix(mix(n001, n101, f.x), mix(n011, n111, f.x), f.y), f.z);
}

float fbm3(vec3 p)
{
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 5; i++) { s += a * noise3(p); p = p * 2.03 + vec3(1.7, 9.2, 3.1); a *= 0.5; }
    return s;
}

float fbmLo(vec3 p)
{
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 3; i++) { s += a * noise3(p); p = p * 2.03 + vec3(1.7, 9.2, 3.1); a *= 0.5; }
    return s / 0.875;
}

float disc(vec2 p, vec2 c, float r, float aa) { return smoothstep(r + aa, r - aa, length(p - c)); }

float taiji(vec2 q, float aa)
{
    vec2 top = vec2(0.0,  R * 0.5);
    vec2 bot = vec2(0.0, -R * 0.5);
    float v = smoothstep(-aa, aa, q.x);
    v = mix(v, 1.0, disc(q, bot, R * 0.5, aa));
    v = mix(v, 0.0, disc(q, top, R * 0.5, aa));
    v = mix(v, 0.0, disc(q, bot, R * 0.15, aa));
    v = mix(v, 1.0, disc(q, top, R * 0.15, aa));
    return v;
}

float twist(float rr)
{
    float wind = smoothstep(WIND_START, 1.8, rr) * WIND * 6.2832;
    return -TWIST * (0.22 * min(rr, 1.0) * min(rr, 1.0) + 0.9 * log(max(rr, 1.0))) - wind;
}
float frameAngle(float r, float t) { return SPIN * t + twist(r / R); }

vec2 clampToDisc(vec2 q) { return q * min(1.0, R * 0.97 / max(length(q), 1e-4)); }

void main()
{
    vec2 p  = (fragTexCoord - 0.5) * vec2(u_aspect, 1.0) + u_offset;
    float t = u_time;
    float aa = max(fwidth(p.y), 0.001);
    float r  = length(p) + 1e-4;
    float lr = log(r + 0.03);

    float flowAngle = frameAngle(r, t) + FLOW_SLIP * t;
    float A = atan(p.y, p.x) + flowAngle;
    vec3 c = vec3(cos(A) * 1.15, sin(A) * 1.15, lr * 5.0 - t * OUTFLOW);
    float w  = fbm3(c * 1.6 + vec3(0.0, 0.0, t * CHURN));
    float n  = fbm3(c + vec3(w * 1.3, w * 0.8, 0.0));
    float n2 = fbm3(c * 1.3 + vec3(5.2, 1.3, 8.7) - vec3(0.0, 0.0, t * CHURN * 1.5));
    vec2 sp = rot(flowAngle) * p;
    float fine = fbm3(vec3(sp * 7.0, t * CHURN * 2.0) + n * 1.5);

    float smoke = smoothstep(0.46, 0.62, n) * (0.80 + 0.35 * smoothstep(0.3, 0.7, n2));
    float streak = smoothstep(0.38, 0.72, n);

    vec2 radial  = p / r;
    vec2 tangent = vec2(-radial.y, radial.x);

    vec3 cl = vec3(cos(A) * 0.8, sin(A) * 0.8, lr * 2.6 - t * OUTFLOW * 0.55);
    float s1 = fbmLo(cl + vec3(0.0, 0.0, t * CHURN));
    float s2 = fbmLo(cl * 1.1 + vec3(5.2, 1.3, 8.7) - vec3(0.0, 0.0, t * CHURN));
    float spiralW = smoothstep(R * 0.25, R * 0.9, r);
    vec2 disp = (tangent * (s1 - 0.5) + radial * (s2 - 0.5)) * 2.0 * WARP_LOW * spiralW;

    vec3 cc = vec3(sp / R * 1.1, t * CHURN);
    vec2 core = vec2(fbmLo(cc), fbmLo(cc + vec3(7.3, 2.9, 4.1))) - 0.5;
    disp += core * 2.0 * WARP_CORE;

    vec3 ck = vec3(sp / R * 4.5, t * CHURN * 1.5);
    vec2 chunk = vec2(fbmLo(ck), fbmLo(ck + vec3(3.7, 8.1, 1.9))) - 0.5;
    disp += chunk * 2.0 * WARP_HIGH;
    vec2 pw = p + disp;

    float phi0 = frameAngle(length(pw), t);
    vec2 qt = rot(phi0) * pw / R * 9.0;
    vec2 tear = vec2(fbm3(vec3(qt, t * 0.04)), fbm3(vec3(qt + vec2(5.1, 2.3), t * 0.04))) - 0.5;
    pw += rot(-phi0) * tear * 2.0 * WARP_TEAR;

    float rw = length(pw) + 1e-4;

    float rph  = rw / R * RIPPLE_FREQ - t * RIPPLE_SPEED;
    float rip  = fbmLo(vec3(cos(A) * 1.4, sin(A) * 1.4, rph));
    float blob = smoothstep(0.58, 0.76, rip) * smoothstep(R * 0.10, R * 0.6, rw);
    pw *= 1.0 - blob * RIPPLE_PUSH;
    rw = length(pw) + 1e-4;

    float windZone = smoothstep(WIND_START * R, 1.1 * R, rw);
    float nf = fbm3(vec3(cos(A) * 4.0, sin(A) * 4.0, lr * 8.0 - t * OUTFLOW * 1.5));
    float phiW = frameAngle(rw, t) + ((n - 0.5) * WIND_NOISE + (nf - 0.5) * WIND_TEAR) * windZone;

    float outAA = aa + 0.010 * smoothstep(R * 0.9, R * 1.5, rw);

    float reach = mix(1.0, 0.72 + 0.50 * n2, windZone);
    float yang = taiji(clampToDisc(rot(phiW) * pw * reach), outAA);

    float trail = SMEAR * (blob + 0.10 * streak + windZone * (0.35 + 0.60 * streak)) * smoothstep(0.0, R * 0.6, rw);
    float smear = 0.0;
    for (int k = 1; k <= 8; k++)
    {
        float o = trail * float(k) / 8.0;

        float phiK = phiW + twist(rw * (1.0 - o * 0.60) / R) - twist(rw / R);
        smear += taiji(clampToDisc(rot(phiK - o) * pw * reach * (1.0 - o * SMEAR_OUT)), outAA + 0.004);
    }
    smear /= 8.0;
    float smearMix = SMEAR_AMOUNT * max(max(blob, 0.15 * streak), windZone * (0.55 + 0.40 * streak)) * smoothstep(R * 0.10, R * 0.85, rw);

    float tCol = clamp(mix(yang, smear, smearMix), 0.0, 1.0);
    vec3 col = mix(vec3(0.08, 0.02, 0.14), vec3(0.75, 0.1, 0.95), tCol);

    col *= 1.0 - 0.18 * smoothstep(0.45, 0.95, length(p));
    col += (hash21(gl_FragCoord.xy + fract(t) * 97.0) - 0.5) * 0.015;
    finalColor = vec4(clamp(col, 0.0, 1.0), 1.0) * fragColor;
}
