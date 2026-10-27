#ifndef VULKANPIPELINE_H
#define VULKANPIPELINE_H

// Graphics/Compute pipelines

#include "structs.h"

#include <Vulkan/vulkan.h>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <glm/glm.hpp>

class VulkanPipeline
{
public:
    VulkanPipeline();

    void createGraphicsPipeline(const VkRenderPass& render_pass,
                                const std::vector<VkImageView>& swapchain_image_view,
                                const VkExtent2D& swapchain_extent,
                                const VkDevice &logical_device);

    void createDescriptorSetLayout(const VkDevice& logical_device);

    VkPipeline getGraphicsPipeline() const noexcept {return graphics_pipeline;}
    VkDescriptorSetLayout getDescriptorSetLayout() const noexcept {return descriptor_set_layout;}
    VkPipelineLayout getPipelineLayout() const noexcept {return pipeline_layout;}

    void cleanup(const VkDevice& logical_device);

private:
    std::vector<char> readFile(const std::string& filename);
    VkShaderModule createShaderModule(const std::vector<char>& shader_code, const VkDevice& logical_device);

    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline graphics_pipeline = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptor_set_layout = VK_NULL_HANDLE;
};

#endif // VULKANPIPELINE_H
