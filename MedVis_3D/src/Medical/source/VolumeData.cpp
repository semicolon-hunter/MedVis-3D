#include "../headers/VolumeData.h"

size_t VolumeData::voxelCount() const
{
    const size_t x = dimensions[0];
    const size_t y = dimensions[1];
    const size_t z = dimensions[2];

    if (x == 0 || y == 0 || z == 0)
        return 0;

    // Check for integer overflow
    if (x > std::numeric_limits<size_t>::max() / y)
        return 0;

    const size_t xy = x * y;

    if (xy > std::numeric_limits<size_t>::max() / z)
        return 0;

    return xy * z;
}

bool VolumeData::isValid() const
{
    if (voxelCount() == 0)
        return false;

    if (voxels.size() != voxelCount())
        return false;

    // Spacing must be finite and positive
    for (double value : spacing)
    {
        if (!std::isfinite(value) || value <= 0.0)
            return false;
    }

    // Origin must contain finite coordinates
    for (double value : origin)
    {
        if (!std::isfinite(value))
            return false;
    }

    // Direction matrix must contain finite values
    for (double value : direction)
    {
        if (!std::isfinite(value))
            return false;
    }

    return true;
}

size_t VolumeData::index(
    uint32_t x,
    uint32_t y,
    uint32_t z) const
{
    if (x >= dimensions[0] ||
        y >= dimensions[1] ||
        z >= dimensions[2])
    {
        throw std::out_of_range("Voxel coordinates are out of range");
    }

    // X axis changes fastest
    return static_cast<size_t>(x) +
           static_cast<size_t>(dimensions[0]) *
               (static_cast<size_t>(y) +
                static_cast<size_t>(dimensions[1]) * z);
}

float VolumeData::at(
    uint32_t x,
    uint32_t y,
    uint32_t z) const
{
    return voxels.at(index(x, y, z));
}
