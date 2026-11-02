#ifndef STRUCTS_H
#define STRUCTS_H

#include <cstdint>
#include <optional>
#include <glm/glm.hpp>
#include <Vulkan/vulkan.h>
#include <array>
#include <vector>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 color;
    glm::vec2 texCoord;

    static VkVertexInputBindingDescription getBindingDescription()
    {
        VkVertexInputBindingDescription bindingDescription{};
        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(Vertex);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return bindingDescription;
    }

    static std::array<VkVertexInputAttributeDescription, 3>
    getAttributeDescription() {
        std::array<VkVertexInputAttributeDescription, 3> attributes{};

        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributes[0].offset = offsetof(Vertex, pos);

        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attributes[1].offset = offsetof(Vertex, color);

        attributes[2].binding = 0;
        attributes[2].location = 2;
        attributes[2].format = VK_FORMAT_R32G32_SFLOAT;
        attributes[2].offset = offsetof(Vertex, texCoord);

        return attributes;
    }
};

struct UniformBufferObject {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
    glm::mat4 invView;
    glm::mat4 invProj;

    glm::mat4 volumeToWorld;
    glm::mat4 worldToVolume;

    glm::vec4 volumeSize;
    glm::vec4 volumeSpacing;
    glm::vec4 windowParams;
};

const std::vector<Vertex> vertices =
    {
        // Front face: Z = 0.5
        {{-0.5f, -0.5f,  0.5f}, {1, 0, 0}, {0, 0}},
        {{ 0.5f, -0.5f,  0.5f}, {1, 0, 0}, {1, 0}},
        {{ 0.5f,  0.5f,  0.5f}, {1, 0, 0}, {1, 1}},
        {{-0.5f,  0.5f,  0.5f}, {1, 0, 0}, {0, 1}},

        // Back face: Z = -0.5
        {{ 0.5f, -0.5f, -0.5f}, {0, 1, 0}, {0, 0}},
        {{-0.5f, -0.5f, -0.5f}, {0, 1, 0}, {1, 0}},
        {{-0.5f,  0.5f, -0.5f}, {0, 1, 0}, {1, 1}},
        {{ 0.5f,  0.5f, -0.5f}, {0, 1, 0}, {0, 1}},

        // Left face: X = -0.5
        {{-0.5f, -0.5f, -0.5f}, {0, 0, 1}, {0, 0}},
        {{-0.5f, -0.5f,  0.5f}, {0, 0, 1}, {1, 0}},
        {{-0.5f,  0.5f,  0.5f}, {0, 0, 1}, {1, 1}},
        {{-0.5f,  0.5f, -0.5f}, {0, 0, 1}, {0, 1}},

        // Right face: X = 0.5
        {{ 0.5f, -0.5f,  0.5f}, {1, 1, 0}, {0, 0}},
        {{ 0.5f, -0.5f, -0.5f}, {1, 1, 0}, {1, 0}},
        {{ 0.5f,  0.5f, -0.5f}, {1, 1, 0}, {1, 1}},
        {{ 0.5f,  0.5f,  0.5f}, {1, 1, 0}, {0, 1}},

        // Top face: Y = 0.5
        {{-0.5f,  0.5f,  0.5f}, {1, 0, 1}, {0, 0}},
        {{ 0.5f,  0.5f,  0.5f}, {1, 0, 1}, {1, 0}},
        {{ 0.5f,  0.5f, -0.5f}, {1, 0, 1}, {1, 1}},
        {{-0.5f,  0.5f, -0.5f}, {1, 0, 1}, {0, 1}},

        // Bottom face: Y = -0.5
        {{-0.5f, -0.5f, -0.5f}, {0, 1, 1}, {0, 0}},
        {{ 0.5f, -0.5f, -0.5f}, {0, 1, 1}, {1, 0}},
        {{ 0.5f, -0.5f,  0.5f}, {0, 1, 1}, {1, 1}},
        {{-0.5f, -0.5f,  0.5f}, {0, 1, 1}, {0, 1}}
};

const std::vector<uint32_t> indices =
{
    0,  1,  2,   2,  3,  0, // Front
    4,  5,  6,   6,  7,  4, // Back
    8,  9, 10,  10, 11,  8, // Left
    12, 13, 14,  14, 15, 12, // Right
    16, 17, 18,  18, 19, 16, // Top
    20, 21, 22,  22, 23, 20  // Bottom
};

const std::vector<Vertex> sliceVertices =
{
    // Bottom-left
    {{-0.5f, -0.5f, 0.0f}, {1, 1, 1}, {0.0f, 0.0f}},

    // Bottom-right
    {{ 0.5f, -0.5f, 0.0f}, {1, 1, 1}, {1.0f, 0.0f}},

    // Top-right
    {{ 0.5f,  0.5f, 0.0f}, {1, 1, 1}, {1.0f, 1.0f}},

    // Top-left
    {{-0.5f,  0.5f, 0.0f}, {1, 1, 1}, {0.0f, 1.0f}}
};

const std::vector<uint32_t> sliceIndices =
{
    0, 1, 2,
    2, 3, 0
};

const std::vector<Vertex> quadVertices = {
    // Position                 Color                  TexCoord
    {{-1.0f, -1.0f, 0.0f},     {1.0f, 1.0f, 1.0f},   {0.0f, 0.0f}},
    {{ 1.0f, -1.0f, 0.0f},     {1.0f, 1.0f, 1.0f},   {1.0f, 0.0f}},
    {{ 1.0f,  1.0f, 0.0f},     {1.0f, 1.0f, 1.0f},   {1.0f, 1.0f}},
    {{-1.0f,  1.0f, 0.0f},     {1.0f, 1.0f, 1.0f},   {0.0f, 1.0f}}
};

const std::vector<uint32_t> quadIndices = {
    0, 1, 2,
    2, 3, 0
};

struct QueueFamilyIndices
{
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;
    std::optional<uint32_t> computeFamily;

    bool IsComplete() const
    {
        return graphicsFamily.has_value() &&
               presentFamily.has_value()  &&
               computeFamily.has_value();
    }
};

#endif // STRUCTS_H
