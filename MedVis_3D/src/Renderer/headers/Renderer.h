#ifndef RENDERER_H
#define RENDERER_H

// Main renderer

#include <Vulkan/vulkan.h>
#include <stdexcept>

class Renderer
{
public:
    void createRenderPass(const VkDevice& logical_device,
                          const VkFormat& swapchain_image_format,
                          const VkFormat& depth_format);

    VkRenderPass getRenderPass() const noexcept {return render_pass;}
    VkSemaphore getImageAvailableSemaphore() const noexcept {return image_available_semaphore;}
    VkSemaphore getFinishedSemaphore() const noexcept {return render_finished_semaphore;}
    VkFence getInFlightFence() const noexcept {return in_flight_fence;}

    void CreateSyncObjects(const VkDevice& logical_device);
    void cleanup(const VkDevice& logical_device);

private:
    VkRenderPass render_pass;

    VkSemaphore image_available_semaphore;
    VkSemaphore render_finished_semaphore;
    VkFence     in_flight_fence;
};

#endif // RENDERER_H

