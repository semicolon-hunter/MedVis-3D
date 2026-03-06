#ifndef VULKANBUFFER_H
#define VULKANBUFFER_H

// Buffer management

#include "structs.h"

#include <Vulkan/vulkan.h>
#include <vector>
#include <stdexcept>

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
                            const VkPhysicalDevice& physical_device);

    VkBuffer getVertexBuffer() const noexcept {return vertex_buffer;}
    VkFramebuffer getSwapchainFrameBuffer(int image_index) const noexcept {return swapchain_frame_buffers[image_index];}

private:
    uint32_t findMemoryType(uint32_t typeFilter,
                            VkMemoryPropertyFlags properties,
                            const VkPhysicalDevice& physicalDevice);

    std::vector<VkFramebuffer> swapchain_frame_buffers;

    VkBuffer vertex_buffer = VK_NULL_HANDLE;
    VkDeviceMemory vertex_buffer_memory = VK_NULL_HANDLE;
};

#endif // VULKANBUFFER_H
