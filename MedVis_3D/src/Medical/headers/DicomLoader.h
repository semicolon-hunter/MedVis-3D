#ifndef DICOMLOADER_H
#define DICOMLOADER_H

#include "VolumeData.h"

#include <filesystem>

class DicomLoader
{
public:
    // Loads a DICOM series from a directory
    VolumeData loadSeries(const std::filesystem::path& directory) const;
};

#endif // DICOMLOADER_H
