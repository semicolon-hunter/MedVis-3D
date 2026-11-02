#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 proj;
    mat4 invView;
    mat4 invProj;

    mat4 volumeToWorld;
    mat4 worldToVolume;

    vec4 volumeSize;
    vec4 volumeSpacing;
    vec4 windowParams;
} ubo;
layout(binding = 1) uniform sampler3D volumeSampler;

layout(location = 0) out vec4 outColor;


// --------------------------------------------------
// 1. Ray-box intersection using the slab method.
// --------------------------------------------------

bool intersectBox(
    vec3 rayOrigin,
    vec3 rayDirection,
    vec3 boxMin,
    vec3 boxMax,
    out float tEnter,
    out float tExit)
{
    tEnter = -1e20;
    tExit  =  1e20;

    for (int axis = 0; axis < 3; ++axis)
    {
        if (abs(rayDirection[axis]) < 1e-6)
        {
            if (rayOrigin[axis] < boxMin[axis] ||
                rayOrigin[axis] > boxMax[axis])
            {
                return false;
            }
        }
        else
        {
            float t0 =
                (boxMin[axis] - rayOrigin[axis]) /
                rayDirection[axis];

            float t1 =
                (boxMax[axis] - rayOrigin[axis]) /
                rayDirection[axis];

            tEnter = max(tEnter, min(t0, t1));
            tExit  = min(tExit, max(t0, t1));
        }
    }

    return tExit >= max(tEnter, 0.0);
}


// --------------------------------------------------
// 2. Transfer function: HU -> Color + Opacity.
// --------------------------------------------------

vec4 transferFunction(float hu)
{
    // Read Window Level and Window Width from UBO.
    float windowLevel = ubo.windowParams.x;
    float windowWidth = max(ubo.windowParams.y, 1.0);

    // Calculate the visible HU range.
    float windowMin = windowLevel - windowWidth * 0.5;

    // Normalize HU into the [0, 1] range.
    float intensity = clamp(
        (hu - windowMin) / windowWidth,
        0.0,
        1.0
    );

    // Soft tissue.
    float softTissue =
        smoothstep(-150.0, -50.0, hu) *
        (1.0 - smoothstep(150.0, 250.0, hu));

    // Bone.
    float bone = smoothstep(200.0, 500.0, hu);

    // Grayscale colors adjusted by Window Level / Width.
    vec3 softColor = vec3(intensity * 0.75);
    vec3 boneColor = vec3(intensity * 1.0);

    vec3 color = mix(softColor, boneColor, bone);

    // HU-based opacity.
    float alpha =
        softTissue * 0.015 +
        bone * 0.08;

    return vec4(color, alpha);
}


// --------------------------------------------------
// 3. Main rendering function.
// --------------------------------------------------

void main()
{
    // --------------------------------------------------
    // 3.1. Reconstruct the ray from screen coordinates.
    // --------------------------------------------------

    vec2 ndc = fragTexCoord * 2.0 - 1.0;

    // Near and far points in clip space.
    vec4 nearClip = vec4(ndc, 0.0, 1.0);
    vec4 farClip  = vec4(ndc, 1.0, 1.0);

    // Transform into camera space.
    vec4 nearView = ubo.invProj * nearClip;
    vec4 farView  = ubo.invProj * farClip;

    nearView /= nearView.w;
    farView  /= farView.w;

    // Transform into world space.
    vec3 nearWorld =
        (ubo.invView * nearView).xyz;

    vec3 farWorld =
        (ubo.invView * farView).xyz;

    // Ray in World space
    vec3 rayOriginWorld = nearWorld.xyz;
    vec3 rayDirectionWorld =
        normalize(farWorld.xyz - nearWorld.xyz);

    // Transform ray from World space to Volume space
    vec3 rayOrigin = (
        ubo.worldToVolume *
        vec4(rayOriginWorld, 1.0)
    ).xyz;

    vec3 rayDirection = normalize((
        ubo.worldToVolume *
        vec4(rayDirectionWorld, 0.0)
    ).xyz);


    // --------------------------------------------------
    // 3.2. Define the volume bounding box.
    // --------------------------------------------------

    vec3 volumeSize = ubo.volumeSize.xyz;

    vec3 boxMin = -volumeSize * 0.5;
    vec3 boxMax =  volumeSize * 0.5;

    float tEnter;
    float tExit;

    if (!intersectBox(
            rayOrigin,
            rayDirection,
            boxMin,
            boxMax,
            tEnter,
            tExit))
    {
        outColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    tEnter = max(tEnter, 0.0);


    // --------------------------------------------------
    // 3.3. Prepare ray marching.
    // --------------------------------------------------

    float maxDimension = ubo.volumeSize.w;

    // Approximately one millimeter per step.
    float stepSize = 1.0 / maxDimension;

    vec3 accumulatedColor = vec3(0.0);
    float accumulatedAlpha = 0.0;

    float t = tEnter;


    // --------------------------------------------------
    // 3.4. Ray marching through the volume.
    // --------------------------------------------------

    for (int i = 0; i < 1024; ++i)
    {
        if (t > tExit || accumulatedAlpha > 0.995)
            break;

        // Current position along the ray.
        vec3 position =
            rayOrigin + rayDirection * t;

        // Convert volume coordinates into texture coordinates.
        vec3 textureCoord =
            position / volumeSize + 0.5;

        // Sample the original HU value.
        float hu =
            texture(volumeSampler, textureCoord).r;

        // Apply transfer function.
        vec4 tfSample = transferFunction(hu);

        vec3 sampleColor = tfSample.rgb;
        float sampleAlpha = tfSample.a;


        // --------------------------------------------------
        // 3.5. Front-to-back alpha compositing.
        // --------------------------------------------------

        accumulatedColor +=
            (1.0 - accumulatedAlpha) *
            sampleAlpha *
            sampleColor;

        accumulatedAlpha +=
            (1.0 - accumulatedAlpha) *
            sampleAlpha;

        // Move to the next sample.
        t += stepSize;
    }


    // --------------------------------------------------
    // 3.6. Final pixel color.
    // --------------------------------------------------

    outColor = vec4(accumulatedColor, 1.0);
}
