#include "../headers/vulkanrenderwidget.h"
#include "../headers/vulkanrenderwindow.h"

#include <QVBoxLayout>
#include <QPushButton>

VulkanRenderWidget::VulkanRenderWidget(QWidget* parent)
    : QWidget(parent)
{
    m_window = new VulkanRenderWindow();

    QWidget* container = QWidget::createWindowContainer(m_window, this);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->addWidget(container);
}

VulkanRenderWindow* VulkanRenderWidget::window() const
{
    return m_window;
}
