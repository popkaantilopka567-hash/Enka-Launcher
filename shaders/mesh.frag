#version 440
// Animated mesh gradient: four drifting colour blobs blended over a dark base,
// with a light domain warp, vignette and static film grain.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    float aspect;
    vec4 base;
    vec4 c0;
    vec4 c1;
    vec4 c2;
    vec4 c3;
};

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main() {
    vec2 uv = qt_TexCoord0;
    vec2 p = vec2(uv.x * aspect, uv.y);
    float t = time * 0.11;

    // soft domain warp -> organic, "mesh" feel
    p += 0.07 * vec2(sin(p.y * 2.7 + t * 2.1), cos(p.x * 2.3 - t * 1.7));

    vec2 q0 = vec2(aspect * (0.22 + 0.16 * sin(t * 1.10)),       0.28 + 0.20 * cos(t * 0.90));
    vec2 q1 = vec2(aspect * (0.78 + 0.14 * cos(t * 0.80)),       0.24 + 0.22 * sin(t * 1.30));
    vec2 q2 = vec2(aspect * (0.30 + 0.20 * sin(t * 0.70 + 2.0)), 0.82 + 0.12 * cos(t * 1.20));
    vec2 q3 = vec2(aspect * (0.82 + 0.12 * cos(t * 1.00 + 1.0)), 0.78 + 0.16 * sin(t * 0.60));

    float w0 = exp(-dot(p - q0, p - q0) * 1.9);
    float w1 = exp(-dot(p - q1, p - q1) * 2.1);
    float w2 = exp(-dot(p - q2, p - q2) * 2.0);
    float w3 = exp(-dot(p - q3, p - q3) * 2.3);

    float wt = w0 + w1 + w2 + w3;
    vec3 acc = c0.rgb * w0 + c1.rgb * w1 + c2.rgb * w2 + c3.rgb * w3;
    vec3 mesh = acc / max(wt, 1e-4);

    // keep it dark so UI text stays readable; strongest colour where blobs overlap
    float k = smoothstep(0.02, 0.7, wt) * 0.92;
    vec3 col = mix(base.rgb, mesh * 0.95, k);

    // vignette
    vec2 d = uv - 0.5;
    col *= 1.0 - dot(d, d) * 0.55;

    // grain (static, avoids banding on dark gradients)
    col += (hash(gl_FragCoord.xy) - 0.5) * 0.022;

    fragColor = vec4(col, 1.0) * qt_Opacity;
}
