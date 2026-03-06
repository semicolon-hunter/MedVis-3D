#include "../headers/vulkanbuffer.h"

vulkanBuffer::vulkanBuffer() {}

vulkanBuffer::~vulkanBuffer() {}

void vulkanBuffer::cleanup(const VkDevice &logical_device)
{
    vkDestroyBuffer(logical_device, vertex_buffer, nullptr);
    vkFreeMemory(logical_device, vertex_buffer_memory, nullptr);

    for (auto framebuffer : swapchain_frame_buffers)
        vkDestroyFramebuffer(logical_device, framebuffer, nullptr);
}

void vulkanBuffer::createFrameBuffers(const VkRenderPass& render_pass,
                                      const std::vector<VkImageView>& swapchain_image_view,
                                      const VkExtent2D& swapchain_extent,
                                      const VkDevice &logical_device)
{
    swapchain_frame_buffers.resize(swapchain_image_view.size());

    for (size_t i = 0; i < swapchain_image_view.size(); i++)
    {
        VkImageView attachments[] =
            {
                swapchain_image_view[i]
            };

        VkFramebufferCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        create_info.renderPass = render_pass;
        create_info.attachmentCount = 1;
        create_info.pAttachments = attachments;
        create_info.width = swapchain_extent.width;
        create_info.height = swapchain_extent.height;
        create_info.layers = 1;

        if (vkCreateFramebuffer(logical_device, &create_info, nullptr, &swapchain_frame_buffers[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create framebuffer!");
        }
    }
}

void vulkanBuffer::createVertexBuffer(const VkDevice &logical_device,
                                      const VkPhysicalDevice &physical_device)
{
    const std::vector<Vertex> vertices =
        {
            {{ 0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},
            {{ 0.5f,  0.5f}, {0.0f, 1.0f, 0.0f}},
            {{-0.5f,  0.5f}, {0.0f, 0.0f, 1.0f}}
        };

    VkDeviceSize buffer_size = sizeof(Vertex) * vertices.size();

    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(logical_device, &buffer_info, nullptr, &vertex_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create vertex buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(logical_device, vertex_buffer, &memRequirements);

    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memRequirements.size;
    alloc_info.memoryTypeIndex = findMemoryType(
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        physical_device
        );

    if (vkAllocateMemory(logical_device, &alloc_info, nullptr, &vertex_buffer_memory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate vertex buffer memory!");
    }

    vkBindBufferMemory(logical_device, vertex_buffer, vertex_buffer_memory, 0);

    void* data;
    vkMapMemory(logical_device, vertex_buffer_memory, 0, buffer_size, 0, &data);
    memcpy(data, vertices.data(), buffer_size);
    vkUnmapMemory(logical_device, vertex_buffer_memory);
}

uint32_t vulkanBuffer::findMemoryType(uint32_t typeFilter,
                                      VkMemoryPropertyFlags properties,
                                      const VkPhysicalDevice &physicalDevice)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
    {
        bool type_suitable = typeFilter & (1 << i);
        bool prop_suitable = (memProperties.memoryTypes[i].propertyFlags & properties) == properties;

        if (type_suitable && prop_suitable)
        {
            return i;
        }
    }

    throw std::runtime_error("failed to find suitable memory type!");
}
