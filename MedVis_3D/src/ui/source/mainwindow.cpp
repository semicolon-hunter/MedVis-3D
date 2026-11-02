#include "../headers/mainwindow.h"
#include "../headers/VulkanRenderWindow.h"
#include "../headers/VulkanRenderWidget.h"

#include "../../Vulkan/headers/VulkanContext.h"
#include "../../Vulkan/headers/vulkanswapchain.h"
#include "../../Renderer/headers/Renderer.h"
#include "../../Vulkan/headers/vulkanpipeline.h"
#include "../../Vulkan/headers/vulkanbuffer.h"
#include "../../Vulkan/headers/vulkancommand.h"
#include "../../Renderer/headers/Camera.h"
#include "../../Medical/headers/DicomLoader.h"

#include <glm/gtc/matrix_transform.hpp>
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
        throw std::runtime_error("logical_device is NULL!");

    VkPhysicalDevice physical_device =
        m_vulkan->getPhysicalDevice();

    if (physical_device == VK_NULL_HANDLE)
        throw std::runtime_error("physical_device is NULL!");

    QueueFamilyIndices queue_family_indices =
        m_vulkan->getQueueFamilies();


    if (!m_swapchain->createSwapChain(m_renderWidget->window()->width(),
                                      m_renderWidget->window()->height(),
                                      queue_family_indices,
                                      logical_device,
                                      physical_device,
                                      m_vulkan->getSurface()))
    {
        qCritical() << "CRITICAL ERROR: Swapchain creation error!";
        throw std::runtime_error("Swapchain creation failed!");
    }

    VkExtent2D swapchain_extent =
        m_swapchain->getSwapchainExtent();

    m_swapchain->createImageViews(logical_device);

    std::vector<VkImageView> swapchain_image_views =
        m_swapchain->getSwapchainImageViews();

    VkFormat depth_format =
        m_vulkan_buffers->findDepthFormat(physical_device);

    m_vulkan_buffers->createDepthResources(
        logical_device,
        physical_device,
        swapchain_extent);

    m_renderer->createRenderPass(
        logical_device,
        m_swapchain->getSwapchainImageFormat(),
        depth_format);

    VkRenderPass render_pass =
        m_renderer->getRenderPass();

    m_graphics_pipeline->createDescriptorSetLayout(logical_device);

    m_graphics_pipeline->createGraphicsPipeline(render_pass,
                                                swapchain_image_views,
                                                swapchain_extent,
                                                logical_device);

    m_vulkan_buffers->createFrameBuffers(render_pass,
                                         swapchain_image_views,
                                         swapchain_extent,
                                         logical_device);

    m_vulkan_command->createCommandPool(logical_device,
                                        queue_family_indices);

    m_vulkan_buffers->createTexture(logical_device,
                                    physical_device,
                                    *m_vulkan_command,
                                    m_vulkan->getGraphicsQueue());

    m_vulkan_buffers->createVertexBuffer(
        logical_device,
        physical_device,
        quadVertices
        );

    m_vulkan_buffers->createIndexBuffer(
        logical_device,
        physical_device,
        quadIndices
        );

    m_vulkan_buffers->createUniformBuffer(logical_device,
                                          physical_device);

    m_vulkan_buffers->createDescriptorPool(logical_device);
    m_vulkan_buffers->createDescriptorSet(logical_device,
                                          m_graphics_pipeline->getDescriptorSetLayout());

    m_vulkan_command->createCommandBuffer(logical_device);

    m_renderer->CreateSyncObjects(logical_device);

    m_vulkanInitialized = true;
    // If the DICOM volume was loaded before Vulkan initialization,
    // upload it now.
    uploadVolumeToGPU();
}


