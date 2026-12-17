#version 450

struct Material {
    vec3 specular;
    float shiny;
};

layout(location = 0) in vec3 inPos;

layout(std140, set = 0, binding = 0) uniform FrameUniform {
    mat4 view;
    mat4 perspective;
    mat4 light_vp;
    vec3 camera_pos;
    vec3 direction_light;
    vec3 color_light;
    float ambient;
} frame_uniforms;

layout(std140, set = 1, binding = 0) uniform ObjectUniform {
    mat4 model;
    vec3 color_mult;
    Material material;
} object_uniforms;

void main() {
    gl_Position = frame_uniforms.light_vp * object_uniforms.model * vec4(inPos, 1);
}
