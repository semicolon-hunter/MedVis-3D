#ifndef VULKANCOMMAND_H
#define VULKANCOMMAND_H

// Command buffers

#include "structs.h"

#include <Vulkan/vulkan.h>
#include <stdexcept>

class VulkanCommand
{
public:
    VulkanCommand();

    void createCommandPool(const VkDevice&           logical_device,
                           const QueueFamilyIndices& indices);

    void createCommandBuffer(const VkDevice& logical_device);

    void recordCommandBuffer(const VkFramebuffer&   framebuffer,
                             const VkRenderPass&    render_pass,
                             const VkExtent2D&      swapchain_extent,
                             const VkPipeline&      graphics_pipeline,
                             const VkPipelineLayout& pipeline_layout,
                             const VkBuffer&        vertex_buffer,
                             const VkBuffer&        index_buffer,
                             const VkDescriptorSet& descriptor_set,
                             uint32_t               index_count);

    VkCommandBuffer beginSingleTimeCommands(const VkDevice& logical_device);

    void endSingleTimeCommands(const VkDevice& logical_device,
                               const VkQueue& graphics_queue,
                               VkCommandBuffer command_buffer);

    VkCommandBuffer getCommandBuffer() const noexcept {return command_buffer;}

    void cleanup(const VkDevice& logical_device);

private:
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
};

#endif // VULKANCOMMAND_H
