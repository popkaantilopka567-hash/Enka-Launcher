#version 440
// Cover-fitted image with rounded corners, slow drift ("living" mesh gradient) and optional recolour.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;
    vec2 imgSize;
    float radius;
    float time;
    vec4 tint;
    float tintAmount;
};
layout(binding = 1) uniform sampler2D src;

void main() {
    vec2 p = qt_TexCoord0 * size;
    vec2 q = abs(p - 0.5 * size) - (0.5 * size - vec2(radius));
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
    float a = 1.0 - smoothstep(-1.0, 0.75, d);

    float ia = imgSize.y > 0.0 ? imgSize.x / imgSize.y : 1.7778;
    float sa = size.x / max(size.y, 1.0);
    vec2 uv = qt_TexCoord0 - 0.5;
    if (sa > ia) uv.y *= ia / sa; else uv.x *= sa / ia;
    uv /= 1.2;
    uv += vec2(0.43, 0.55) + 0.035 * vec2(sin(time * 0.17), cos(time * 0.13));

    vec3 c = texture(src, clamp(uv, 0.002, 0.998)).rgb;
    c = min(c * 1.9, vec3(1.0));
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(c, tint.rgb * l * 3.2, tintAmount);
    fragColor = vec4(c * a, a) * qt_Opacity;
}