void MainWindow::drawFrame()
{
    if (!m_volumeUploaded)
        return;

    VkDevice logical_device = m_vulkan->getLogicalDevice();

    VkFence in_flight_fence = m_renderer->getInFlightFence();

    vkWaitForFences(
        logical_device,
        1,
        &in_flight_fence,
        VK_TRUE,
        UINT64_MAX
        );

    uint32_t image_index;

    VkResult result = vkAcquireNextImageKHR(
        logical_device,
        m_swapchain->getSwapchain(),
        UINT64_MAX,
        m_renderer->getImageAvailableSemaphore(),
        VK_NULL_HANDLE,
        &image_index
        );

    if (result != VK_SUCCESS)
        throw std::runtime_error("failed to acquire swapchain image!");

    vkResetFences(logical_device, 1, &in_flight_fence);

    UniformBufferObject ubo{};

    auto current_time = std::chrono::steady_clock::now();

    float delta_time =
        std::chrono::duration<float>(
            current_time - m_last_frame_time
            ).count();

    delta_time = std::min(delta_time, 0.1f);
    m_last_frame_time = current_time;

    m_camera->processKeyboard(
        m_forward,
        m_backward,
        m_left,
        m_right,
        delta_time
        );

    // Camera matrices
    ubo.model = glm::mat4(1.0f);
    ubo.view = m_camera->getMatrixView();

    VkExtent2D extent = m_swapchain->getSwapchainExtent();

    float aspectRatio =
        extent.width / static_cast<float>(extent.height);

    float viewHeight = 4.0f;
    float viewWidth = viewHeight * aspectRatio;

    ubo.proj = glm::orthoRH_ZO(
        -viewWidth / 2.0f,
        viewWidth / 2.0f,
        -viewHeight / 2.0f,
        viewHeight / 2.0f,
        0.1f,
        100.0f
        );

    // Vulkan Y-axis correction
    ubo.proj[1][1] *= -1.0f;

    ubo.invView = glm::inverse(ubo.view);
    ubo.invProj = glm::inverse(ubo.proj);


    // Physical dimensions of the complete voxel volume
    glm::vec3 physicalSize(
        m_volumeData.dimensions[0] * m_volumeData.spacing[0],
        m_volumeData.dimensions[1] * m_volumeData.spacing[1],
        m_volumeData.dimensions[2] * m_volumeData.spacing[2]
        );

    // Largest physical dimension in millimeters
    float maxDimension = std::max(
        physicalSize.x,
        std::max(physicalSize.y, physicalSize.z)
        );

    // Normalize volume dimensions
    glm::vec3 normalizedSize = physicalSize / maxDimension;

    ubo.volumeSize = glm::vec4(
        normalizedSize,
        maxDimension
        );


    // Volume orientation: Volume space -> World space
    glm::mat4 volumeToWorld(1.0f);

    for (int row = 0; row < 3; ++row)
    {
        for (int col = 0; col < 3; ++col)
        {
            volumeToWorld[col][row] =
                static_cast<float>(
                    m_volumeData.direction[row * 3 + col]
                    );
        }
    }

    ubo.volumeToWorld = volumeToWorld;
    ubo.worldToVolume = glm::inverse(volumeToWorld);


    // DEBUG: Print DICOM direction matrix
    qDebug() << "DICOM direction matrix:";

    for (int row = 0; row < 3; ++row)
    {
        qDebug()
        << m_volumeData.direction[row * 3]
        << m_volumeData.direction[row * 3 + 1]
        << m_volumeData.direction[row * 3 + 2];
    }


    // Pass voxel spacing to GPU
    ubo.volumeSpacing = glm::vec4(
        glm::vec3(
            m_volumeData.spacing[0],
            m_volumeData.spacing[1],
            m_volumeData.spacing[2]
            ),
        0.0f
        );

    ubo.windowParams = glm::vec4(
        m_windowLevel,
        m_windowWidth,
        0.0f,
        0.0f
        );


    // Update uniform buffer
    m_vulkan_buffers->updateUniformBuffer(
        logical_device,
        ubo
        );


    // Record command buffer
    vkResetCommandBuffer(
        m_vulkan_command->getCommandBuffer(),
        0
        );

    m_vulkan_command->recordCommandBuffer(
        m_vulkan_buffers->getSwapchainFrameBuffer(image_index),
        m_renderer->getRenderPass(),
        m_swapchain->getSwapchainExtent(),
        m_graphics_pipeline->getGraphicsPipeline(),
        m_graphics_pipeline->getPipelineLayout(),
        m_vulkan_buffers->getVertexBuffer(),
        m_vulkan_buffers->getIndexBuffer(),
        m_vulkan_buffers->getDescriptorSet(),
        static_cast<uint32_t>(quadIndices.size())
        );


    // Submit command buffer
    VkSemaphore wait_semaphores[] = {
        m_renderer->getImageAvailableSemaphore()
};

// Остальную часть Submit / Present оставь такой,
// какой она была в твоей исходной функции.


VkSemaphore signal_semaphores[] = {
    m_renderer->getFinishedSemaphore()
};

VkPipelineStageFlags wait_stages[] = {
    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
};

VkCommandBuffer command_buffer =
    m_vulkan_command->getCommandBuffer();

VkSubmitInfo submit_info{};

submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
submit_info.waitSemaphoreCount = 1;
submit_info.pWaitSemaphores = wait_semaphores;
submit_info.pWaitDstStageMask = wait_stages;
submit_info.commandBufferCount = 1;
submit_info.pCommandBuffers = &command_buffer;
submit_info.signalSemaphoreCount = 1;
submit_info.pSignalSemaphores = signal_semaphores;

if (vkQueueSubmit(
        m_vulkan->getGraphicsQueue(),
        1,
        &submit_info,
        in_flight_fence
        ) != VK_SUCCESS)
{
    throw std::runtime_error("failed to submit draw command buffer!");
}


// Present rendered image
VkSwapchainKHR swapchains[] = {
    m_swapchain->getSwapchain()
};

VkPresentInfoKHR present_info{};

present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
present_info.waitSemaphoreCount = 1;
present_info.pWaitSemaphores = signal_semaphores;
present_info.swapchainCount = 1;
present_info.pSwapchains = swapchains;
present_info.pImageIndices = &image_index;

vkQueuePresentKHR(
    m_vulkan->getPresentQueue(),
    &present_info
    );
}


