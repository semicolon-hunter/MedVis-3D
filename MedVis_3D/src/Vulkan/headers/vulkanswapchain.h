#ifndef VULKANSWAPCHAIN_H
#define VULKANSWAPCHAIN_H

// Swap chain management

#include "../../ui/headers/vulkanrenderwindow.h"
#include "../../Vulkan/headers/structs.h"

#include <Vulkan/vulkan.h>
#include <vector>

struct SwapChainSupportDetails
{
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> present_modes;
};

class VulkanSwapchain
{
public:
    VulkanSwapchain(){};

    bool createSwapChain(uint32_t width,
                         uint32_t height,
                         const QueueFamilyIndices& indices,
                         const VkDevice& logical_device,
                         const VkPhysicalDevice &physical_device,
                         const VkSurfaceKHR& surface);

    void cleanup(const VkDevice& logical_device);
    bool recreateSwapChain(uint32_t width, uint32_t height);
    void createImageViews(const VkDevice& logical_device);

    VkSwapchainKHR getSwapchain() const { return swapchain; }
    const std::vector<VkImageView>& getSwapchainImageViews() const { return swapchain_image_view; }
    VkFormat getSwapchainImageFormat() const { return swapchain_image_format; }
    VkExtent2D getSwapchainExtent() const { return swapchain_extent; }
    uint32_t getSwapchainImageCount() const { return static_cast<uint32_t>(swapchain_images.size()); }

private:
    SwapChainSupportDetails querySwapChainSupport(const VkPhysicalDevice& physical_device, VkSurfaceKHR surface) const;
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& avalilable_format) const;
    VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& available_present_modes) const;
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& surface_capabilities, uint32_t width, uint32_t height) const;

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;

    std::vector<VkImage> swapchain_images;
    std::vector<VkImageView> swapchain_image_view;
    VkFormat swapchain_image_format;
    VkColorSpaceKHR swapchain_color_space;
    VkExtent2D swapchain_extent;
};

#endif // VULKANSWAPCHAIN_H
