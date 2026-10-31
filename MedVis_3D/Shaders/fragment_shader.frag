#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(binding = 1) uniform sampler3D volumeSampler;

layout(location = 0) out vec4 outColor;

void main()
{
    // Sample the middle slice of the 3D volume.
    float slicePosition = 0.5;

    vec3 volumeCoord = vec3(
        fragTexCoord,
        slicePosition
    );

    float hu = texture(volumeSampler, volumeCoord).r;

    // Initial lung window.
    float windowLevel = -600.0;
    float windowWidth = 1500.0;

    float windowMin = windowLevel - windowWidth * 0.5;

    float intensity = clamp(
        (hu - windowMin) / windowWidth,
        0.0,
        1.0
    );

    outColor = vec4(
        intensity,
        intensity,
        intensity,
        1.0
    );
}
