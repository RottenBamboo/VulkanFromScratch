#version 450

// Binding 0 is the post-process UBO in the shared descriptor layout.
layout(binding = 1) uniform sampler2D bloomTex;
layout(push_constant) uniform BloomSampleParams {
    int upsample;
} params;

layout(location = 1) in vec2 fragTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(bloomTex, 0));
    vec3 color = vec3(0.0);
    if (params.upsample == 0)
    {
        for (int y = -1; y <= 1; y += 2)
        {
            for (int x = -1; x <= 1; x += 2)
            {
                vec2 uv = clamp(fragTexCoord + vec2(x, y) * texelSize * 0.5, texelSize * 0.5, vec2(1.0) - texelSize * 0.5);
                color += texture(bloomTex, uv).rgb;
            }
        }
        outColor = vec4(color * 0.25, 1.0);
        return;
    }

    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            vec2 uv = clamp(fragTexCoord + vec2(x, y) * texelSize, texelSize * 0.5, vec2(1.0) - texelSize * 0.5);
            float weight = float((2 - abs(x)) * (2 - abs(y)));
            color += texture(bloomTex, uv).rgb * weight;
        }
    }
    outColor = vec4(color / 32.0, 1.0);
}