void MainWindow::keyPressEvent(QKeyEvent *event)
{
    qDebug() << "PRESSING KEY: " << event->key();
    switch(event->key())
    {
    case Qt::Key_W:
        m_forward = true;
        qDebug() << "W PRESSED";
        break;

    case Qt::Key_A:
        m_left = true;
        break;

    case Qt::Key_S:
        m_backward = true;
        break;

    case Qt::Key_D:
        m_right = true;
        break;

    default:
        QMainWindow::keyPressEvent(event);
        break;
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    qDebug() << "RELEASING KEY: " << event->key();
    switch(event->key())
    {
    case Qt::Key_W:
        m_forward = false;
        qDebug() << "W RELEASED";
        break;

    case Qt::Key_A:
        m_left = false;
        break;

    case Qt::Key_S:
        m_backward = false;
        break;

    case Qt::Key_D:
        m_right = false;
        break;

    default:
        QMainWindow::keyReleaseEvent(event);
        break;
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::handleMouseMovement(const QPointF& globalPosition)
{
    float mouseX = static_cast<float>(globalPosition.x());
    float mouseY = static_cast<float>(globalPosition.y());

    if (m_first_mouse)
    {
        m_last_mouseX = mouseX;
        m_last_mouseY = mouseY;
        m_first_mouse = false;
        return;
    }

    float xOffset = mouseX - m_last_mouseX;
    float yOffset = mouseY - m_last_mouseY;

    m_last_mouseX = mouseX;
    m_last_mouseY = mouseY;

    m_camera->ProcessMouseMovement(xOffset, yOffset);
}

void MainWindow::loadDicomSeries()
{
    const QString directory =
        QFileDialog::getExistingDirectory(
            this,
            "Выберите папку с DICOM-серией",
            QString(),
            QFileDialog::ShowDirsOnly |
                QFileDialog::DontResolveSymlinks
            );

    // User cancelled the dialog
    if (directory.isEmpty())
        return;

    try
    {
        statusBar()->showMessage("Загрузка DICOM-серии...");

        DicomLoader loader;

        VolumeData loadedVolume =
            loader.loadSeries(directory.toStdString());

        if (!loadedVolume.isValid())
        {
            throw std::runtime_error(
                "Loaded volume is invalid.");
        }

        // Store the loaded volume in MainWindow
        m_volumeData = std::move(loadedVolume);
        m_hasVolume = true;
        uploadVolumeToGPU();

        // Calculate HU range
        const auto minMax = std::minmax_element(
            m_volumeData.voxels.begin(),
            m_volumeData.voxels.end()
            );

        const double memoryMiB =
            m_volumeData.voxels.size() *
            sizeof(float) /
            (1024.0 * 1024.0);

        // Prepare information message
        QString information;

        information += "DICOM-серия успешно загружена!\n\n";

        information += QString("Размеры: %1 × %2 × %3\n")
                           .arg(m_volumeData.dimensions[0])
                           .arg(m_volumeData.dimensions[1])
                           .arg(m_volumeData.dimensions[2]);

        information += QString(
                           "Spacing: %1 × %2 × %3 мм\n"
                           )
                           .arg(m_volumeData.spacing[0])
                           .arg(m_volumeData.spacing[1])
                           .arg(m_volumeData.spacing[2]);

        information += QString("HU range: %1 ... %2\n")
                           .arg(*minMax.first)
                           .arg(*minMax.second);

        information += QString("Memory: %1 MiB")
                           .arg(memoryMiB, 0, 'f', 2);

        QMessageBox::information(
            this,
            "DICOM Import",
            information
            );

        statusBar()->showMessage(
            "DICOM-серия загружена",
            5000
            );

        qDebug() << information;
    }
    catch (const std::exception& e)
    {
        QMessageBox::critical(
            this,
            "Ошибка загрузки DICOM",
            QString::fromStdString(e.what())
            );

        statusBar()->showMessage(
            "Ошибка загрузки DICOM",
            5000
            );

        qCritical() << "DICOM loading error:" << e.what();
    }
}

void MainWindow::uploadVolumeToGPU()
{
    if (!m_hasVolume)
        return;

    if (!m_vulkanInitialized)
        return;

    if (m_volumeUploaded)
        return;

    try
    {
        m_vulkan_buffers->createVolumeTexture(
            m_vulkan->getLogicalDevice(),
            m_vulkan->getPhysicalDevice(),
            *m_vulkan_command,
            m_vulkan->getGraphicsQueue(),
            m_volumeData
            );
        // Update binding 1 of an already existing descriptor set.
        m_vulkan_buffers->updateVolumeDescriptor(m_vulkan->getLogicalDevice());
        m_volumeUploaded = true;
        qDebug() << "DICOM volume successfully uploaded to GPU.";
    }
    catch (const std::exception& e)
    {
        qCritical() << "GPU volume upload failed:" << e.what();

        QMessageBox::critical(
            this,
            "Ошибка загрузки GPU-текстуры",
            QString::fromStdString(e.what())
            );
    }
}

void MainWindow::setWindowLevel(float level)
{
    m_windowLevel = level;
}

void MainWindow::setWindowWidth(float width)
{
    // Window Width must be greater than zero.
    m_windowWidth = std::max(width, 1.0f);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type())
    {
        case QEvent::KeyPress:
        {
            auto* key_event = static_cast<QKeyEvent*>(event);

            if (key_event->isAutoRepeat())
                break;

            switch (key_event->key())
            {
            case Qt::Key_W: m_forward = true; break;
            case Qt::Key_S: m_backward = true; break;
            case Qt::Key_A: m_left = true; break;
            case Qt::Key_D: m_right = true; break;
            default: break;
            }

            break;
        }

        case QEvent::KeyRelease:
        {
            auto* key_event = static_cast<QKeyEvent*>(event);

            if (key_event->isAutoRepeat())
                break;

            switch (key_event->key())
            {
            case Qt::Key_W: m_forward = false; break;
            case Qt::Key_S: m_backward = false; break;
            case Qt::Key_A: m_left = false; break;
            case Qt::Key_D: m_right = false; break;
            default: break;
            }

            break;
        }

        case QEvent::MouseMove:
        {
            auto* mouse_event = static_cast<QMouseEvent*>(event);

            QPointF global_position = mouse_event->globalPosition();
            QPoint local_position = mapFromGlobal(global_position.toPoint());

            if (rect().contains(local_position))
            {
                handleMouseMovement(global_position);
            }

            break;
        }

        default:
            break;
    }

    return QMainWindow::eventFilter(watched, event);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    m_render_timer = new QTimer(this);

    connect(m_render_timer, &QTimer::timeout, this, &MainWindow::drawFrame);

    m_vulkan = new VulkanContext();
    m_swapchain = new VulkanSwapchain();
    m_renderer = new Renderer();
    m_graphics_pipeline = new VulkanPipeline();
    m_vulkan_buffers = new vulkanBuffer();
    m_vulkan_command = new VulkanCommand();
    m_camera = new Camera();
    ui->setupUi(this);
    // File menu
    QMenu* fileMenu = menuBar()->addMenu("Файл");

    QAction* loadDicomAction =
        new QAction("Загрузить DICOM-серию...", this);

    fileMenu->addAction(loadDicomAction);

    connect(
        loadDicomAction,
        &QAction::triggered,
        this,
        &MainWindow::loadDicomSeries
        );

    m_renderWidget = new VulkanRenderWidget(this);

    qApp->installEventFilter(this);

    setMouseTracking(true);
    ui->centralwidget->setMouseTracking(true);
    m_renderWidget->setMouseTracking(true);

    if (!ui->centralwidget->layout()) {
        auto* layout = new QVBoxLayout(ui->centralwidget);
        ui->centralwidget->setLayout(layout);
    }

    ui->centralwidget->layout()->addWidget(m_renderWidget);

    m_last_frame_time = std::chrono::steady_clock::now();
}

MainWindow::~MainWindow()
{
    VkDevice device = m_vulkan->getLogicalDevice();

    if (device != VK_NULL_HANDLE)
        vkDeviceWaitIdle(device);

    // Destroy command buffers and command pool first.
    m_vulkan_command->cleanup(device);

    // Pipeline must be destroyed before its render pass.
    m_graphics_pipeline->cleanup(device);

    // Framebuffers and depth resources must be destroyed
    // before the render pass and swapchain.
    m_vulkan_buffers->cleanup(device);

    m_renderer->cleanup(device);

    m_swapchain->cleanup(device);
    m_vulkan->cleanup();

    delete m_renderer;
    delete m_camera;
    delete m_graphics_pipeline;
    delete m_vulkan_buffers;
    delete m_vulkan_command;
    delete m_swapchain;
    delete m_vulkan;
    delete ui;
}
