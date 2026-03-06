#include "../headers/vulkanswapchain.h"

void VulkanSwapchain::cleanup(const VkDevice& logical_device)
{
    for (auto image_view : swapchain_image_view)
        vkDestroyImageView(logical_device, image_view, nullptr);

    vkDestroySwapchainKHR(logical_device, swapchain, nullptr);
}

bool VulkanSwapchain::createSwapChain(uint32_t width,
                                      uint32_t height,
                                      const QueueFamilyIndices& indices,
                                      const VkDevice& logical_device,
                                      const VkPhysicalDevice &physical_device,
                                      const VkSurfaceKHR& surface)
{
    SwapChainSupportDetails support_details = querySwapChainSupport(physical_device, surface);
    VkSurfaceFormatKHR surface_format = chooseSwapSurfaceFormat(support_details.formats);
    VkPresentModeKHR present_mode = chooseSwapPresentMode(support_details.present_modes);
    VkExtent2D extent = chooseSwapExtent(support_details.capabilities, width, height);

    swapchain_image_format = surface_format.format;
    swapchain_extent = extent;

    uint32_t image_count = support_details.capabilities.minImageCount + 1;
    if (support_details.capabilities.maxImageCount > 0 && image_count > support_details.capabilities.maxImageCount)
    {
        image_count = support_details.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface = surface;
    create_info.minImageCount = image_count;
    create_info.imageFormat = surface_format.format;
    create_info.imageColorSpace = surface_format.colorSpace;
    create_info.imageExtent = extent;
    create_info.imageArrayLayers = 1;
    create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    uint32_t queueFamilyIndices[] =  { indices.graphicsFamily.value(), indices.presentFamily.value() };

    if (indices.graphicsFamily != indices.presentFamily)
    {
        create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = 2;
        create_info.pQueueFamilyIndices = queueFamilyIndices;
    }
    else
    {
        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        create_info.queueFamilyIndexCount = 0;
        create_info.pQueueFamilyIndices = nullptr;
    }

    create_info.preTransform = support_details.capabilities.currentTransform;
    create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode = present_mode;
    create_info.clipped = VK_TRUE;
    create_info.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(logical_device, &create_info, nullptr, &swapchain) != VK_SUCCESS)
    {
        return false;
    }

    uint32_t imageCount = 0;
    vkGetSwapchainImagesKHR(logical_device, swapchain, &imageCount, nullptr);
    swapchain_images.resize(imageCount);
    vkGetSwapchainImagesKHR(logical_device, swapchain, &imageCount, swapchain_images.data());

    return true;
}

void VulkanSwapchain::createImageViews(const VkDevice& logical_device)
{
    swapchain_image_view.resize(swapchain_images.size());
    for(size_t i = 0; i < swapchain_images.size(); i++)
    {
        VkImageViewCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        create_info.image = swapchain_images[i];
        create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        create_info.format = swapchain_image_format;

        create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        create_info.subresourceRange.baseMipLevel = 0;
        create_info.subresourceRange.baseArrayLayer = 0;
        create_info.subresourceRange.levelCount = 1;
        create_info.subresourceRange.layerCount = 1;

        if (vkCreateImageView(logical_device, &create_info, nullptr, &swapchain_image_view[i]))
        {
            throw std::runtime_error("failed to create image views!");
        }
    }
}

SwapChainSupportDetails VulkanSwapchain::querySwapChainSupport(const VkPhysicalDevice &physical_device,
                                                               VkSurfaceKHR surface) const
{
    SwapChainSupportDetails details;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &details.capabilities);

    uint32_t format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, nullptr);

    if (format_count != 0)
    {
        details.formats.resize(format_count);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &format_count, details.formats.data());
    }

    uint32_t present_mode_count;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, nullptr);

    if (present_mode_count != 0)
    {
        details.present_modes.resize(present_mode_count);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_mode_count, details.present_modes.data());
    }

    return details;
}

VkSurfaceFormatKHR VulkanSwapchain::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &avalilable_format) const
{
    for (const auto& available_format : avalilable_format)
    {
        if (available_format.format == VK_FORMAT_B8G8R8A8_SRGB &&
            available_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            return available_format;
        }
    }
    return avalilable_format[0];
}

VkPresentModeKHR VulkanSwapchain::chooseSwapPresentMode(const std::vector<VkPresentModeKHR> &available_present_modes) const
{
    for (const auto& availablePresentMode : available_present_modes)
    {
        if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR)
        {
            return availablePresentMode;
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanSwapchain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR &surface_capabilities, uint32_t width, uint32_t height) const
{
    if (surface_capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
    {
        return surface_capabilities.currentExtent;
    }
    else
    {
        VkExtent2D actual_extent = {
            width,
            height
        };
        actual_extent.width = std::clamp(
            actual_extent.width,
            surface_capabilities.minImageExtent.width,
            surface_capabilities.maxImageExtent.width
            );
        actual_extent.height = std::clamp(
            actual_extent.height,
            surface_capabilities.minImageExtent.height,
            surface_capabilities.maxImageExtent.height
            );

        return actual_extent;
    }
}
