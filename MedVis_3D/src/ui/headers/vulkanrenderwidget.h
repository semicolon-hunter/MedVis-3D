#ifndef VULKANRENDERWIDGET_H
#define VULKANRENDERWIDGET_H

#include <QWidget>

// This is a wrapper so that Qt can work with layouts.

class VulkanRenderWindow;

class VulkanRenderWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VulkanRenderWidget(QWidget* parent = nullptr);

    VulkanRenderWindow* window() const;

private:
    VulkanRenderWindow* m_window;
};

#endif // VULKANRENDERWIDGET_H
