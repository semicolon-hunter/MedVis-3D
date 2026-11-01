#include "../headers/vulkanbuffer.h"

#include <QDebug>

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

    if (texture_sampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(logical_device, texture_sampler, nullptr);
        texture_sampler = VK_NULL_HANDLE;
    }

    if (texture_image_view != VK_NULL_HANDLE)
    {
        vkDestroyImageView(logical_device, texture_image_view, nullptr);
        texture_image_view = VK_NULL_HANDLE;
    }

    if (texture_image != VK_NULL_HANDLE)
    {
        vkDestroyImage(logical_device, texture_image, nullptr);
        texture_image = VK_NULL_HANDLE;
    }

    if (texture_image_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(logical_device, texture_image_memory, nullptr);
        texture_image_memory = VK_NULL_HANDLE;
    }

    // Destroy 3D volume resources.
    if (volume_sampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(logical_device, volume_sampler, nullptr);
        volume_sampler = VK_NULL_HANDLE;
    }

    if (volume_image_view != VK_NULL_HANDLE)
    {
        vkDestroyImageView(logical_device, volume_image_view, nullptr);
        volume_image_view = VK_NULL_HANDLE;
    }

    if (volume_image != VK_NULL_HANDLE)
    {
        vkDestroyImage(logical_device, volume_image, nullptr);
        volume_image = VK_NULL_HANDLE;
    }

    if (volume_image_memory != VK_NULL_HANDLE)
    {
        vkFreeMemory(logical_device, volume_image_memory, nullptr);
        volume_image_memory = VK_NULL_HANDLE;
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

void vulkanBuffer::createVertexBuffer(
    const VkDevice& logical_device,
    const VkPhysicalDevice& physical_device,
    const std::vector<Vertex>& vertices)
{
    if (vertices.empty())
        throw std::runtime_error("Vertex data is empty!");

    VkDeviceSize buffer_size =
        sizeof(Vertex) * vertices.size();

    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(
            logical_device,
            &buffer_info,
            nullptr,
            &vertex_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create vertex buffer!");
    }

    VkMemoryRequirements memRequirements{};
    vkGetBufferMemoryRequirements(
        logical_device,
        vertex_buffer,
        &memRequirements);

    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memRequirements.size;
    alloc_info.memoryTypeIndex = findMemoryType(
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &alloc_info,
            nullptr,
            &vertex_buffer_memory) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "Failed to allocate vertex buffer memory!");
    }

    if (vkBindBufferMemory(
            logical_device,
            vertex_buffer,
            vertex_buffer_memory,
            0) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to bind vertex buffer memory!");
    }

    void* data = nullptr;

    if (vkMapMemory(
            logical_device,
            vertex_buffer_memory,
            0,
            buffer_size,
            0,
            &data) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to map vertex buffer memory!");
    }

    std::memcpy(data, vertices.data(), buffer_size);

    vkUnmapMemory(logical_device, vertex_buffer_memory);
}

void vulkanBuffer::createIndexBuffer(
    const VkDevice& logical_device,
    const VkPhysicalDevice& physical_device,
    const std::vector<uint32_t>& indices)
{
    if (indices.empty())
        throw std::runtime_error("Index data is empty!");

    VkDeviceSize buffer_size =
        sizeof(uint32_t) * indices.size();

    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = buffer_size;
    buffer_info.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(
            logical_device,
            &buffer_info,
            nullptr,
            &index_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create index buffer!");
    }

    VkMemoryRequirements memRequirements{};
    vkGetBufferMemoryRequirements(
        logical_device,
        index_buffer,
        &memRequirements);

    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = memRequirements.size;
    alloc_info.memoryTypeIndex = findMemoryType(
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &alloc_info,
            nullptr,
            &index_buffer_memory) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "Failed to allocate index buffer memory!");
    }

    if (vkBindBufferMemory(
            logical_device,
            index_buffer,
            index_buffer_memory,
            0) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to bind index buffer memory!");
    }

    void* data = nullptr;

    if (vkMapMemory(
            logical_device,
            index_buffer_memory,
            0,
            buffer_size,
            0,
            &data) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to map index buffer memory!");
    }

    std::memcpy(data, indices.data(), buffer_size);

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

