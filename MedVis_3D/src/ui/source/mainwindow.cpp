#include "../headers/mainwindow.h"
#include "../headers/VulkanRenderWindow.h"
#include "../headers/VulkanRenderWidget.h"

#include "../../Vulkan/headers/VulkanContext.h"
#include "../../Vulkan/headers/vulkanswapchain.h"
#include "../../Renderer/headers/Renderer.h"
#include "../../Vulkan/headers/vulkanpipeline.h"
#include "../../Vulkan/headers/vulkanbuffer.h"
#include "../../Vulkan/headers/vulkancommand.h"

#include <QDebug>

void MainWindow::initializeVulkan()
{
    if (!m_vulkan->initialize(
            m_renderWidget->window(),
            m_renderWidget->window()->width(),
            m_renderWidget->window()->height()))
    {
        qCritical() << "CRITICAL ERROR: Vulkan initialization failed";
        qFatal("Vulkan initialization failed");
    }

    VkDevice logical_device = m_vulkan->getLogicalDevice();

    if (logical_device == VK_NULL_HANDLE)
        throw std::runtime_error("physical_device is NULL!");

    QueueFamilyIndices indices = m_vulkan->getQueueFamilies();

    if (!m_swapchain->createSwapChain(m_renderWidget->window()->width(),
                                      m_renderWidget->window()->height(),
                                      indices,
                                      logical_device,
                                      m_vulkan->getPhysicalDevice(),
                                      m_vulkan->getSurface()))
    {
        qCritical() << "CRITICAL ERROR: Swapchain creation error!";
    }

    VkExtent2D swapchain_extent =  m_swapchain->getSwapchainExtent();

    m_swapchain->createImageViews(logical_device);
    std::vector<VkImageView> swapchain_image_view = m_swapchain->getSwapchainImageViews();
    m_renderer->createRenderPass(logical_device, m_swapchain->getSwapchainImageFormat());

    VkRenderPass render_pass = m_renderer->getRenderPass();

    m_graphics_pipeline->createGraphicsPipeline(render_pass,
                                                swapchain_image_view,
                                                swapchain_extent,
                                                logical_device);

    m_vulkan_buffers->createFrameBuffers(render_pass,
                                         swapchain_image_view,
                                         swapchain_extent,
                                         logical_device);

    m_vulkan_command->createCommandPool(logical_device, indices);

    m_vulkan_buffers->createVertexBuffer(logical_device, m_vulkan->getPhysicalDevice());

    m_vulkan_command->createCommandBuffer(logical_device);

    m_renderer->CreateSyncObjects(logical_device);
}

void MainWindow::drawFrame()
{
    VkDevice logical_device = m_vulkan->getLogicalDevice();

    VkFence in_flight_fence = m_renderer->getInFlightFence();
    vkWaitForFences(logical_device, 1, &in_flight_fence, VK_TRUE, UINT64_MAX);

    uint32_t image_index;
    VkResult result = vkAcquireNextImageKHR(logical_device,
                                            m_swapchain->getSwapchain(),
                                            UINT64_MAX,
                                            m_renderer->getImageAvailableSemaphore(),
                                            VK_NULL_HANDLE,
                                            &image_index);

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error("failed to acquire swapchain image!");
    }

    vkResetFences(logical_device, 1, &in_flight_fence);

    vkResetCommandBuffer(m_vulkan_command->getCommandBuffer(), 0);
    m_vulkan_command->recordCommandBuffer(m_vulkan_buffers->getSwapchainFrameBuffer(image_index),
                                          m_renderer->getRenderPass(),
                                          m_swapchain->getSwapchainExtent(),
                                          m_graphics_pipeline->getGraphicsPipeline(),
                                          m_vulkan_buffers->getVertexBuffer());

    VkSemaphore wait_semaphores[] = {m_renderer->getImageAvailableSemaphore()};
    VkSemaphore signal_semaphores[] = {m_renderer->getFinishedSemaphore()};
    VkPipelineStageFlags wait_stages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkCommandBuffer command_buffer = m_vulkan_command->getCommandBuffer();

    VkSubmitInfo submit_info{};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.waitSemaphoreCount = 1;
    submit_info.pWaitSemaphores = wait_semaphores;
    submit_info.pWaitDstStageMask = wait_stages;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    submit_info.signalSemaphoreCount = 1;
    submit_info.pSignalSemaphores = signal_semaphores;

    if (vkQueueSubmit(m_vulkan->getGraphicsQueue(), 1, &submit_info, in_flight_fence) != VK_SUCCESS)
    {
        throw std::runtime_error("failed to submit draw command buffer!");
    }

    VkSwapchainKHR swapchains[] = {m_swapchain->getSwapchain()};

    VkPresentInfoKHR present_info{};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = signal_semaphores;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = swapchains;
    present_info.pImageIndices = &image_index;

    vkQueuePresentKHR(m_vulkan->getPresentQueue(), &present_info);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    m_vulkan = new VulkanContext();
    m_swapchain = new VulkanSwapchain();
    m_renderer = new Renderer();
    m_graphics_pipeline = new VulkanPipeline();
    m_vulkan_buffers = new vulkanBuffer();
    m_vulkan_command = new VulkanCommand();

    ui->setupUi(this);

    m_renderWidget = new VulkanRenderWidget(this);

    if (!ui->centralwidget->layout()) {
        auto* layout = new QVBoxLayout(ui->centralwidget);
        ui->centralwidget->setLayout(layout);
    }

    ui->centralwidget->layout()->addWidget(m_renderWidget);
}

MainWindow::~MainWindow()
{
    VkDevice device = m_vulkan->getLogicalDevice();

    vkDeviceWaitIdle(device);

    m_renderer->cleanup(device);
    m_graphics_pipeline->cleanup(device);
    m_vulkan_buffers->cleanup(device);
    m_vulkan_command->cleanup(device);
    m_swapchain->cleanup(device);
    m_vulkan->cleanup();

    delete m_renderer;
    delete m_graphics_pipeline;
    delete m_vulkan_buffers;
    delete m_vulkan_command;
    delete m_swapchain;
    delete m_vulkan;
    delete ui;
}
