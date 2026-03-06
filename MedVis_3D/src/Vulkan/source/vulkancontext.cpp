#include "../headers/vulkancontext.h"
#include <QVulkanFunctions>
#include <QDebug>

VulkanContext::VulkanContext() {}

VulkanContext::~VulkanContext() {}

bool VulkanContext::initialize(QWindow* window, uint32_t width, uint32_t height)
{
    if (!createInstance())
    {
        return false;
    }

    window->setVulkanInstance(&qtVulkanInstance);

    if (!createSurface(window))
    {
        return false;
    }

    if (enableValidationLayers && !setupDebugMessenger())
    {
        return false;
    }

    if (!pickPhysicalDevice())
    {
        return false;
    }

    if (!createLogicalDevice())
    {
        return false;
    }

    return true;
}

bool VulkanContext::createInstance()
{
    try
    {
        qtVulkanInstance.setApiVersion(QVersionNumber(1, 3));
    }
    catch (const std::exception& e)
    {
        qCritical() <<"Error occured with setApiVersion(" << e.what();
    }

    if (enableValidationLayers)
    {
        qtVulkanInstance.setLayers({"VK_LAYER_KHRONOS_validation"});
    }

    if (enableValidationLayers)
    {
        qtVulkanInstance.setExtensions(
            QByteArrayList() << VK_EXT_DEBUG_UTILS_EXTENSION_NAME
            );
    }

    if (!qtVulkanInstance.create())
    {
        throw std::runtime_error("Failed to create QVulkanInstance!");
    }

    instance = qtVulkanInstance.vkInstance();

    return true;
}

bool VulkanContext::setupDebugMessenger()
{
    if (!enableValidationLayers) return true;

    VkDebugUtilsMessengerCreateInfoEXT createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

    createInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

    createInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

    createInfo.pfnUserCallback = debugCallback;
    createInfo.pUserData = nullptr;

    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");

    if (func == nullptr)
    {
        qWarning() << "Failed to load vkCreateDebugUtilsMessengerEXT function!";
        return false;
    }

    if (func(instance, &createInfo, nullptr, &debugMessenger) != VK_SUCCESS)
    {
        qWarning() << "Failed to set up debug messenger!";
        return false;
    }

    qDebug() << "Vulkan validation layers enabled";
    return true;
}

bool VulkanContext::createSurface(QWindow* window)
{
    if (!window)
    {
        throw std::runtime_error("Window is null!");
    }

    surface = QVulkanInstance::surfaceForWindow(window);

    if (surface == VK_NULL_HANDLE)
    {
        throw std::runtime_error("Failed to create window surface!");
    }

    return true;
}

bool VulkanContext::pickPhysicalDevice()
{
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (deviceCount == 0)
    {
        qFatal() << "Failed to find GPUs with Vulkan support!";
    }
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

    std::map<int, VkPhysicalDevice> rankedDevices;

    for (const auto& device : devices)
    {
        if (isDeviceSuitable(device))
        {
            int score = rateDeviceSuitability(device);
            rankedDevices.insert(std::make_pair(score, device));
        }
    }

    if (rankedDevices.empty())
    {
        throw std::runtime_error("Failed to find a suitable GPU!");
    }

    physicalDevice = rankedDevices.rbegin()->second;
    queueFamilies = findQueueFamilies(physicalDevice);

    VkPhysicalDeviceProperties deviceProperties;
    vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);

    VkPhysicalDeviceMemoryProperties deviceMemoryProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &deviceMemoryProperties);

    qDebug() << "Selected GPU:" << deviceProperties.deviceName;
    qDebug() << "GPU Type:" << (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? "Discrete" :
                                    deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? "Integrated" : "Other");
    qDebug() << "Vulkan API Version:" << VK_VERSION_MAJOR(deviceProperties.apiVersion)
             << "." << VK_VERSION_MINOR(deviceProperties.apiVersion);

    VkDeviceSize totalMemory = 0;
    for (uint32_t i = 0; i < deviceMemoryProperties.memoryHeapCount; i++)
    {
        if (deviceMemoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
        {
            totalMemory += deviceMemoryProperties.memoryHeaps[i].size;
        }
    }
    qDebug() << "VRAM:" << (totalMemory / 1024 / 1024) << "MB";

    return true;
}

