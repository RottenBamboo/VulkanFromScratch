#version 450

layout(binding = 1) uniform sampler2D postTex;

layout(location = 1) in vec2 fragTexCoord;
layout(location = 0) out vec4 outColor;

void main()
{
    vec3 color = texture(postTex, fragTexCoord).rgb;
    
    float range = 1.0f;
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float Threshold = 0.5;
    float ThresholdKnee = Threshold * 0.5;

    float soft = clamp(brightness - Threshold + ThresholdKnee, 0.0, 2.0 * ThresholdKnee);
    soft = soft * soft / (4.0 * ThresholdKnee + 1e-4);
    float contribution = max(brightness - Threshold, soft) / max(brightness, 1e-4);
    color *= contribution;
    outColor = vec4(color, 1.0);
    
}