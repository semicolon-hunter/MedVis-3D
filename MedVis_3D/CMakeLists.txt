cmake_minimum_required(VERSION 3.16)

project(MedVis_3D VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets LinguistTools)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets LinguistTools)

set(TS_FILES MedVis_3D_de_DE.ts)

set(PROJECT_SOURCES
        src/main.cpp
        src/ui/source/mainwindow.cpp
        src/ui/headers/mainwindow.h
        src/ui/headers/mainwindow.ui
        ${TS_FILES}
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

    qt_add_executable(MedVis_3D
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        src/Vulkan/headers/vulkancontext.h src/Vulkan/source/vulkancontext.cpp
        src/Vulkan/headers/vulkanswapchain.h src/Vulkan/source/vulkanswapchain.cpp
        src/Vulkan/headers/vulkanpipeline.h src/Vulkan/source/vulkanpipeline.cpp
        src/Vulkan/headers/vulkanbuffer.h src/Vulkan/source/vulkanbuffer.cpp
        src/Vulkan/headers/vulkanimage.h src/Vulkan/source/vulkanimage.cpp
        src/Vulkan/headers/vulkancommand.h src/Vulkan/source/vulkancommand.cpp

        src/Renderer/headers/Renderer.h
        src/Renderer/source/Renderer.cpp
        src/Renderer/headers/VolumeRenderer.h
        src/Renderer/source/VolumeRenderer.cpp
        src/Renderer/headers/SliceRenderer.h
        src/Renderer/source/SliceRenderer.cpp


        src/Medical/headers/DicomLoader.h
        src/Medical/source/DicomLoader.cpp
        src/Medical/headers/VolumeData.h
        src/Medical/source/VolumeData.cpp
        src/ui/headers/vulkanrenderwindow.h src/ui/source/vulkanrenderwindow.cpp
        src/ui/headers/vulkanrenderwidget.h src/ui/source/vulkanrenderwidget.cpp
        src/Vulkan/headers/structs.h
        src/Renderer/headers/Camera.h
        src/Renderer/source/Camera.cpp

    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET MedVis_3D APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation

    qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
else()
    if(ANDROID)
        add_library(MedVis_3D SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(MedVis_3D
            ${PROJECT_SOURCES}
        )
    endif()

    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

target_include_directories(MedVis_3D PRIVATE
    "C:/VulkanSDK/1.4.328.1/Include"
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(MedVis_3D PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
     "C:/VulkanSDK/1.4.328.1/Lib/vulkan-1.lib")
target_link_libraries(MedVis_3D PRIVATE Qt6::Widgets)
target_link_libraries(MedVis_3D PRIVATE Qt6::Widgets)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.MedVis_3D)
endif()
set_target_properties(MedVis_3D PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS MedVis_3D
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

add_custom_command(TARGET MedVis_3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/compiled_shaders/vertex_shader.spv"
        "$<TARGET_FILE_DIR:MedVis_3D>/vertex_shader.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/compiled_shaders/fragment_shader.spv"
        "$<TARGET_FILE_DIR:MedVis_3D>/fragment_shader.spv"
    COMMENT "Copying shaders..."
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(MedVis_3D)
endif()