bool VulkanContext::createLogicalDevice()
{
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    std::set<uint32_t> uniqueQueueFamilies = {
        queueFamilies.graphicsFamily.value(),
        queueFamilies.presentFamily.value(),
        queueFamilies.computeFamily.value()
    };

    float queuePriority = 1.0f;
    for (uint32_t queueFamily : uniqueQueueFamilies)
    {
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamily;
        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(queueCreateInfo);
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE;
    deviceFeatures.fillModeNonSolid = VK_TRUE;

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();

    static const std::vector<const char*> validationLayers =
    {
        "VK_LAYER_KHRONOS_validation"
    };

    if (enableValidationLayers)
    {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }
    else
    {
        createInfo.enabledLayerCount = 0;
    }

    if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &logicalDevice) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create logical device!");
    }

    vkGetDeviceQueue(logicalDevice, queueFamilies.graphicsFamily.value(), 0, &graphicsQueue);
    vkGetDeviceQueue(logicalDevice, queueFamilies.presentFamily.value(), 0, &presentQueue);
    vkGetDeviceQueue(logicalDevice, queueFamilies.computeFamily.value(), 0, &computeQueue);

    return true;
}

bool VulkanContext::checkDeviceExtensionSupport(VkPhysicalDevice device) const
{
    uint32_t extensionCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    for (const char* requiredExtension : deviceExtensions)
    {
        bool found = false;
        for (const auto& extension : availableExtensions)
        {
            if (strcmp(requiredExtension, extension.extensionName) == 0)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            return false;
        }
    }

    return true;
}

