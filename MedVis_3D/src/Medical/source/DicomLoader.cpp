#include "../headers/DicomLoader.h"

#include <gdcmImageReader.h>
#include <gdcmImage.h>
#include <gdcmPixelFormat.h>
#include <gdcmStringFilter.h>
#include <gdcmTag.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

struct Vec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct DicomSlice
{
    std::filesystem::path path;

    Vec3 position;

    // Image Orientation Patient
    std::array<double, 6> orientation{};

    // DICOM Pixel Spacing:
    // [0] = row spacing
    // [1] = column spacing
    std::array<double, 2> pixelSpacing{};

    std::string seriesUID;

    uint32_t width = 0;
    uint32_t height = 0;

    double slope = 1.0;
    double intercept = 0.0;

    double projection = 0.0;
};

// ------------------------------------------------------------
// Vector operations
// ------------------------------------------------------------

Vec3 cross(const Vec3& a, const Vec3& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

double dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 subtract(const Vec3& a, const Vec3& b)
{
    return {
        a.x - b.x,
        a.y - b.y,
        a.z - b.z
    };
}

Vec3 normalize(const Vec3& v)
{
    const double length = std::sqrt(dot(v, v));

    if (length < 1e-12)
        throw std::runtime_error("Invalid slice orientation.");

    return {
        v.x / length,
        v.y / length,
        v.z / length
    };
}

// ------------------------------------------------------------
// DICOM string helpers
// ------------------------------------------------------------

std::string readStringTag(
    gdcm::StringFilter& filter,
    const gdcm::Tag& tag)
{
    return filter.ToString(tag);
}

std::vector<double> parseNumbers(const std::string& value)
{
    std::vector<double> result;

    std::string normalized = value;

    for (char& c : normalized)
    {
        if (c == '\\')
            c = ' ';
    }

    std::stringstream stream(normalized);

    double number = 0.0;

    while (stream >> number)
        result.push_back(number);

    return result;
}

double parseSingleNumber(
    const std::string& value,
    const std::string& fieldName)
{
    const auto numbers = parseNumbers(value);

    if (numbers.empty() || !std::isfinite(numbers.front()))
    {
        throw std::runtime_error(
            "Cannot parse DICOM field: " + fieldName);
    }

    return numbers.front();
}

// ------------------------------------------------------------
// Read metadata from one DICOM file
// ------------------------------------------------------------

bool readSliceMetadata(
    const std::filesystem::path& path,
    DicomSlice& slice)
{
    gdcm::ImageReader reader;

    reader.SetFileName(path.string().c_str());

    if (!reader.Read())
        return false;

    const gdcm::Image& image = reader.GetImage();

    gdcm::StringFilter stringFilter;
    stringFilter.SetFile(reader.GetFile());

    try
    {
        slice.path = path;

        slice.seriesUID = readStringTag(
            stringFilter,
            gdcm::Tag(0x0020, 0x000E));

        const auto position = parseNumbers(
            readStringTag(
                stringFilter,
                gdcm::Tag(0x0020, 0x0032)));

        const auto orientation = parseNumbers(
            readStringTag(
                stringFilter,
                gdcm::Tag(0x0020, 0x0037)));

        const auto spacing = parseNumbers(
            readStringTag(
                stringFilter,
                gdcm::Tag(0x0028, 0x0030)));

        if (position.size() != 3 ||
            orientation.size() != 6 ||
            spacing.size() != 2)
        {
            throw std::runtime_error(
                "Invalid image geometry metadata.");
        }

        slice.position = {
            position[0],
            position[1],
            position[2]
        };

        for (size_t i = 0; i < 6; ++i)
        {
            if (!std::isfinite(orientation[i]))
                throw std::runtime_error("Invalid orientation value.");

            slice.orientation[i] = orientation[i];
        }

        for (size_t i = 0; i < 2; ++i)
        {
            if (!std::isfinite(spacing[i]) || spacing[i] <= 0.0)
                throw std::runtime_error("Invalid pixel spacing.");

            slice.pixelSpacing[i] = spacing[i];
        }

        for (double value : {
                 slice.position.x,
                 slice.position.y,
                 slice.position.z
             })
        {
            if (!std::isfinite(value))
                throw std::runtime_error("Invalid image position.");
        }

        slice.width = image.GetDimension(0);
        slice.height = image.GetDimension(1);

        slice.slope = image.GetSlope();
        slice.intercept = image.GetIntercept();

        if (!std::isfinite(slice.slope) ||
            !std::isfinite(slice.intercept))
        {
            throw std::runtime_error(
                "Invalid rescale slope/intercept.");
        }

        if (slice.seriesUID.empty())
        {
            throw std::runtime_error(
                "Missing Series Instance UID.");
        }
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(
            "Metadata error in " + path.string() +
            ": " + e.what());
    }

    return true;
}

// ------------------------------------------------------------
// Load decoded pixel data from one DICOM slice
// ------------------------------------------------------------

void loadSlicePixels(
    const DicomSlice& slice,
    VolumeData& volume,
    uint32_t depthIndex)
{
    gdcm::ImageReader reader;

    reader.SetFileName(slice.path.string().c_str());

    if (!reader.Read())
    {
        throw std::runtime_error(
            "Cannot read pixel data: " + slice.path.string());
    }

    const gdcm::Image& image = reader.GetImage();

    const gdcm::PixelFormat pixelFormat =
        image.GetPixelFormat();

    const int bitsAllocated =
        pixelFormat.GetBitsAllocated();

    const int pixelRepresentation =
        pixelFormat.GetPixelRepresentation();

    // Initial implementation supports unsigned 16-bit CT only.
    if (bitsAllocated != 16 || pixelRepresentation != 0)
    {
        throw std::runtime_error(
            "Unsupported pixel format: " + slice.path.string());
    }

    const size_t pixelCount =
        static_cast<size_t>(volume.dimensions[0]) *
        volume.dimensions[1];

    const size_t expectedBytes =
        pixelCount * sizeof(uint16_t);

    if (image.GetBufferLength() != expectedBytes)
    {
        throw std::runtime_error(
            "Unexpected pixel buffer size: " + slice.path.string());
    }

    std::vector<char> buffer(expectedBytes);

    if (!image.GetBuffer(buffer.data()))
    {
        throw std::runtime_error(
            "Failed to decode pixel buffer: " + slice.path.string());
    }

    std::vector<uint16_t> rawPixels(pixelCount);

    std::memcpy(
        rawPixels.data(),
        buffer.data(),
        expectedBytes);

    const size_t sliceOffset =
        static_cast<size_t>(depthIndex) * pixelCount;

    for (size_t i = 0; i < pixelCount; ++i)
    {
        const float hu =
            static_cast<float>(rawPixels[i]) *
                static_cast<float>(slice.slope) +
            static_cast<float>(slice.intercept);

        volume.voxels[sliceOffset + i] = hu;
    }
}

} // namespace

