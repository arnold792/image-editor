#pragma once

#include <string>
#include <memory>
#include <vector>
#include <functional>

namespace ProImageEditor {

class Image;
class Project;

enum class ImageFormat {
    PNG,
    JPEG,
    BMP,
    TGA,
    HDR,
    EXR,
    TIFF,
    PSD,
    Unknown
};

struct ImageImportOptions {
    bool autoDetectColorSpace = true;
    bool preserveMetadata = true;
    bool generateMipmaps = false;
    int jpegQuality = 95;
    bool loadAllLayers = true; // For PSD files
};

struct ImageExportOptions {
    ImageFormat format = ImageFormat::PNG;
    int quality = 95; // For JPEG/WEBP
    bool embedColorProfile = true;
    bool embedMetadata = true;
    int compression = 6; // For PNG (0-9)
    bool saveLayers = false; // For formats that support it
};

class ImageIO {
public:
    // Image import
    static std::shared_ptr<Image> LoadImage(const std::string& filepath);
    static std::shared_ptr<Image> LoadImage(const std::string& filepath, const ImageImportOptions& options);
    
    // Image export
    static bool SaveImage(std::shared_ptr<Image> image, const std::string& filepath);
    static bool SaveImage(std::shared_ptr<Image> image, const std::string& filepath, const ImageExportOptions& options);
    
    // Format detection
    static ImageFormat DetectFormat(const std::string& filepath);
    static std::string GetFormatExtension(ImageFormat format);
    static std::vector<std::string> GetSupportedReadFormats();
    static std::vector<std::string> GetSupportedWriteFormats();
    
    // File dialogs
    static std::string OpenFileDialog(const std::string& title = "Open Image");
    static std::string SaveFileDialog(const std::string& title = "Save Image", ImageFormat defaultFormat = ImageFormat::PNG);
    static std::vector<std::string> OpenMultipleFilesDialog(const std::string& title = "Open Images");
    
    // Drag and drop support
    using DropCallback = std::function<void(const std::vector<std::string>&)>;
    static void HandleFileDrop(const std::vector<std::string>& files);
    
    // Project files
    static std::shared_ptr<Project> LoadProject(const std::string& filepath);
    static bool SaveProject(std::shared_ptr<Project> project, const std::string& filepath);
    
private:
    static ImageFormat GetFormatFromExtension(const std::string& ext);
    static std::string GetFilterString();
};

} // namespace ProImageEditor