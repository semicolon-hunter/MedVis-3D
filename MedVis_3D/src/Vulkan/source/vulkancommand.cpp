#include "../headers/vulkancommand.h"

#include <QDebug>

VulkanCommand::VulkanCommand() {}

void VulkanCommand::createCommandPool(const VkDevice &logical_device,
                                      const QueueFamilyIndices& indices)
{
    VkCommandPoolCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    create_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    create_info.queueFamilyIndex = indices.graphicsFamily.value();

    if (vkCreateCommandPool(logical_device, &create_info, nullptr, &command_pool) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to create command pool!");
    }
}

void VulkanCommand::createCommandBuffer(const VkDevice& logical_device)
{
    if (command_pool == VK_NULL_HANDLE)
    {
        throw std::runtime_error("Command pool has not been created!");
    }

    VkCommandBufferAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.commandPool = command_pool;
    alloc_info.commandBufferCount = 1;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    if (vkAllocateCommandBuffers(
            logical_device,
            &alloc_info,
            &command_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to allocate command buffer!");
    }
}

void VulkanCommand::recordCommandBuffer(const VkFramebuffer& framebuffer,
                                        const VkRenderPass& render_pass,
                                        const VkExtent2D& swapchain_extent,
                                        const VkPipeline& graphics_pipeline,
                                        const VkPipelineLayout& pipeline_layout,
                                        const VkBuffer& vertex_buffer,
                                        const VkBuffer& index_buffer,
                                        const VkDescriptorSet& descriptor_set,
                                        uint32_t index_count)
{
    VkCommandBufferBeginInfo begin_info{};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = 0;

    if (vkBeginCommandBuffer(command_buffer, &begin_info) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to begin recording command buffer!");
    }

    VkClearValue clear_values[2]{};

    // Attachment 0: color
    clear_values[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};

    // Attachment 1: depth
    clear_values[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo render_pass_info{};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render_pass_info.renderPass = render_pass;
    render_pass_info.framebuffer = framebuffer;
    render_pass_info.renderArea.offset = {0, 0};
    render_pass_info.renderArea.extent = swapchain_extent;
    render_pass_info.clearValueCount = 2;
    render_pass_info.pClearValues = clear_values;

    vkCmdBeginRenderPass(command_buffer, &render_pass_info, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphics_pipeline);
    vkCmdBindDescriptorSets(command_buffer,
                            VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipeline_layout,
                            0,
                            1,
                            &descriptor_set,
                            0,
                            nullptr);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(swapchain_extent.width);
    viewport.height = static_cast<float>(swapchain_extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(command_buffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.extent = swapchain_extent;
    scissor.offset = {0, 0};
    vkCmdSetScissor(command_buffer, 0, 1, &scissor);

    VkBuffer vertex_buffers[] = {vertex_buffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(command_buffer, 0, 1, vertex_buffers, offsets);
    vkCmdBindIndexBuffer(command_buffer, index_buffer, 0, VK_INDEX_TYPE_UINT32);

    qDebug() << "DrawIndexed called. Index count:" << index_count;

    vkCmdDrawIndexed(
        command_buffer,
        index_count,
        1,
        0,
        0,
        0
        );

    vkCmdEndRenderPass(command_buffer);

    if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer!");
    }
}

VkCommandBuffer VulkanCommand::beginSingleTimeCommands(
    const VkDevice& logical_device)
{
    if (command_pool == VK_NULL_HANDLE)
    {
        throw std::runtime_error("Command pool has not been created!");
    }

    VkCommandBufferAllocateInfo alloc_info{};
    alloc_info.sType =
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = command_pool;
    alloc_info.commandBufferCount = 1;

    VkCommandBuffer cmd = VK_NULL_HANDLE;

    if (vkAllocateCommandBuffers(
            logical_device,
            &alloc_info,
            &cmd) != VK_SUCCESS)
    {
        throw std::runtime_error(
            "Failed to allocate one-time command buffer!");
    }

    VkCommandBufferBeginInfo begin_info{};
    begin_info.sType =
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags =
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    if (vkBeginCommandBuffer(cmd, &begin_info) != VK_SUCCESS)
    {
        vkFreeCommandBuffers(
            logical_device, command_pool, 1, &cmd);

        throw std::runtime_error(
            "Failed to begin one-time command buffer!");
    }

    return cmd;
}

void VulkanCommand::endSingleTimeCommands(
    const VkDevice& logical_device,
    const VkQueue& graphics_queue,
    VkCommandBuffer cmd)
{
    if (vkEndCommandBuffer(cmd) != VK_SUCCESS)
    {
        vkFreeCommandBuffers(
            logical_device, command_pool, 1, &cmd);

        throw std::runtime_error(
            "Failed to end one-time command buffer!");
    }

    VkSubmitInfo submit_info{};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &cmd;

    if (vkQueueSubmit(
            graphics_queue, 1, &submit_info, VK_NULL_HANDLE)
        != VK_SUCCESS)
    {
        vkFreeCommandBuffers(
            logical_device, command_pool, 1, &cmd);

        throw std::runtime_error(
            "Failed to submit one-time command buffer!");
    }

    if (vkQueueWaitIdle(graphics_queue) != VK_SUCCESS)
    {
        // Do not free a command buffer while its execution
        // status is unknown.
        throw std::runtime_error(
            "Failed to wait for graphics queue!");
    }

    vkFreeCommandBuffers(
        logical_device, command_pool, 1, &cmd);
}

void VulkanCommand::cleanup(const VkDevice &logical_device)
{
    if (command_pool != VK_NULL_HANDLE)
    {
        vkDestroyCommandPool(logical_device, command_pool, nullptr);
        command_pool = VK_NULL_HANDLE;
    }
}
