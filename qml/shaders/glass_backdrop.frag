#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 uSize;
    float uRadius;
    float uBlurRadius;
    float uRefraction;
    vec4 uTint;
};

layout(binding = 1) uniform sampler2D source;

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

    // Smooth anti-aliased outer mask
    float mask = 1.0 - smoothstep(-0.75, 0.75, dist);
    if (mask <= 0.001) {
        fragColor = vec4(0.0);
        return;
    }

    // Bezel height & normal for Snell-like edge refraction
    float bezel = 16.0;
    float edgeFactor = clamp(1.0 - (-dist) / bezel, 0.0, 1.0);
    float refractStrength = edgeFactor * edgeFactor * uRefraction;
    vec2 normal = sdGrad(p, halfSize, uRadius);
    vec2 uv = qt_TexCoord0 - (normal * refractStrength) / size;

    // Dense 5x5 Gaussian backdrop blur (eliminates discrete-ring text ghosting)
    vec2 stepUv = (uBlurRadius * 0.28) / size;
    vec4 blurred = vec4(0.0);
    float totalWeight = 0.0;
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            float w = exp(-0.22 * float(x * x + y * y));
            vec2 sampleUv = clamp(uv + vec2(float(x), float(y)) * stepUv, 0.004, 0.996);
            blurred += texture(source, sampleUv) * w;
            totalWeight += w;
        }
    }
    blurred /= totalWeight;

    // Frosted tint + directional top-left Fresnel specular rim
    vec3 col = mix(blurred.rgb, uTint.rgb, uTint.a);
    float rim = smoothstep(-2.0, -0.2, dist) * (1.0 - smoothstep(-0.2, 0.75, dist));
    float topHighlight = clamp(0.55 - normal.y * 0.45, 0.15, 1.0);
    col += vec3(1.0) * rim * 0.28 * topHighlight;
    col += vec3(0.75, 0.85, 1.0) * edgeFactor * edgeFactor * 0.05;

    fragColor = vec4(col, 1.0) * mask * qt_Opacity;
}