void vulkanBuffer::createDescriptorPool(
    const VkDevice& logical_device)
{
    std::array<VkDescriptorPoolSize, 2> pool_sizes{};

    pool_sizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    pool_sizes[0].descriptorCount = 1;

    pool_sizes[1].type =
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    pool_sizes[1].descriptorCount = 1;

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType =
        VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.poolSizeCount =
        static_cast<uint32_t>(pool_sizes.size());
    pool_info.pPoolSizes = pool_sizes.data();
    pool_info.maxSets = 1;

    if (vkCreateDescriptorPool(
            logical_device,
            &pool_info,
            nullptr,
            &descriptor_pool) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "Failed to create descriptor pool!");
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

    VkDescriptorImageInfo image_info{};
    image_info.sampler = texture_sampler;
    image_info.imageView = texture_image_view;
    image_info.imageLayout =
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    std::array<VkWriteDescriptorSet, 2> writes{};

    writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[0].dstSet = descriptor_set;
    writes[0].dstBinding = 0;
    writes[0].descriptorCount = 1;
    writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    writes[0].pBufferInfo = &buffer_info;

    writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[1].dstSet = descriptor_set;
    writes[1].dstBinding = 1;
    writes[1].descriptorCount = 1;
    writes[1].descriptorType =
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[1].pImageInfo = &image_info;

    vkUpdateDescriptorSets(
        logical_device,
        static_cast<uint32_t>(writes.size()),
        writes.data(),
        0,
        nullptr);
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

void vulkanBuffer::createTexture(
    const VkDevice& logical_device,
    const VkPhysicalDevice& physical_device,
    VulkanCommand& command_manager,
    const VkQueue& graphics_queue)
{
    constexpr uint32_t texture_width = 128;
    constexpr uint32_t texture_height = 128;

    constexpr VkFormat texture_format =
        VK_FORMAT_R8G8B8A8_UNORM;

    // --------------------------------------------------
    // 1. Generate a checkerboard texture on the CPU.
    // --------------------------------------------------

    std::vector<uint8_t> pixels(
        texture_width * texture_height * 4);

    for (uint32_t y = 0; y < texture_height; ++y) {
        for (uint32_t x = 0; x < texture_width; ++x) {
            const bool light =
                ((x / 16) + (y / 16)) % 2 == 0;

            const size_t offset =
                (y * texture_width + x) * 4;

            pixels[offset + 0] = light ? 230 : 35;
            pixels[offset + 1] = light ? 230 : 70;
            pixels[offset + 2] = light ? 230 : 150;
            pixels[offset + 3] = 255;
        }
    }

    const VkDeviceSize image_size =
        static_cast<VkDeviceSize>(pixels.size());

    // --------------------------------------------------
    // 2. Create a staging buffer in CPU-accessible memory.
    // --------------------------------------------------

    VkBuffer staging_buffer = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;

    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = image_size;
    buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(
            logical_device,
            &buffer_info,
            nullptr,
            &staging_buffer) != VK_SUCCESS) {
        throw std::runtime_error(
            "Failed to create texture staging buffer");
    }

    VkMemoryRequirements staging_requirements{};
    vkGetBufferMemoryRequirements(
        logical_device,
        staging_buffer,
        &staging_requirements);

    VkMemoryAllocateInfo staging_alloc{};
    staging_alloc.sType =
        VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    staging_alloc.allocationSize =
        staging_requirements.size;
    staging_alloc.memoryTypeIndex = findMemoryType(
        staging_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &staging_alloc,
            nullptr,
            &staging_memory) != VK_SUCCESS) {
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to allocate texture staging memory");
    }

    if (vkBindBufferMemory(
            logical_device,
            staging_buffer,
            staging_memory,
            0) != VK_SUCCESS) {
        vkFreeMemory(
            logical_device, staging_memory, nullptr);
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to bind texture staging memory");
    }

    void* mapped_data = nullptr;

    if (vkMapMemory(
            logical_device,
            staging_memory,
            0,
            image_size,
            0,
            &mapped_data) != VK_SUCCESS) {
        vkFreeMemory(
            logical_device, staging_memory, nullptr);
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to map texture staging memory");
    }

    std::memcpy(
        mapped_data,
        pixels.data(),
        pixels.size());

    vkUnmapMemory(logical_device, staging_memory);

    // --------------------------------------------------
    // 3. Create the GPU image.
    // --------------------------------------------------

    VkImageCreateInfo image_info{};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent = {
        texture_width,
        texture_height,
        1
    };
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = texture_format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage =
        VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(
            logical_device,
            &image_info,
            nullptr,
            &texture_image) != VK_SUCCESS) {
        vkFreeMemory(
            logical_device, staging_memory, nullptr);
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to create texture image");
    }

    VkMemoryRequirements image_requirements{};
    vkGetImageMemoryRequirements(
        logical_device,
        texture_image,
        &image_requirements);

    VkMemoryAllocateInfo image_alloc{};
    image_alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    image_alloc.allocationSize = image_requirements.size;
    image_alloc.memoryTypeIndex = findMemoryType(
        image_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &image_alloc,
            nullptr,
            &texture_image_memory) != VK_SUCCESS) {
        vkDestroyImage(
            logical_device, texture_image, nullptr);
        texture_image = VK_NULL_HANDLE;

        vkFreeMemory(
            logical_device, staging_memory, nullptr);
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to allocate texture image memory");
    }

    if (vkBindImageMemory(
            logical_device,
            texture_image,
            texture_image_memory,
            0) != VK_SUCCESS) {
        vkFreeMemory(
            logical_device, texture_image_memory, nullptr);
        texture_image_memory = VK_NULL_HANDLE;

        vkDestroyImage(
            logical_device, texture_image, nullptr);
        texture_image = VK_NULL_HANDLE;

        vkFreeMemory(
            logical_device, staging_memory, nullptr);
        vkDestroyBuffer(
            logical_device, staging_buffer, nullptr);

        throw std::runtime_error(
            "Failed to bind texture image memory");
    }

    // --------------------------------------------------
    // 4. Record and submit the texture upload commands.
    //    This is where our new methods are used.
    // --------------------------------------------------

    VkCommandBuffer command_buffer =
        command_manager.beginSingleTimeCommands(
            logical_device);

    // Transition: UNDEFINED -> TRANSFER_DST_OPTIMAL.
    VkImageMemoryBarrier to_transfer{};
    to_transfer.sType =
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_transfer.srcAccessMask = 0;
    to_transfer.dstAccessMask =
        VK_ACCESS_TRANSFER_WRITE_BIT;
    to_transfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    to_transfer.newLayout =
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_transfer.srcQueueFamilyIndex =
        VK_QUEUE_FAMILY_IGNORED;
    to_transfer.dstQueueFamilyIndex =
        VK_QUEUE_FAMILY_IGNORED;
    to_transfer.image = texture_image;
    to_transfer.subresourceRange.aspectMask =
        VK_IMAGE_ASPECT_COLOR_BIT;
    to_transfer.subresourceRange.baseMipLevel = 0;
    to_transfer.subresourceRange.levelCount = 1;
    to_transfer.subresourceRange.baseArrayLayer = 0;
    to_transfer.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(
        command_buffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &to_transfer);

    // Copy staging buffer -> GPU image.
    VkBufferImageCopy copy_region{};
    copy_region.bufferOffset = 0;
    copy_region.bufferRowLength = 0;
    copy_region.bufferImageHeight = 0;
    copy_region.imageSubresource.aspectMask =
        VK_IMAGE_ASPECT_COLOR_BIT;
    copy_region.imageSubresource.mipLevel = 0;
    copy_region.imageSubresource.baseArrayLayer = 0;
    copy_region.imageSubresource.layerCount = 1;
    copy_region.imageOffset = {0, 0, 0};
    copy_region.imageExtent = {
        texture_width,
        texture_height,
        1
    };

    vkCmdCopyBufferToImage(
        command_buffer,
        staging_buffer,
        texture_image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copy_region);

    // Transition: TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL.
    VkImageMemoryBarrier to_shader{};
    to_shader.sType =
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_shader.srcAccessMask =
        VK_ACCESS_TRANSFER_WRITE_BIT;
    to_shader.dstAccessMask =
        VK_ACCESS_SHADER_READ_BIT;
    to_shader.oldLayout =
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_shader.newLayout =
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    to_shader.srcQueueFamilyIndex =
        VK_QUEUE_FAMILY_IGNORED;
    to_shader.dstQueueFamilyIndex =
        VK_QUEUE_FAMILY_IGNORED;
    to_shader.image = texture_image;
    to_shader.subresourceRange.aspectMask =
        VK_IMAGE_ASPECT_COLOR_BIT;
    to_shader.subresourceRange.baseMipLevel = 0;
    to_shader.subresourceRange.levelCount = 1;
    to_shader.subresourceRange.baseArrayLayer = 0;
    to_shader.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(
        command_buffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &to_shader);

    command_manager.endSingleTimeCommands(
        logical_device,
        graphics_queue,
        command_buffer);

    // The copy has completed because endSingleTimeCommands
    // waits for the graphics queue to become idle.
    vkFreeMemory(
        logical_device, staging_memory, nullptr);
    vkDestroyBuffer(
        logical_device, staging_buffer, nullptr);

    // --------------------------------------------------
    // 5. Create an image view.
    // --------------------------------------------------

    VkImageViewCreateInfo view_info{};
    view_info.sType =
        VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = texture_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = texture_format;
    view_info.subresourceRange.aspectMask =
        VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (vkCreateImageView(
            logical_device,
            &view_info,
            nullptr,
            &texture_image_view) != VK_SUCCESS) {
        throw std::runtime_error(
            "Failed to create texture image view");
    }

    // --------------------------------------------------
    // 6. Create a sampler.
    // --------------------------------------------------

    VkSamplerCreateInfo sampler_info{};
    sampler_info.sType =
        VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.addressModeU =
        VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.addressModeV =
        VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.addressModeW =
        VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor =
        VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.compareOp = VK_COMPARE_OP_ALWAYS;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.mipLodBias = 0.0f;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = 0.0f;

    if (vkCreateSampler(
            logical_device,
            &sampler_info,
            nullptr,
            &texture_sampler) != VK_SUCCESS) {
        vkDestroyImageView(
            logical_device, texture_image_view, nullptr);
        texture_image_view = VK_NULL_HANDLE;

        throw std::runtime_error(
            "Failed to create texture sampler");
    }
}

