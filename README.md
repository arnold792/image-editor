# Pro Image Editor

A professional-grade image editing application built with C++, OpenGL 4.5+, and modern graphics techniques.

## Features

### Core Functionality
- **Multi-layer editing** with blend modes and masks
- **Non-destructive effects** through node-based workflow
- **GPU-accelerated** rendering and processing
- **Undo/Redo** history with memory management
- **HDR support** with tone mapping
- **Professional UI** with customizable docking layout

### Tools
- **Brush Tool** - Pressure-sensitive with custom brush shapes
- **Selection Tools** - Rectangle, Lasso, Polygon, Magic Wand
- **Clone Stamp** - Clone content from one area to another
- **Eraser Tool** - Non-destructive erasing with feathering
- **Transform Tools** - Scale, rotate, skew, perspective

### Filters & Effects
- **Blur** - Gaussian blur with multi-pass optimization
- **Sharpen** - Unsharp mask with edge detection
- **Color Grading** - Professional color adjustments (Exposure, Contrast, Saturation, Temperature, Tint, HSL)
- **Tone Mapping** - ACES, Reinhard, Uncharted 2, AgX algorithms
- **Vignette** - Customizable darkening effect
- **Chromatic Aberration** - Lens distortion effects
- **Film Grain** - Procedural noise-based grain
- **Edge Detection** - Sobel, Prewitt, Laplacian operators

### Advanced Features
- **Layer Stack** - Hierarchical layer organization
- **Layer Masks** - Pixel-perfect layer control
- **Adjustment Layers** - Non-destructive color adjustments
- **Node Editor** - Visual workflow for complex edits
- **Plugin System** - Extensible architecture for custom filters
- **Color Space** - Linear RGB, sRGB, Adobe RGB support
- **Histogram** - Real-time color distribution analysis
- **Command History** - Full undo/redo with smart memory management

## Project Structure

```
ImageEditor/
├── CMakeLists.txt              # Main build configuration
├── include/                    # Header files
│   ├── core/                   # Core functionality
│   ├── filters/                # Filter implementations
│   ├── graphics/               # Graphics subsystem
│   ├── image/                  # Image processing
│   ├── layers/                 # Layer system
│   ├── nodes/                  # Node graph system
│   ├── plugin/                 # Plugin interface
│   ├── tools/                  # Tool implementations
│   ├── ui/                     # User interface
│   └── utils/                  # Utilities
├── src/                        # Implementation files
│   ├── core/
│   ├── filters/
│   ├── graphics/
│   ├── image/
│   ├── layers/
│   ├── nodes/
│   ├── plugin/
│   ├── tools/
│   ├── ui/
│   └── utils/
├── shaders/                    # GLSL shader files
│   ├── core/                   # Core rendering shaders
│   ├── blending/               # Layer blending modes
│   ├── filters/                # Filter shaders
│   └── effects/                # Effect shaders
├── resources/                  # Resources (fonts, layouts, etc.)
├── external/                   # External dependencies
├── build/                      # Build output directory
├── main.cpp                    # Application entry point
├── build.sh                    # Linux/macOS build script
├── build.bat                   # Windows build script
└── setup_dependencies.sh       # Dependency setup script
```

## Building

### Prerequisites

- **C++ Compiler**: GCC 10+, Clang 12+, or MSVC 2019+
- **CMake**: Version 3.20 or higher
- **OpenGL**: 4.5+ capable GPU and drivers
- **Git**: For cloning dependencies

### Linux/macOS

```bash
# 1. Setup dependencies
chmod +x setup_dependencies.sh
./setup_dependencies.sh

# 2. Build in Release mode
chmod +x build.sh
./build.sh Release

# 3. Run the application
./install/bin/ProImageEditor
```

### Windows

```batch
:: 1. Setup dependencies
setup_dependencies.sh

:: 2. Build in Release mode
build.bat Release

:: 3. Run the application
install\bin\ProImageEditor.exe
```

## Dependencies

### External Libraries
- **GLFW 3.3+** - Window management and input
- **GLAD** - OpenGL loader
- **GLM 0.9.9+** - Mathematics library
- **Dear ImGui** - User interface framework
- **STB** - Image loading and processing

### Build Requirements
- **CMake 3.20+**
- **C++17 compiler**
- **OpenGL 4.5+ drivers**

## Architecture

### Graphics Pipeline
1. **Scene Composition** - Render layers to composite framebuffer
2. **Filter Pipeline** - Apply filters and effects
3. **Tone Mapping** - Convert HDR to display-ready image
4. **UI Rendering** - ImGui interface rendering
5. **Screen Display** - Final output to screen

### Layer System
- **Layer Stack** - Manages all layers
- **Blend Modes** - 20+ blend mode implementations
- **Layer Masks** - Per-pixel visibility control
- **Adjustment Layers** - Non-destructive color adjustments