// ============================================================
// DicomLoader
// ============================================================

VolumeData DicomLoader::loadSeries(
    const std::filesystem::path& directory) const
{
    namespace fs = std::filesystem;

    if (!fs::exists(directory) || !fs::is_directory(directory))
    {
        throw std::runtime_error(
            "Invalid DICOM directory: " + directory.string());
    }

    std::cout << "Scanning DICOM series...\n";

    // --------------------------------------------------------
    // 1. Find DICOM files
    // --------------------------------------------------------

    std::vector<DicomSlice> slices;

    for (const auto& entry : fs::recursive_directory_iterator(directory))
    {
        if (!entry.is_regular_file())
            continue;

        std::string extension = entry.path().extension().string();

        std::transform(
            extension.begin(),
            extension.end(),
            extension.begin(),
            [](unsigned char c)
            {
                return static_cast<char>(std::tolower(c));
            });

        if (extension != ".dcm")
            continue;

        DicomSlice slice;

        if (!readSliceMetadata(entry.path(), slice))
        {
            throw std::runtime_error(
                "Cannot read DICOM metadata: " +
                entry.path().string());
        }

        slices.push_back(std::move(slice));
    }

    if (slices.empty())
    {
        throw std::runtime_error(
            "No DICOM files found in directory.");
    }

    std::cout << "Found DICOM files: "
              << slices.size() << '\n';

    // --------------------------------------------------------
    // 2. Validate series and dimensions
    // --------------------------------------------------------

    const std::string referenceUID =
        slices.front().seriesUID;

    const uint32_t width = slices.front().width;
    const uint32_t height = slices.front().height;

    const auto referenceOrientation =
        slices.front().orientation;

    const auto referenceSpacing =
        slices.front().pixelSpacing;

    for (const auto& slice : slices)
    {
        if (slice.seriesUID != referenceUID)
        {
            throw std::runtime_error(
                "Multiple DICOM series detected. "
                "Please provide a directory containing one series.");
        }

        if (slice.width != width || slice.height != height)
        {
            throw std::runtime_error(
                "Inconsistent image dimensions.");
        }

        for (size_t i = 0; i < 6; ++i)
        {
            if (std::abs(
                    slice.orientation[i] -
                    referenceOrientation[i]) > 1e-5)
            {
                throw std::runtime_error(
                    "Inconsistent image orientation.");
            }
        }

        for (size_t i = 0; i < 2; ++i)
        {
            if (std::abs(
                    slice.pixelSpacing[i] -
                    referenceSpacing[i]) > 1e-5)
            {
                throw std::runtime_error(
                    "Inconsistent pixel spacing.");
            }
        }
    }

    // --------------------------------------------------------
    // 3. Calculate slice normal and sort slices
    // --------------------------------------------------------

    const Vec3 rowDirection = {
        referenceOrientation[0],
        referenceOrientation[1],
        referenceOrientation[2]
    };

    const Vec3 columnDirection = {
        referenceOrientation[3],
        referenceOrientation[4],
        referenceOrientation[5]
    };

    // Validate DICOM orientation vectors
    const double rowLength = std::sqrt(
        dot(rowDirection, rowDirection));

    const double columnLength = std::sqrt(
        dot(columnDirection, columnDirection));

    const double orthogonality = dot(
        rowDirection,
        columnDirection);

    constexpr double orientationTolerance = 1e-4;

    if (std::abs(rowLength - 1.0) > orientationTolerance ||
        std::abs(columnLength - 1.0) > orientationTolerance ||
        std::abs(orthogonality) > orientationTolerance)
    {
        throw std::runtime_error(
            "Invalid DICOM orientation: direction vectors "
            "must be normalized and orthogonal.");
    }

    // Calculate slice normal
    const Vec3 normal = normalize(
        cross(rowDirection, columnDirection));

    for (auto& slice : slices)
    {
        slice.projection =
            dot(slice.position, normal);
    }

    std::sort(
        slices.begin(),
        slices.end(),
        [](const DicomSlice& a, const DicomSlice& b)
        {
            return a.projection < b.projection;
        });

    // --------------------------------------------------------
    // 4. Detect in-plane slice displacement (gantry tilt)
    // --------------------------------------------------------

    constexpr double gantryTiltTolerance = 0.1; // millimeters

    for (size_t i = 1; i < slices.size(); ++i)
    {
        // Actual displacement between consecutive slices
        const Vec3 displacement = subtract(
            slices[i].position,
            slices[i - 1].position
            );

        // Expected displacement along the slice normal
        const double normalDistance = dot(
            displacement,
            normal
            );

        const Vec3 expectedDisplacement = {
            normal.x * normalDistance,
            normal.y * normalDistance,
            normal.z * normalDistance
        };

        // Difference represents in-plane displacement
        const Vec3 inPlaneDisplacement = subtract(
            displacement,
            expectedDisplacement
            );

        const double inPlaneDistance = std::sqrt(
            dot(inPlaneDisplacement, inPlaneDisplacement)
            );

        if (inPlaneDistance > gantryTiltTolerance)
        {
            throw std::runtime_error(
                "Gantry tilt or in-plane slice displacement detected. "
                "Volume resampling is required."
                );
        }
    }

    // --------------------------------------------------------
    // 4. Calculate slice spacing
    // --------------------------------------------------------

    if (slices.size() < 2)
    {
        throw std::runtime_error(
            "At least two slices are required to calculate "
            "slice spacing.");
    }

    std::vector<double> spacings;

    for (size_t i = 1; i < slices.size(); ++i)
    {
        const double distance =
            slices[i].projection -
            slices[i - 1].projection;

        if (distance <= 1e-6)
        {
            throw std::runtime_error(
                "Duplicate or invalid slice positions.");
        }

        spacings.push_back(distance);
    }

    std::sort(spacings.begin(), spacings.end());

    const double sliceSpacing =
        spacings[spacings.size() / 2];

    // A single spacing value cannot represent an irregular
    // volume accurately. Resampling will be implemented later.
    for (double spacing : spacings)
    {
        if (std::abs(spacing - sliceSpacing) > 0.01)
        {
            throw std::runtime_error(
                "Non-uniform slice spacing detected. "
                "Volume resampling is required.");
        }
    }

    // --------------------------------------------------------
    // 5. Initialize VolumeData
    // --------------------------------------------------------

    VolumeData volume;

    volume.dimensions = {
        width,
        height,
        static_cast<uint32_t>(slices.size())
    };

    // DICOM Pixel Spacing is [row spacing, column spacing].
    // Our voxel X axis corresponds to column index.
    volume.spacing = {
        referenceSpacing[1],
        referenceSpacing[0],
        sliceSpacing
    };

    // Position of the first sorted slice
    volume.origin = {
        slices.front().position.x,
        slices.front().position.y,
        slices.front().position.z
    };

    // Direction matrix:
    // Columns represent voxel X, Y and Z axes.
    volume.direction = {
        rowDirection.x, columnDirection.x, normal.x,
        rowDirection.y, columnDirection.y, normal.y,
        rowDirection.z, columnDirection.z, normal.z
    };


    const size_t totalVoxels = volume.voxelCount();

    if (totalVoxels == 0)
    {
        throw std::runtime_error(
            "Invalid volume dimensions.");
    }

    volume.voxels.resize(totalVoxels);

    // --------------------------------------------------------
    // 6. Load pixel data from all slices
    // --------------------------------------------------------

    std::cout << "Loading voxel data...\n";

    for (size_t z = 0; z < slices.size(); ++z)
    {
        loadSlicePixels(
            slices[z],
            volume,
            static_cast<uint32_t>(z));

        if ((z + 1) % 10 == 0 || z + 1 == slices.size())
        {
            std::cout
                << "Loaded "
                << z + 1
                << " / "
                << slices.size()
                << " slices\n";
        }
    }

    // --------------------------------------------------------
    // 7. Validate result
    // --------------------------------------------------------

    if (!volume.isValid())
    {
        throw std::runtime_error(
            "Loaded volume failed validation.");
    }

    // --------------------------------------------------------
    // 8. Print volume information
    // --------------------------------------------------------

    const auto minMax = std::minmax_element(
        volume.voxels.begin(),
        volume.voxels.end());

    const double memoryMiB =
        totalVoxels * sizeof(float) /
        (1024.0 * 1024.0);

    std::cout
        << "\n========== VOXEL VOLUME ==========\n";

    std::cout
        << "Dimensions: "
        << width << " x "
        << height << " x "
        << slices.size() << '\n';

    std::cout
        << "Total voxels: "
        << totalVoxels << "\n\n";

    std::cout << "Voxel spacing:\n";

    std::cout
        << "X: " << volume.spacing[0] << " mm\n"
        << "Y: " << volume.spacing[1] << " mm\n"
        << "Z: " << volume.spacing[2] << " mm\n\n";

    std::cout << "HU range:\n";

    std::cout
        << "Minimum: " << *minMax.first << '\n'
        << "Maximum: " << *minMax.second << "\n\n";

    std::cout
        << "Memory: " << memoryMiB << " MiB\n";

    std::cout
        << "\nVolume successfully created.\n"
        << "=================================\n";

    return volume;
}
