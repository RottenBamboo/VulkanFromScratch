#version 450
#extension GL_GOOGLE_include_directive : require
layout(binding = 1) uniform sampler2D postTex;
layout(binding = 2) uniform sampler2D bloomTex;

layout(push_constant) uniform PostProcessParams {
    int mode;
} params;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(location = 0) out vec4 outColor;

layout(binding = 0) uniform UniformBufferShaderVariables {
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 screenSize;
    vec3 cameraPos;
} ubo;

void main()
{
    vec3 color = texture(postTex, fragTexCoord).rgb;
    color += texture(bloomTex, fragTexCoord).rgb;
    outColor = vec4(color, 1.0);
    //outColor *= PBRLighting(normal, lightDir);
}