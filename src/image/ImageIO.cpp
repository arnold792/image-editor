#include "image/ImageIO.hpp"

#include "core/Application.hpp"
#include "image/Image.hpp"
#include "layers/LayerStack.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#ifdef _WIN32
#include <commdlg.h>
#include <windows.h>
#else
#include <cstdio>
#endif

#include <stb_image.h>
#include <stb_image_write.h>

namespace ProImageEditor {

std::shared_ptr<Image> ImageIO::LoadImage(const std::string& filepath) {
    ImageImportOptions options;
    return LoadImage(filepath, options);
}

std::shared_ptr<Image> ImageIO::LoadImage(const std::string& filepath, const ImageImportOptions&) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.good()) {
        std::cerr << "File not found: " << filepath << std::endl;
        return nullptr;
    }

    int width = 0;
    int height = 0;
    int channels = 0;

    if (stbi_is_hdr(filepath.c_str())) {
        float* data = stbi_loadf(filepath.c_str(), &width, &height, &channels, 4);
        if (data) {
            auto image = std::make_shared<Image>(width, height, BitDepth::Bit32Float, ChannelLayout::RGBA);
            std::memcpy(image->GetData(), data, static_cast<size_t>(width) * height * 4 * sizeof(float));
            stbi_image_free(data);
            return image;
        }
    }

    if (stbi_is_16_bit(filepath.c_str())) {
        uint16_t* data = stbi_load_16(filepath.c_str(), &width, &height, &channels, 4);
        if (data) {
            auto image = std::make_shared<Image>(width, height, BitDepth::Bit16, ChannelLayout::RGBA);
            std::memcpy(image->GetData(), data, static_cast<size_t>(width) * height * 4 * sizeof(uint16_t));
            stbi_image_free(data);
            return image;
        }
    }

    unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 4);
    if (data) {
        auto image = std::make_shared<Image>(width, height, BitDepth::Bit8, ChannelLayout::RGBA);
        std::memcpy(image->GetData(), data, static_cast<size_t>(width) * height * 4);
        stbi_image_free(data);
        return image;
    }

    std::cerr << "Failed to load image: " << filepath << " (" << stbi_failure_reason() << ")" << std::endl;
    return nullptr;
}

bool ImageIO::SaveImage(std::shared_ptr<Image> image, const std::string& filepath) {
    ImageExportOptions options;
    options.format = DetectFormat(filepath);
    return SaveImage(std::move(image), filepath, options);
}

bool ImageIO::SaveImage(std::shared_ptr<Image> image, const std::string& filepath, const ImageExportOptions& options) {
    if (!image) {
        std::cerr << "Cannot save null image" << std::endl;
        return false;
    }

    const uint32_t width = image->GetWidth();
    const uint32_t height = image->GetHeight();
    ImageFormat format = options.format == ImageFormat::Unknown ? DetectFormat(filepath) : options.format;

    bool success = false;

    switch (format) {
    case ImageFormat::PNG: {
        std::vector<uint8_t> data(width * height * 4);
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const glm::vec4 pixel = image->GetPixel(x, y);
                const uint32_t idx = (y * width + x) * 4;
                data[idx + 0] = static_cast<uint8_t>(std::clamp(pixel.r * 255.0f, 0.0f, 255.0f));
                data[idx + 1] = static_cast<uint8_t>(std::clamp(pixel.g * 255.0f, 0.0f, 255.0f));
                data[idx + 2] = static_cast<uint8_t>(std::clamp(pixel.b * 255.0f, 0.0f, 255.0f));
                data[idx + 3] = static_cast<uint8_t>(std::clamp(pixel.a * 255.0f, 0.0f, 255.0f));
            }
        }

        stbi_write_png_compression_level = options.compression;
        success = stbi_write_png(filepath.c_str(), static_cast<int>(width), static_cast<int>(height), 4, data.data(),
                                 static_cast<int>(width * 4))
                  != 0;
        break;
    }
    case ImageFormat::JPEG: {
        std::vector<uint8_t> data(width * height * 3);
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const glm::vec4 pixel = image->GetPixel(x, y);
                const uint32_t idx = (y * width + x) * 3;
                data[idx + 0] = static_cast<uint8_t>(std::clamp(pixel.r * 255.0f, 0.0f, 255.0f));
                data[idx + 1] = static_cast<uint8_t>(std::clamp(pixel.g * 255.0f, 0.0f, 255.0f));
                data[idx + 2] = static_cast<uint8_t>(std::clamp(pixel.b * 255.0f, 0.0f, 255.0f));
            }
        }

        success = stbi_write_jpg(filepath.c_str(), static_cast<int>(width), static_cast<int>(height), 3, data.data(),
                                 options.quality)
                  != 0;
        break;
    }
    case ImageFormat::BMP: {
        std::vector<uint8_t> data(width * height * 4);
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const glm::vec4 pixel = image->GetPixel(x, y);
                const uint32_t idx = (y * width + x) * 4;
                data[idx + 0] = static_cast<uint8_t>(std::clamp(pixel.r * 255.0f, 0.0f, 255.0f));
                data[idx + 1] = static_cast<uint8_t>(std::clamp(pixel.g * 255.0f, 0.0f, 255.0f));
                data[idx + 2] = static_cast<uint8_t>(std::clamp(pixel.b * 255.0f, 0.0f, 255.0f));
                data[idx + 3] = static_cast<uint8_t>(std::clamp(pixel.a * 255.0f, 0.0f, 255.0f));
            }
        }

        success = stbi_write_bmp(filepath.c_str(), static_cast<int>(width), static_cast<int>(height), 4, data.data())
                  != 0;
        break;
    }
    case ImageFormat::TGA: {
        std::vector<uint8_t> data(width * height * 4);
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const glm::vec4 pixel = image->GetPixel(x, y);
                const uint32_t idx = (y * width + x) * 4;
                data[idx + 0] = static_cast<uint8_t>(std::clamp(pixel.r * 255.0f, 0.0f, 255.0f));
                data[idx + 1] = static_cast<uint8_t>(std::clamp(pixel.g * 255.0f, 0.0f, 255.0f));
                data[idx + 2] = static_cast<uint8_t>(std::clamp(pixel.b * 255.0f, 0.0f, 255.0f));
                data[idx + 3] = static_cast<uint8_t>(std::clamp(pixel.a * 255.0f, 0.0f, 255.0f));
            }
        }

        success = stbi_write_tga(filepath.c_str(), static_cast<int>(width), static_cast<int>(height), 4, data.data())
                  != 0;
        break;
    }
    case ImageFormat::HDR: {
        std::vector<float> data(width * height * 3);
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const glm::vec4 pixel = image->GetPixel(x, y);
                const uint32_t idx = (y * width + x) * 3;
                data[idx + 0] = pixel.r;
                data[idx + 1] = pixel.g;
                data[idx + 2] = pixel.b;
            }
        }

        success = stbi_write_hdr(filepath.c_str(), static_cast<int>(width), static_cast<int>(height), 3, data.data())
                  != 0;
        break;
    }
    default:
        std::cerr << "Unsupported export format for " << filepath << std::endl;
        return false;
    }

    return success;
}