### Tool System
- **Tool Manager** - Manages active tool and tool switching
- **Tool Context** - Passes input and canvas state to tools
- **Undo/Redo Integration** - Automatic command creation

### Plugin Architecture
- **Plugin Interface** - Standard API for plugins
- **Dynamic Loading** - Load/unload plugins at runtime
- **Host API** - Comprehensive API for plugin access
- **Shader Compilation** - Compile custom shaders from plugins

## Performance Optimization

- **Multi-pass Filters** - Separable kernel optimization
- **Lazy Evaluation** - Only process when needed
- **GPU Acceleration** - All heavy processing on GPU
- **Thread Pool** - Multi-threaded task execution
- **Memory Management** - Smart undo history trimming
- **Viewport Optimization** - Only render visible region

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Ctrl+N | New Project |
| Ctrl+O | Open |
| Ctrl+S | Save |
| Ctrl+Shift+S | Save As |
| Ctrl+E | Export |
| Ctrl+Z | Undo |
| Ctrl+Y | Redo |
| Ctrl+Shift+N | New Layer |
| Ctrl+J | Duplicate Layer |
| Ctrl+E | Merge Down |
| B | Brush Tool |
| E | Eraser Tool |
| V | Move Tool |
| M | Rectangle Select |
| L | Lasso Select |
| W | Magic Wand |
| S | Clone Stamp |
| [ / ] | Decrease/Increase Brush Size |
| X | Swap Colors |
| Space+Drag | Pan Canvas |
| Scroll | Zoom |
| Ctrl+A | Select All |
| Ctrl+D | Deselect |

## Advanced Usage

### Custom Filters
Create custom filters by extending the `Filter` base class and registering with `FilterFactory`:

```cpp
class MyFilter : public Filter {
public:
    MyFilter() : Filter("My Filter", "Custom") {
        // Add parameters
    }
    
    void Apply(std::shared_ptr<Texture> input, 
               std::shared_ptr<Framebuffer> output) override {
        // Implementation
    }
};

// Register
FilterFactory::Get().Register("MyFilter", "Custom", 
    []() { return std::make_shared<MyFilter>(); });
```

### Node Editor Workflow
1. Add source nodes (Image input, noise generators)
2. Connect processing nodes (filters, adjustments)
3. Connect to output node
4. Process to apply all operations

### Plugin Development
Create a plugin implementing `IPlugin` interface:

```cpp
class MyPlugin : public IPlugin {
public:
    PluginInfo GetInfo() const override {
        return {"My Plugin", {1, 0, 0}, "Author", "Description"};
    }
    
    bool Initialize(IPluginHostAPI* api) override {
        // Initialization
        return true;
    }
};
```

## Configuration

### Settings File
User settings are stored in `~/.proimageeditor/settings.ini`:

```ini
[Window]
width=1920
height=1080
maximized=false

[Graphics]
antialiasing=true
vsync=true

[Performance]
threadPoolSize=4
maxMemoryMB=2048
```

## Troubleshooting

### Black Screen or Rendering Issues
- Check OpenGL version (requires 4.5+)
- Update GPU drivers
- Verify GLAD headers are properly generated

### Performance Issues
- Reduce filter quality settings
- Disable preview while editing
- Check available GPU memory
- Close other GPU-intensive applications

### Compilation Errors
- Ensure C++17 or later compiler
- Check CMake version (3.20+)
- Verify all dependencies are installed
- Clean build directory: `rm -rf build/ && cmake`

## Contributing

Contributions are welcome! Please:
1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## License

This project is licensed under the MIT License.

## Future Roadmap

- [ ] Video editing capabilities
- [ ] Batch processing
- [ ] Advanced neural network filters (upscaling, denoising)
- [ ] CUDA acceleration for additional filters
- [ ] Full color management (ICC profiles)
- [ ] Animation and keyframe support
- [ ] Smart healing and content-aware fill
- [ ] Perspective correction tools
- [ ] Automated image enhancement
- [ ] WebGL export for browser compatibility

## Documentation

For detailed API documentation, see the [API Reference](docs/API.md).

For shader development guide, see [Shader Guide](docs/SHADERS.md).

For plugin development guide, see [Plugin Guide](docs/PLUGINS.md).

## Support

For issues, feature requests, or questions:
- Open an issue on GitHub
- Check existing documentation
- Review code examples in `src/`

## Acknowledgments

- Built with [Dear ImGui](https://github.com/ocornut/imgui)
- Graphics powered by [OpenGL](https://www.opengl.org/)
- Mathematics by [GLM](https://glm.g-truc.net/)
- Window management with [GLFW](https://www.glfw.org/)
# image-editor
