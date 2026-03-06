#include "../headers/vulkanrenderwindow.h"

VulkanRenderWindow::VulkanRenderWindow() : QWindow()
{
    this->setSurfaceType(QWindow::VulkanSurface);
}

void VulkanRenderWindow::resizeEvent(QResizeEvent* event)
{
    QWindow::resizeEvent(event);
    // signal the renderer to resize
}
