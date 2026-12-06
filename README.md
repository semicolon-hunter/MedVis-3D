# MedVis 3D

**MedVis 3D** is a desktop application for visualizing medical images in DICOM format. It is developed in C++ using Qt 6 and the Vulkan graphics API.

The project focuses on loading DICOM image series, representing them as 3D volumetric data, and visualizing the resulting volume using GPU-based rendering.

> **Project status:** Work in progress. Features and supported workflows are subject to change.

## Features

- Loading DICOM image series
- DICOM metadata and pixel data processing using GDCM
- 3D volumetric data representation
- Vulkan-based GPU rendering
- Interactive 3D camera controls
- Volume visualization using compiled SPIR-V shaders

## Screenshots

### Main Interface

![MedVis 3D Main Interface](result_demo.png)

## Technology Stack

| Technology | Purpose |
|---|---|
| C++17 | Main programming language |
| Qt 6 | GUI and application framework |
| Vulkan | GPU rendering |
| GLSL / SPIR-V | Shader programming |
| GDCM | DICOM file processing |
| GLM | Mathematics and vector operations |
| CMake | Build system |
| vcpkg | Dependency management |

## Requirements

- Windows 10/11 64-bit
- Git
- CMake 3.16 or newer
- Qt 6 with MinGW 64-bit, Widgets and LinguistTools
- Vulkan SDK
- Vulkan-compatible graphics driver
- vcpkg

## Installation

### 1. Install Qt 6

Download Qt from:

https://www.qt.io/download

Install:
- Qt 6
- Qt Widgets
- Qt LinguistTools
- MinGW 64-bit kit

### 2. Install Vulkan SDK

Download and install the Windows 64-bit Vulkan SDK:

https://vulkan.lunarg.com/sdk/home

The installer configures the `VULKAN_SDK` environment variable.

Make sure your graphics card driver supports Vulkan.

### 3. Install vcpkg and dependencies

Clone and initialize vcpkg:

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\dev\vcpkg
cd C:\dev\vcpkg
.\bootstrap-vcpkg.bat
```

Install the required libraries:

```powershell
.\vcpkg.exe install gdcm glm
```

MedVis 3D uses GDCM for DICOM processing and GLM for mathematical operations.

### 4. Clone MedVis 3D

```powershell
git clone https://github.com/YOUR_USERNAME/MedVis_3D.git
cd MedVis_3D
```

Replace `YOUR_USERNAME` with the GitHub account or organization hosting the repository.

## Building on Windows

Make sure CMake, Git and the MinGW compiler installed with Qt are available in `PATH`.

Configure the project:

```powershell
cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.9.3/mingw_64"
```

Replace the Qt path with your actual installation directory.

Build the application:

```powershell
cmake --build build --parallel
```

Run:

```powershell
.\build\MedVis_3D.exe
```

The compiled shader files are copied next to the executable after a successful build.

## Running from Qt Creator

1. Open `CMakeLists.txt` in Qt Creator.
2. Select the Qt 6 MinGW kit.
3. Configure the CMake build directory.
4. Set the vcpkg toolchain file:
   `C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake`
5. Set the target triplet to `x64-mingw-dynamic`.
6. Build and run the `MedVis_3D` target.

## DICOM Data

The application is designed to work with DICOM image series.

Use anonymized DICOM datasets for testing. Do not upload patient-identifiable medical data to the repository.

The exact DICOM modalities, transfer syntaxes and series configurations supported by the current implementation should be documented as they are verified.

## Known Limitations

This project is under active development. Some features and workflows may be incomplete or unsupported.

- DICOM compatibility depends on the image series configuration.
- GPU memory requirements depend on the dimensions of the loaded volume.
- Additional visualization tools are planned.

## Roadmap

Planned development areas may include:

- Multiplanar reconstruction (MPR)
- Window/Level adjustment
- Additional volume rendering controls
- Clipping planes
- Medical image measurements
- Segmentation tools
- Improved DICOM series management

## License

Specify the project license here before publishing the repository.

---

**Disclaimer:** MedVis 3D is a software development project and is not intended for clinical diagnosis or medical decision-making.