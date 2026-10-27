#include "../headers/vulkanbuffer.h"

vulkanBuffer::vulkanBuffer() {}

vulkanBuffer::~vulkanBuffer() {}

void vulkanBuffer::cleanup(const VkDevice& logical_device)
{
    // 1. Framebuffers must be destroyed before their attachments.
    for (auto framebuffer : swapchain_frame_buffers)
    {
        if (framebuffer != VK_NULL_HANDLE)
            vkDestroyFramebuffer(logical_device, framebuffer, nullptr);
    }

    swapchain_frame_buffers.clear();

    // 2. Destroy depth resources in dependency order.
    if (depth_image_view != VK_NULL_HANDLE)
    {
        vkDestroyImageView(
            logical_device,
            depth_image_view,
            nullptr);

        depth_image_view = VK_NULL_HANDLE;
    }

    if (depth_image != VK_NULL_HANDLE)
    {
        vkDestroyImage(
            logical_device,
            depth_image,
            nullptr);

        depth_image = VK_NULL_HANDLE;
    }

    if (depth_image_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(
            logical_device,
            depth_image_memory,
            nullptr);

        depth_image_memory = VK_NULL_HANDLE;
    }

    // 3. Destroy descriptor pool and uniform buffer.
    if (descriptor_pool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(
            logical_device,
            descriptor_pool,
            nullptr);

        descriptor_pool = VK_NULL_HANDLE;
    }

    if (uniform_buffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(
            logical_device,
            uniform_buffer,
            nullptr);

        uniform_buffer = VK_NULL_HANDLE;
    }

    if (uniform_buffer_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(
            logical_device,
            uniform_buffer_memory,
            nullptr);

        uniform_buffer_memory = VK_NULL_HANDLE;
    }

    // 4. Destroy index buffer.
    if (index_buffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(
            logical_device,
            index_buffer,
            nullptr);

        index_buffer = VK_NULL_HANDLE;
    }

    if (index_buffer_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(
            logical_device,
            index_buffer_memory,
            nullptr);

        index_buffer_memory = VK_NULL_HANDLE;
    }

    // 5. Destroy vertex buffer.
    if (vertex_buffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(
            logical_device,
            vertex_buffer,
            nullptr);

        vertex_buffer = VK_NULL_HANDLE;
    }

    if (vertex_buffer_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(
            logical_device,
            vertex_buffer_memory,
            nullptr);

        vertex_buffer_memory = VK_NULL_HANDLE;
    }
}

void vulkanBuffer::createFrameBuffers(
    const VkRenderPass& render_pass,
    const std::vector<VkImageView>& swapchain_image_view,
    const VkExtent2D& swapchain_extent,
    const VkDevice& logical_device)
{
    if (depth_image_view == VK_NULL_HANDLE)
    {
        throw std::runtime_error(
            "Depth image view has not been created!");
    }

    swapchain_frame_buffers.resize(swapchain_image_view.size());

    for (size_t i = 0; i < swapchain_image_view.size(); i++)
    {
        VkImageView attachments[] =
            {
                swapchain_image_view[i],
                depth_image_view
            };

        VkFramebufferCreateInfo create_info{};
        create_info.sType =
            VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        create_info.renderPass = render_pass;
        create_info.attachmentCount = 2;
        create_info.pAttachments = attachments;
        create_info.width = swapchain_extent.width;
        create_info.height = swapchain_extent.height;
        create_info.layers = 1;

        if (vkCreateFramebuffer(
                logical_device,
                &create_info,
                nullptr,
                &swapchain_frame_buffers[i]) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "Failed to create framebuffer!");
        }
    }
}

void vulkanBuffer::createVertexBuffer(const VkDevice &logical_device,
                                      const VkPhysicalDevice &physical_device)
{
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
    alloc_info.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits,
                                                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                                physical_device);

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

void vulkanBuffer::createIndexBuffer(const VkDevice& logical_device,
                                     const VkPhysicalDevice& physical_device)
{
    VkDeviceSize buffer_size = sizeof(uint32_t) * indices.size();

    VkBufferCreateInfo buffer_info{};

    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(logical_device, &buffer_info, nullptr, &index_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create index buffer!");
    }

    VkMemoryRequirements memRequirements;

    vkGetBufferMemoryRequirements(logical_device, index_buffer, &memRequirements);

    VkMemoryAllocateInfo alloc_info{};

    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memRequirements.size;

    alloc_info.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits,
                                                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                                physical_device);

    if (vkAllocateMemory(logical_device, &alloc_info, nullptr, &index_buffer_memory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate index buffer memory!");
    }

    vkBindBufferMemory(logical_device, index_buffer, index_buffer_memory, 0);
    void* data;

    vkMapMemory(logical_device, index_buffer_memory, 0, buffer_size, 0, &data );
    memcpy(data, indices.data(), buffer_size);
    vkUnmapMemory(logical_device, index_buffer_memory);
}

