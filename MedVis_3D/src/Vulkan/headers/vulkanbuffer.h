#ifndef VULKANBUFFER_H
#define VULKANBUFFER_H

// Buffer management

#include "structs.h"
#include "vulkancommand.h"
#include "../../Medical/headers/VolumeData.h"

#include <Vulkan/vulkan.h>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include <array>

class VulkanCommand;

class vulkanBuffer
{
public:
    vulkanBuffer();
    ~vulkanBuffer();

    void cleanup(const VkDevice &logical_device);

    void createFrameBuffers(const VkRenderPass& render_pass,
                            const std::vector<VkImageView>& swapchain_image_view,
                            const VkExtent2D& swapchain_extent,
                            const VkDevice &logical_device);

    void createVertexBuffer(const VkDevice &logical_device,
                            const VkPhysicalDevice& physical_device,
                            const std::vector<Vertex>& vertices);

    void createIndexBuffer( const VkDevice& logical_device,
                            const VkPhysicalDevice& physical_device,
                            const std::vector<uint32_t>& indices);

    void createUniformBuffer(const VkDevice& logical_device,
                             const VkPhysicalDevice& physical_device);

    void updateUniformBuffer(const VkDevice& logical_device,
                             const UniformBufferObject& ubo);

    void createDescriptorPool(const VkDevice& logical_device);
    void createDescriptorSet( const VkDevice& logical_device,
                             VkDescriptorSetLayout descriptor_set_layout);

    VkFormat findDepthFormat(const VkPhysicalDevice& physical_device);
    void createDepthResources(const VkDevice& logical_device,
                              const VkPhysicalDevice& physical_device,
                              const VkExtent2D& swapchain_extent);

    void createTexture(const VkDevice& logical_device,
                       const VkPhysicalDevice& physical_device,
                       VulkanCommand& command_manager,
                       const VkQueue& graphics_queue);

    void createVolumeTexture(const VkDevice& logical_device,
                             const VkPhysicalDevice& physical_device,
                             VulkanCommand& command_manager,
                             const VkQueue& graphics_queue,
                             const VolumeData& volume);

    void updateVolumeDescriptor(const VkDevice& logical_device);

    VkBuffer getVertexBuffer() const noexcept {return vertex_buffer;}
    VkBuffer getIndexBuffer() const noexcept {return index_buffer;}
    VkFramebuffer getSwapchainFrameBuffer(int image_index) const noexcept {return swapchain_frame_buffers[image_index];}
    VkDescriptorSet getDescriptorSet() const noexcept {return descriptor_set;}

private:
    uint32_t findMemoryType(uint32_t typeFilter,
                            VkMemoryPropertyFlags properties,
                            const VkPhysicalDevice& physicalDevice);

    std::vector<VkFramebuffer> swapchain_frame_buffers;

    VkBuffer vertex_buffer = VK_NULL_HANDLE;
    VkDeviceMemory vertex_buffer_memory = VK_NULL_HANDLE;

    VkBuffer index_buffer = VK_NULL_HANDLE;
    VkDeviceMemory index_buffer_memory = VK_NULL_HANDLE;

    VkBuffer uniform_buffer = VK_NULL_HANDLE;
    VkDeviceMemory uniform_buffer_memory = VK_NULL_HANDLE;

    VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
    VkDescriptorSet descriptor_set = VK_NULL_HANDLE;

    VkImage depth_image = VK_NULL_HANDLE;
    VkDeviceMemory depth_image_memory = VK_NULL_HANDLE;
    VkImageView depth_image_view = VK_NULL_HANDLE;
    VkFormat depth_format = VK_FORMAT_UNDEFINED;

    VkImage texture_image = VK_NULL_HANDLE;
    VkDeviceMemory texture_image_memory = VK_NULL_HANDLE;
    VkImageView texture_image_view = VK_NULL_HANDLE;
    VkSampler texture_sampler = VK_NULL_HANDLE;

    VkImage volume_image = VK_NULL_HANDLE;
    VkDeviceMemory volume_image_memory = VK_NULL_HANDLE;
    VkImageView volume_image_view = VK_NULL_HANDLE;
    VkSampler volume_sampler = VK_NULL_HANDLE;
};

#endif // VULKANBUFFER_H
