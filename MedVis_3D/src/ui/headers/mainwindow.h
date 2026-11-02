#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// Qt UI main window

#include "ui_mainwindow.h"
#include "../../Medical/headers/VolumeData.h"

#include <QMainWindow>
#include <qlayout.h>
#include <QTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <chrono>
#include <QEvent>
#include <QPointF>

#include <QFileDialog>
#include <QMessageBox>
#include <QAction>
#include <QMenu>
#include <QStatusBar>
#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QPushButton>

#include <algorithm>
#include <exception>
#include <utility>

class VulkanRenderWidget;
class VulkanContext;
class VulkanSwapchain;
class Renderer;
class Camera;
class VulkanPipeline;
class vulkanBuffer;
class VulkanCommand;
class DicomLoader;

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
    void startRendererLoop() {m_render_timer->start(RENDER_INTERVAL_MS);}

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void handleMouseMovement(const QPointF& globalPosition);

    // DICOM
    void loadDicomSeries();
    void uploadVolumeToGPU();

    void setWindowLevel(float level);
    void setWindowWidth(float width);

    float m_windowLevel = 500.0f;
    float m_windowWidth = 2000.0f;

    VolumeData m_volumeData;
    bool m_hasVolume = false;
    bool m_vulkanInitialized = false;
    bool m_volumeUploaded = false;

    Ui::MainWindow *ui;
    QTimer* m_render_timer;

    std::chrono::steady_clock::time_point m_last_frame_time;

    bool m_forward  = false;
    bool m_backward = false;
    bool m_left     = false;
    bool m_right    = false;

    float m_last_mouseX = 0.0f;
    float m_last_mouseY = 0.0f;

    bool m_first_mouse = true;

    QLabel* m_volumeInfoLabel = nullptr;

    VulkanRenderWidget* m_renderWidget;
    VulkanContext*      m_vulkan;
    VulkanSwapchain*    m_swapchain;
    Renderer*           m_renderer;
    VulkanPipeline*     m_graphics_pipeline;
    vulkanBuffer*       m_vulkan_buffers;
    VulkanCommand*      m_vulkan_command;
    Camera*             m_camera;

    static constexpr int RENDER_INTERVAL_MS = 16;
};
#endif // MAINWINDOW_H
