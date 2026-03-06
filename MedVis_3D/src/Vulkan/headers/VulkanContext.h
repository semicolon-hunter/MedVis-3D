#ifndef VULKANCONTEXT_H
#define VULKANCONTEXT_H

// Ядро: instance, device, queues

#include <Vulkan/vulkan.h>
#include <vector>
#include <optional>
#include <QVulkanInstance>
#include <QWindow>

#include "structs.h"

class VulkanContext
{
public:
    VulkanContext();
    ~VulkanContext();

    bool initialize(QWindow* window, uint32_t width, uint32_t height);
    void cleanup();

    VkInstance getInstance() const { return instance; }
    VkPhysicalDevice getPhysicalDevice() const { return physicalDevice; }
    VkDevice getLogicalDevice() const { return logicalDevice; }
    VkQueue getGraphicsQueue() const { return graphicsQueue; }
    VkQueue getPresentQueue() const { return presentQueue; }
    VkQueue getComputeQueue() const { return computeQueue; }
    VkSurfaceKHR getSurface() const { return surface; }
    const QueueFamilyIndices& getQueueFamilies() const { return queueFamilies; }

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;
    VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates,
                                 VkImageTiling tiling,
                                 VkFormatFeatureFlags features) const;

private:
    bool createInstance();
    bool setupDebugMessenger();
    bool createSurface(QWindow* window);
    bool pickPhysicalDevice();
    bool createLogicalDevice();

    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) const;
    bool checkDeviceExtensionSupport(VkPhysicalDevice device) const;
    bool isDeviceSuitable(VkPhysicalDevice device) const;
    int rateDeviceSuitability(VkPhysicalDevice device) const;

    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void* pUserData);

    QVulkanInstance qtVulkanInstance;

    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice logicalDevice = VK_NULL_HANDLE;

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    VkQueue computeQueue = VK_NULL_HANDLE;

    QueueFamilyIndices queueFamilies;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;

    // Device extensions only (surface is an instance extension, Qt will add it automatically)
    const std::vector<const char*> deviceExtensions =
    {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

#ifdef NDEBUG
    const bool enableValidationLayers = false;
#else
    const bool enableValidationLayers = true;
#endif
};

#endif // VULKANCONTEXT_H