void vulkanBuffer::createVolumeTexture(
    const VkDevice& logical_device,
    const VkPhysicalDevice& physical_device,
    VulkanCommand& command_manager,
    const VkQueue& graphics_queue,
    const VolumeData& volume)
{
    if (!volume.isValid())
        throw std::runtime_error("Invalid DICOM volume data!");

    if (volume_image != VK_NULL_HANDLE)
        throw std::runtime_error("Volume texture already exists!");

    const uint32_t width  = volume.dimensions[0];
    const uint32_t height = volume.dimensions[1];
    const uint32_t depth  = volume.dimensions[2];

    const VkDeviceSize image_size =
        static_cast<VkDeviceSize>(volume.voxels.size()) * sizeof(float);

    if (width == 0 || height == 0 || depth == 0)
    {
        throw std::runtime_error("Volume dimensions must be greater than zero!");
    }

    if (volume.voxels.size() != volume.voxelCount())
    {
        throw std::runtime_error("Volume voxel count does not match its dimensions!");
    }

    VkPhysicalDeviceProperties device_properties{};
    vkGetPhysicalDeviceProperties(physical_device, &device_properties);

    if (width > device_properties.limits.maxImageDimension3D ||
        height > device_properties.limits.maxImageDimension3D ||
        depth > device_properties.limits.maxImageDimension3D)
    {
        throw std::runtime_error(
            "Volume dimensions exceed the GPU's maximum 3D image dimensions!");
    }

    constexpr VkFormat volume_format = VK_FORMAT_R32_SFLOAT;

    // Check whether this format supports the required operations.
    VkFormatProperties format_properties{};

    vkGetPhysicalDeviceFormatProperties(
        physical_device,
        volume_format,
        &format_properties);

    const VkFormatFeatureFlags required_features =
        VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
        VK_FORMAT_FEATURE_TRANSFER_DST_BIT;

    if ((format_properties.optimalTilingFeatures & required_features)
        != required_features)
    {
        throw std::runtime_error(
            "R32_SFLOAT does not support the required image operations!");
    }

    // --------------------------------------------------
    // 1. Create staging buffer.
    // --------------------------------------------------

    VkBuffer staging_buffer = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;

    VkBufferCreateInfo staging_info{};
    staging_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    staging_info.size = image_size;
    staging_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    staging_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(
            logical_device,
            &staging_info,
            nullptr,
            &staging_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create volume staging buffer!");
    }

    VkMemoryRequirements staging_requirements{};
    vkGetBufferMemoryRequirements(
        logical_device,
        staging_buffer,
        &staging_requirements);

    VkMemoryAllocateInfo staging_alloc{};
    staging_alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    staging_alloc.allocationSize = staging_requirements.size;
    staging_alloc.memoryTypeIndex = findMemoryType(
        staging_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &staging_alloc,
            nullptr,
            &staging_memory) != VK_SUCCESS)
    {
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to allocate volume staging memory!");
    }

    if (vkBindBufferMemory(
            logical_device,
            staging_buffer,
            staging_memory,
            0) != VK_SUCCESS)
    {
        vkFreeMemory(logical_device, staging_memory, nullptr);
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to bind volume staging memory!");
    }

    // --------------------------------------------------
    // 2. Copy CPU volume data into staging buffer.
    // --------------------------------------------------

    void* mapped_data = nullptr;

    if (vkMapMemory(
            logical_device,
            staging_memory,
            0,
            image_size,
            0,
            &mapped_data) != VK_SUCCESS)
    {
        vkFreeMemory(logical_device, staging_memory, nullptr);
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to map volume staging memory!");
    }

    std::memcpy(
        mapped_data,
        volume.voxels.data(),
        static_cast<size_t>(image_size));

    vkUnmapMemory(logical_device, staging_memory);

    // --------------------------------------------------
    // 3. Create 3D image.
    // --------------------------------------------------

    VkImageCreateInfo image_info{};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_3D;
    image_info.extent = {width, height, depth};
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = volume_format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage =
        VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(
            logical_device,
            &image_info,
            nullptr,
            &volume_image) != VK_SUCCESS)
    {
        vkFreeMemory(logical_device, staging_memory, nullptr);
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to create 3D volume image!");
    }

    VkMemoryRequirements image_requirements{};
    vkGetImageMemoryRequirements(
        logical_device,
        volume_image,
        &image_requirements);

    VkMemoryAllocateInfo image_alloc{};
    image_alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    image_alloc.allocationSize = image_requirements.size;
    image_alloc.memoryTypeIndex = findMemoryType(
        image_requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        physical_device);

    if (vkAllocateMemory(
            logical_device,
            &image_alloc,
            nullptr,
            &volume_image_memory) != VK_SUCCESS)
    {
        vkDestroyImage(logical_device, volume_image, nullptr);
        volume_image = VK_NULL_HANDLE;

        vkFreeMemory(logical_device, staging_memory, nullptr);
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to allocate 3D volume image memory!");
    }

    if (vkBindImageMemory(
            logical_device,
            volume_image,
            volume_image_memory,
            0) != VK_SUCCESS)
    {
        vkFreeMemory(logical_device, volume_image_memory, nullptr);
        volume_image_memory = VK_NULL_HANDLE;

        vkDestroyImage(logical_device, volume_image, nullptr);
        volume_image = VK_NULL_HANDLE;

        vkFreeMemory(logical_device, staging_memory, nullptr);
        vkDestroyBuffer(logical_device, staging_buffer, nullptr);
        throw std::runtime_error("Failed to bind 3D volume image memory!");
    }

    // --------------------------------------------------
    // 4. Transition image to transfer destination layout.
    // --------------------------------------------------

    VkCommandBuffer command_buffer =
        command_manager.beginSingleTimeCommands(logical_device);

    VkImageMemoryBarrier to_transfer{};
    to_transfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_transfer.srcAccessMask = 0;
    to_transfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_transfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    to_transfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_transfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_transfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_transfer.image = volume_image;

    to_transfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    to_transfer.subresourceRange.baseMipLevel = 0;
    to_transfer.subresourceRange.levelCount = 1;
    to_transfer.subresourceRange.baseArrayLayer = 0;
    to_transfer.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(
        command_buffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &to_transfer);

    // --------------------------------------------------
    // 5. Copy staging buffer into 3D image.
    // --------------------------------------------------

    VkBufferImageCopy copy_region{};
    copy_region.bufferOffset = 0;
    copy_region.bufferRowLength = 0;
    copy_region.bufferImageHeight = 0;
    copy_region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy_region.imageSubresource.mipLevel = 0;
    copy_region.imageSubresource.baseArrayLayer = 0;
    copy_region.imageSubresource.layerCount = 1;
    copy_region.imageOffset = {0, 0, 0};
    copy_region.imageExtent = {width, height, depth};

    vkCmdCopyBufferToImage(
        command_buffer,
        staging_buffer,
        volume_image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copy_region);

    // --------------------------------------------------
    // 6. Transition image to shader-readable layout.
    // --------------------------------------------------

    VkImageMemoryBarrier to_shader{};
    to_shader.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_shader.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_shader.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    to_shader.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_shader.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    to_shader.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_shader.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_shader.image = volume_image;

    to_shader.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    to_shader.subresourceRange.baseMipLevel = 0;
    to_shader.subresourceRange.levelCount = 1;
    to_shader.subresourceRange.baseArrayLayer = 0;
    to_shader.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(
        command_buffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &to_shader);

    command_manager.endSingleTimeCommands(
        logical_device,
        graphics_queue,
        command_buffer);

    // Upload is complete; staging resources are no longer needed.
    vkFreeMemory(logical_device, staging_memory, nullptr);
    vkDestroyBuffer(logical_device, staging_buffer, nullptr);

    // --------------------------------------------------
    // 7. Create 3D image view.
    // --------------------------------------------------

    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = volume_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_3D;
    view_info.format = volume_format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (vkCreateImageView(
            logical_device,
            &view_info,
            nullptr,
            &volume_image_view) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create 3D volume image view!");
    }

    // --------------------------------------------------
    // 8. Create sampler.
    // --------------------------------------------------

    const bool linear_filter_supported =
        (format_properties.optimalTilingFeatures &
         VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0;

    VkSamplerCreateInfo sampler_info{};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter =
        linear_filter_supported ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sampler_info.minFilter =
        linear_filter_supported ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;

    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;

    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.compareOp = VK_COMPARE_OP_ALWAYS;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = 0.0f;

    if (vkCreateSampler(
            logical_device,
            &sampler_info,
            nullptr,
            &volume_sampler) != VK_SUCCESS)
    {
        vkDestroyImageView(logical_device, volume_image_view, nullptr);
        volume_image_view = VK_NULL_HANDLE;
        throw std::runtime_error("Failed to create 3D volume sampler!");
    }
}

void vulkanBuffer::updateVolumeDescriptor(const VkDevice& logical_device)
{
    if (descriptor_set == VK_NULL_HANDLE)
        throw std::runtime_error("Descriptor set has not been created!");

    if (volume_image_view == VK_NULL_HANDLE ||
        volume_sampler == VK_NULL_HANDLE)
    {
        throw std::runtime_error("Volume texture is not ready!");
    }

    VkDescriptorImageInfo image_info{};
    image_info.sampler = volume_sampler;
    image_info.imageView = volume_image_view;
    image_info.imageLayout =
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = descriptor_set;
    write.dstBinding = 1;
    write.dstArrayElement = 0;
    write.descriptorCount = 1;
    write.descriptorType =
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image_info;

    qDebug() << "Updating volume descriptor:";
    qDebug() << "Descriptor set:" << descriptor_set;
    qDebug() << "Volume image view:" << volume_image_view;
    qDebug() << "Volume sampler:" << volume_sampler;

    vkUpdateDescriptorSets(
        logical_device,
        1,
        &write,
        0,
        nullptr);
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
