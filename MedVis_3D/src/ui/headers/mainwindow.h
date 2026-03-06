#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// Qt UI main window

#include "ui_mainwindow.h"

#include <QMainWindow>
#include <qlayout.h>
#include <QTimer>

class VulkanRenderWidget;
class VulkanContext;
class VulkanSwapchain;
class Renderer;
class VulkanPipeline;
class vulkanBuffer;
class VulkanCommand;

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}

QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void initializeVulkan();
    void drawFrame();

private:
    Ui::MainWindow *ui;
    QTimer* m_renderTimer;

    VulkanRenderWidget* m_renderWidget;
    VulkanContext*      m_vulkan;
    VulkanSwapchain*    m_swapchain;
    Renderer*           m_renderer;
    VulkanPipeline*     m_graphics_pipeline;
    vulkanBuffer*       m_vulkan_buffers;
    VulkanCommand*      m_vulkan_command;

};
#endif // MAINWINDOW_H
