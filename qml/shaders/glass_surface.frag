#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 uSize;
    float uRadius;
    float uRefraction;
    vec4 uTint;
};

float sdRoundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

vec2 sdGrad(vec2 p, vec2 b, float r) {
    const float eps = 1.0;
    float dx = sdRoundedBox(p + vec2(eps, 0.0), b, r) - sdRoundedBox(p - vec2(eps, 0.0), b, r);
    float dy = sdRoundedBox(p + vec2(0.0, eps), b, r) - sdRoundedBox(p - vec2(0.0, eps), b, r);
    vec2 g = vec2(dx, dy);
    float len = length(g);
    return len > 0.0001 ? g / len : vec2(0.0);
}

void main() {
    vec2 size = max(uSize, vec2(1.0));
    vec2 halfSize = size * 0.5;
    vec2 p = (qt_TexCoord0 - 0.5) * size;
    float dist = sdRoundedBox(p, halfSize, uRadius);

    float mask = 1.0 - smoothstep(-0.75, 0.75, dist);
    if (mask <= 0.001) {
        fragColor = vec4(0.0);
        return;
    }

    float bezel = 14.0;
    float edgeFactor = clamp(1.0 - (-dist) / bezel, 0.0, 1.0);
    vec2 normal = sdGrad(p, halfSize, uRadius);

    // Optical vertical studio sheen + curved bezel refraction tint + Fresnel rim
    float sheen = mix(0.04, -0.02, qt_TexCoord0.y);
    vec3 col = uTint.rgb + vec3(sheen);
    float rim = smoothstep(-1.8, -0.2, dist) * (1.0 - smoothstep(-0.2, 0.75, dist));
    float topHighlight = clamp(0.60 - normal.y * 0.40, 0.15, 1.0);
    col += vec3(1.0) * rim * 0.26 * topHighlight;
    col += vec3(0.75, 0.85, 1.0) * edgeFactor * edgeFactor * (uRefraction * 0.004);

    fragColor = vec4(col, uTint.a) * mask * qt_Opacity;
}
