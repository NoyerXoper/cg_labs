#version 450

struct Material {
    vec3 specular;
    float shiny;
};

layout(location = 0) out vec3 outNorm;
layout(location = 1) out vec2 outUV;
layout(location = 2) out vec3 outWorldPos;
layout(location = 3) out vec4 outShadowPos;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNorm;
layout(location = 2) in vec2 inUV;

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
    vec4 global_position = object_uniforms.model * vec4(inPos, 1);

    mat3 mat_for_norm = mat3(transpose(inverse(object_uniforms.model)));
    outNorm = mat_for_norm * inNorm;

    outUV = inUV;
    outWorldPos = vec3(global_position);
    outShadowPos = frame_uniforms.light_vp * global_position;


    gl_Position = frame_uniforms.perspective * frame_uniforms.view * global_position;

}