void vulkanBuffer::createUniformBuffer(const VkDevice &logical_device, const VkPhysicalDevice &physical_device)
{
    VkDeviceSize buffer_size = sizeof(UniformBufferObject);

    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(logical_device, &buffer_info, nullptr, &uniform_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create uniform buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(logical_device, uniform_buffer, &memRequirements);

    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memRequirements.size;
    alloc_info.memoryTypeIndex = findMemoryType(
                                memRequirements.memoryTypeBits,
                                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                physical_device);

    if (vkAllocateMemory(logical_device, &alloc_info, nullptr, &uniform_buffer_memory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate uniform buffer memory!");
    }

    vkBindBufferMemory(logical_device, uniform_buffer, uniform_buffer_memory, 0);
}

void vulkanBuffer::updateUniformBuffer(const VkDevice &logical_device, const UniformBufferObject &ubo)
{
    void* data;
    vkMapMemory(logical_device,
                uniform_buffer_memory,
                0,
                sizeof(UniformBufferObject),
                0,
                &data);

    memcpy(data, &ubo, sizeof(UniformBufferObject));
    vkUnmapMemory(logical_device, uniform_buffer_memory);
}

void vulkanBuffer::createDescriptorPool(const VkDevice &logical_device)
{
    VkDescriptorPoolSize pool_size{};
    pool_size.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    pool_size.descriptorCount = 1;

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.poolSizeCount = 1;
    pool_info.pPoolSizes = &pool_size;
    pool_info.maxSets = 1;

    if (vkCreateDescriptorPool(logical_device, &pool_info, nullptr, &descriptor_pool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create descriptor pool!");
    }
}

void vulkanBuffer::createDescriptorSet(const VkDevice &logical_device, VkDescriptorSetLayout descriptor_set_layout)
{
    VkDescriptorSetAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = descriptor_pool;
    alloc_info.descriptorSetCount = 1;
    alloc_info.pSetLayouts = &descriptor_set_layout;

    if (vkAllocateDescriptorSets(logical_device, &alloc_info, &descriptor_set) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate descriptor set!");
    }

    VkDescriptorBufferInfo buffer_info{};
    buffer_info.buffer = uniform_buffer;
    buffer_info.offset = 0;
    buffer_info.range = sizeof(UniformBufferObject);

    VkWriteDescriptorSet  descriptor_write{};
    descriptor_write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptor_write.dstSet = descriptor_set;
    descriptor_write.dstBinding = 0;
    descriptor_write.dstArrayElement = 0;
    descriptor_write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptor_write.descriptorCount = 1;
    descriptor_write.pBufferInfo = &buffer_info;

    vkUpdateDescriptorSets(logical_device, 1, &descriptor_write, 0, nullptr);
}

VkFormat vulkanBuffer::findDepthFormat(const VkPhysicalDevice &physical_device)
{
    const std::vector<VkFormat> candidates =
    {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT
    };

    for (VkFormat format : candidates)
    {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(physical_device, format, &properties);
        if (properties.optimalTilingFeatures &
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
        {
            return format;
        }
    }

    throw std::runtime_error("failed to find supported depth format!");
}

void vulkanBuffer::createDepthResources(
    const VkDevice& logical_device,
    const VkPhysicalDevice& physical_device,
    const VkExtent2D& swapchain_extent)
{
    depth_format = findDepthFormat(physical_device);

    // 1. Create depth image.
    VkImageCreateInfo image_info{};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = swapchain_extent.width;
    image_info.extent.height = swapchain_extent.height;
    image_info.extent.depth = 1;
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = depth_format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage =
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(
            logical_device,
            &image_info,
            nullptr,
            &depth_image) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create depth image!");
    }

    // 2. Allocate device-local memory.
    VkMemoryRequirements memory_requirements{};

    vkGetImageMemoryRequirements(logical_device, depth_image, &memory_requirements);

    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memory_requirements.size;
    alloc_info.memoryTypeIndex = findMemoryType(
        memory_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        physical_device
        );

    if (vkAllocateMemory(
            logical_device,
            &alloc_info,
            nullptr,
            &depth_image_memory) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate depth image memory!");
    }

    if (vkBindImageMemory(
            logical_device,
            depth_image,
            depth_image_memory,
            0) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to bind depth image memory!");
    }

    // 3. Create depth image view.
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = depth_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = depth_format;

    view_info.subresourceRange.aspectMask =
        VK_IMAGE_ASPECT_DEPTH_BIT;

    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (depth_format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
        depth_format == VK_FORMAT_D24_UNORM_S8_UINT)
    {
        view_info.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
    }

    if (vkCreateImageView(
            logical_device,
            &view_info,
            nullptr,
            &depth_image_view) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create depth image view!");
    }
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
