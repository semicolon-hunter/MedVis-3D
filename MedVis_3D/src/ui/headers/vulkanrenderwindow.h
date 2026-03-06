#ifndef VULKANRENDERWINDOW_H
#define VULKANRENDERWINDOW_H

#include <QWindow>

// There will be no widgets here. Ever.

class VulkanRenderWindow : public QWindow
{
    Q_OBJECT
public:
    explicit VulkanRenderWindow();

protected:
    void resizeEvent(QResizeEvent* event) override;
};

#endif // VULKANRENDERWINDOW_H