ImageFormat ImageIO::DetectFormat(const std::string& filepath) {
    const size_t dotPos = filepath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return ImageFormat::Unknown;
    }

    std::string ext = filepath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return GetFormatFromExtension(ext);
}

ImageFormat ImageIO::GetFormatFromExtension(const std::string& ext) {
    if (ext == "png") return ImageFormat::PNG;
    if (ext == "jpg" || ext == "jpeg") return ImageFormat::JPEG;
    if (ext == "bmp") return ImageFormat::BMP;
    if (ext == "tga") return ImageFormat::TGA;
    if (ext == "hdr") return ImageFormat::HDR;
    if (ext == "exr") return ImageFormat::EXR;
    if (ext == "tif" || ext == "tiff") return ImageFormat::TIFF;
    if (ext == "psd") return ImageFormat::PSD;
    return ImageFormat::Unknown;
}

std::string ImageIO::GetFormatExtension(ImageFormat format) {
    switch (format) {
    case ImageFormat::PNG:
        return "png";
    case ImageFormat::JPEG:
        return "jpg";
    case ImageFormat::BMP:
        return "bmp";
    case ImageFormat::TGA:
        return "tga";
    case ImageFormat::HDR:
        return "hdr";
    case ImageFormat::EXR:
        return "exr";
    case ImageFormat::TIFF:
        return "tiff";
    case ImageFormat::PSD:
        return "psd";
    default:
        return "png";
    }
}

std::vector<std::string> ImageIO::GetSupportedReadFormats() {
    return {"png", "jpg", "jpeg", "bmp", "tga", "hdr", "psd", "gif"};
}

std::vector<std::string> ImageIO::GetSupportedWriteFormats() {
    return {"png", "jpg", "jpeg", "bmp", "tga", "hdr"};
}

std::string ImageIO::GetFilterString() {
    return "Image Files (*.png;*.jpg;*.jpeg;*.bmp;*.tga;*.hdr;*.psd)\0*.png;*.jpg;*.jpeg;*.bmp;*.tga;*.hdr;*.psd\0"
           "PNG Files (*.png)\0*.png\0"
           "JPEG Files (*.jpg;*.jpeg)\0*.jpg;*.jpeg\0"
           "BMP Files (*.bmp)\0*.bmp\0"
           "TGA Files (*.tga)\0*.tga\0"
           "HDR Files (*.hdr)\0*.hdr\0"
           "All Files (*.*)\0*.*\0\0";
}

#ifdef _WIN32