bool VulkanContext::isDeviceSuitable(VkPhysicalDevice device) const
{
    QueueFamilyIndices indices = findQueueFamilies(device);
    bool extensionsSupported = checkDeviceExtensionSupport(device);

    bool swapChainAdequate = false;
    if (extensionsSupported)
    {
        uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

        swapChainAdequate = formatCount > 0 && presentModeCount > 0;
    }

    VkPhysicalDeviceFeatures supportedFeatures;
    vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

    VkPhysicalDeviceProperties deviceProperties;
    vkGetPhysicalDeviceProperties(device, &deviceProperties);

    bool meetsMinimumRequirements =
        indices.IsComplete() &&
        extensionsSupported &&
        swapChainAdequate &&
        supportedFeatures.samplerAnisotropy &&
        supportedFeatures.fillModeNonSolid &&
        deviceProperties.limits.maxImageDimension3D >= 2048 &&
        deviceProperties.limits.maxMemoryAllocationCount >= 4096;

    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(device, &memProperties);

    VkDeviceSize totalVRAM = 0;
    for (uint32_t i = 0; i < memProperties.memoryHeapCount; i++)
    {
        if (memProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
        {
            totalVRAM += memProperties.memoryHeaps[i].size;
        }
    }

    const VkDeviceSize MIN_VRAM = 2ULL * 1024 * 1024 * 1024;
    bool hasEnoughMemory = totalVRAM >= MIN_VRAM;

    if (!hasEnoughMemory)
    {
        qWarning() << "Device" << deviceProperties.deviceName
                   << "has insufficient VRAM:" << (totalVRAM / 1024 / 1024) << "MB (minimum 2048 MB)";
    }

    return meetsMinimumRequirements && hasEnoughMemory;
}

int VulkanContext::rateDeviceSuitability(VkPhysicalDevice device) const
{
    VkPhysicalDeviceProperties physicalProperties;
    VkPhysicalDeviceFeatures deviceFeatures;
    VkPhysicalDeviceMemoryProperties memoryProperties;

    vkGetPhysicalDeviceProperties(device, &physicalProperties);
    vkGetPhysicalDeviceFeatures(device, &deviceFeatures);
    vkGetPhysicalDeviceMemoryProperties(device, &memoryProperties);

    int score = 0;

    if (physicalProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
    {
        score += 10000;
    }
    else if (physicalProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
    {
        score += 1000;
    }

    VkDeviceSize totalMemory = 0;
    for (uint32_t i = 0; i < memoryProperties.memoryHeapCount; i++)
    {
        if (memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
        {
            totalMemory += memoryProperties.memoryHeaps[i].size;
        }
    }
    score += static_cast<int>(totalMemory / (1024 * 1024));

    if (deviceFeatures.geometryShader)
    {
        score += 500;
    }
    if (deviceFeatures.tessellationShader)
    {
        score += 300;
    }
    if (deviceFeatures.samplerAnisotropy)
    {
        score += 200;
    }
    if (deviceFeatures.shaderFloat64)
    {
        score += 400;
    }
    if (deviceFeatures.fillModeNonSolid)
    {
        score += 100;
    }
    if (deviceFeatures.wideLines)
    {
        score += 50;
    }

    score += physicalProperties.limits.maxImageDimension3D / 100;

    qDebug() << "Score for " << physicalProperties.deviceName << " is " << score << "\n";
    return score;
}

VKAPI_ATTR VkBool32 VKAPI_CALL VulkanContext::debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData)
{
    QString typeStr;
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT)
        typeStr += "[GENERAL] ";
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
        typeStr += "[VALIDATION] ";
    if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
        typeStr += "[PERFORMANCE] ";

    QString message = typeStr + QString::fromUtf8(pCallbackData->pMessage);

    switch (messageSeverity)
    {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
        qDebug().noquote() << "[VULKAN VERBOSE]" << message;
        break;

    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        qInfo().noquote() << "[VULKAN INFO]" << message;
        break;

    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        qWarning().noquote() << "[VULKAN WARNING]" << message;
        break;

    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        qCritical().noquote() << "[VULKAN ERROR]" << message;
        break;

    default:
        qDebug().noquote() << "[VULKAN]" << message;
        break;
    }

    return VK_FALSE;
}

QueueFamilyIndices VulkanContext::findQueueFamilies(VkPhysicalDevice device) const
{
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    int i = 0;
    for (const auto& queueFamily : queueFamilies)
    {
        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
        {
            indices.graphicsFamily = i;
        }

        if (queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT)
        {
            indices.computeFamily = i;
        }

        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);

        if (presentSupport)
        {
            indices.presentFamily = i;
        }

        if (indices.IsComplete())
        {
            break;
        }

        i++;
    }

    return indices;
}

void VulkanContext::cleanup()
{
    qDebug() << "VulkanContext::cleanup - start";

    if (debugMessenger != VK_NULL_HANDLE)
    {
        qDebug() << "cleanup: destroying debug messenger";
        auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func != nullptr)
        {
            func(instance, debugMessenger, nullptr);
        }
        debugMessenger = VK_NULL_HANDLE;
    }

    if (logicalDevice != VK_NULL_HANDLE)
    {
        qDebug() << "cleanup: destroying logical device";
        vkDestroyDevice(logicalDevice, nullptr);
        logicalDevice = VK_NULL_HANDLE;
    }

    if (surface != VK_NULL_HANDLE)
    {
        qDebug() << "cleanup: destroying surface";
        vkDestroySurfaceKHR(instance, surface, nullptr);
        surface = VK_NULL_HANDLE;
    }

    if (instance != VK_NULL_HANDLE)
    {
        qDebug() << "cleanup: destroying instance";
        vkDestroyInstance(instance, nullptr);
        instance = VK_NULL_HANDLE;
    }

    qDebug() << "VulkanContext::cleanup - end";
}
