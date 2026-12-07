#version 440
// Horizontal two-colour gradient applied to rendered text.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 c1;
    vec4 c2;
};
layout(binding = 1) uniform sampler2D src;
void main() {
    vec4 s = texture(src, qt_TexCoord0);
    vec3 col = mix(c1.rgb, c2.rgb, clamp(qt_TexCoord0.x, 0.0, 1.0));
    fragColor = vec4(col * s.a, s.a) * qt_Opacity;
}