std::string ImageIO::OpenFileDialog(const std::string& title) {
    OPENFILENAMEA ofn;
    char szFile[MAX_PATH] = {0};
    static const std::string filter = GetFilterString();

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = title.c_str();
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(ofn.lpstrFile);
    }
    return "";
}

std::string ImageIO::SaveFileDialog(const std::string& title, ImageFormat defaultFormat) {
    OPENFILENAMEA ofn;
    char szFile[MAX_PATH] = {0};
    static const std::string filter = GetFilterString();
    const std::string extension = GetFormatExtension(defaultFormat);

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = title.c_str();
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    ofn.lpstrDefExt = extension.c_str();

    if (GetSaveFileNameA(&ofn) == TRUE) {
        return std::string(ofn.lpstrFile);
    }
    return "";
}

std::vector<std::string> ImageIO::OpenMultipleFilesDialog(const std::string& title) {
    OPENFILENAMEA ofn;
    char szFile[4096] = {0};
    static const std::string filter = GetFilterString();

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = filter.c_str();
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = title.c_str();
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_NOCHANGEDIR;

    std::vector<std::string> files;
    if (GetOpenFileNameA(&ofn) != TRUE) {
        return files;
    }

    std::string directory(szFile);
    char* p = szFile + directory.length() + 1;
    if (*p == 0) {
        files.push_back(directory);
        return files;
    }

    while (*p) {
        const std::string filename(p);
        files.push_back(directory + "\\" + filename);
        p += filename.length() + 1;
    }
    return files;
}

#else

namespace {
std::string TrimNewline(std::string value) {
    while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) {
        value.pop_back();
    }
    return value;
}

std::string RunDialogCommand(const std::string& command) {
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return "";
    }

    std::string result;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        result += buffer;
    }
    const int status = pclose(pipe);
    if (status != 0) {
        return "";
    }
    return TrimNewline(result);
}
} // namespace

std::string ImageIO::OpenFileDialog(const std::string& title) {
    std::string escapedTitle = title;
    std::replace(escapedTitle.begin(), escapedTitle.end(), '"', '\'');

#if defined(__APPLE__)
    return RunDialogCommand("osascript -e 'POSIX path of (choose file with prompt \"" + escapedTitle + "\")'");
#else
    std::string path = RunDialogCommand("zenity --file-selection --title=\"" + escapedTitle + "\" 2>/dev/null");
    if (!path.empty()) {
        return path;
    }
    return RunDialogCommand("kdialog --getopenfilename . 2>/dev/null");
#endif
}

std::string ImageIO::SaveFileDialog(const std::string& title, ImageFormat) {
    std::string escapedTitle = title;
    std::replace(escapedTitle.begin(), escapedTitle.end(), '"', '\'');

#if defined(__APPLE__)
    return RunDialogCommand("osascript -e 'POSIX path of (choose file name with prompt \"" + escapedTitle + "\")'");
#else
    std::string path = RunDialogCommand("zenity --file-selection --save --confirm-overwrite --title=\"" + escapedTitle
                                        + "\" 2>/dev/null");
    if (!path.empty()) {
        return path;
    }
    return RunDialogCommand("kdialog --getsavefilename . 2>/dev/null");
#endif
}

std::vector<std::string> ImageIO::OpenMultipleFilesDialog(const std::string& title) {
    std::string escapedTitle = title;
    std::replace(escapedTitle.begin(), escapedTitle.end(), '"', '\'');

#if defined(__APPLE__)
    const std::string raw = RunDialogCommand(
        "osascript -e 'set f to choose file with multiple selections allowed true with prompt \"" + escapedTitle
        + "\"' -e 'set t to \"\"' -e 'repeat with i in f' -e 'set t to t & POSIX path of i & linefeed' -e 'end repeat' -e 't'");
#else
    std::string raw = RunDialogCommand(
        "zenity --file-selection --multiple --separator='\\n' --title=\"" + escapedTitle + "\" 2>/dev/null");
    if (raw.empty()) {
        raw = RunDialogCommand("kdialog --getopenfilename . --multiple --separate-output 2>/dev/null");
    }
#endif

    std::vector<std::string> files;
    std::stringstream ss(raw);
    std::string line;
    while (std::getline(ss, line, '\n')) {
        line = TrimNewline(line);
        if (!line.empty()) {
            files.push_back(line);
        }
    }
    return files;
}
#endif

void ImageIO::HandleFileDrop(const std::vector<std::string>& files) {
    auto& app = Application::Get();
    for (const auto& file : files) {
        auto image = LoadImage(file);
        if (!image) {
            continue;
        }
        app.GetLayerStack().CreateLayerFromImage(image, std::filesystem::path(file).filename().string());
    }
}

std::shared_ptr<Project> ImageIO::LoadProject(const std::string&) {
    return nullptr;
}

bool ImageIO::SaveProject(std::shared_ptr<Project>, const std::string&) {
    return false;
}

} // namespace ProImageEditor
