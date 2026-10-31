#ifndef VOLUMEDATA_H
#define VOLUMEDATA_H

#include <array>
#include <cstdint>
#include <vector>
#include <cmath>
#include <limits>
#include <stdexcept>

struct VolumeData
{
    // Number of voxels along each axis
    std::array<uint32_t, 3> dimensions{0, 0, 0};

    // Physical voxel size in millimeters
    std::array<double, 3> spacing{1.0, 1.0, 1.0};

    // Position of the volume origin in patient coordinates
    std::array<double, 3> origin{0.0, 0.0, 0.0};

    // Direction cosines, stored row by row
    // Default orientation: identity matrix
    std::array<double, 9> direction
    {
        1.0, 0.0, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0
    };

    // Voxel intensities in Hounsfield Units
    std::vector<float> voxels;

    // Returns the total number of voxels
    size_t voxelCount() const;

    // Checks whether the volume data and geometry are valid
    bool isValid() const;

    // Converts 3D voxel coordinates into a linear array index
    size_t index(uint32_t x, uint32_t y, uint32_t z) const;

    // Accesses a voxel by its 3D coordinates
    float at(uint32_t x, uint32_t y, uint32_t z) const;
};

#endif // VOLUMEDATA_H
