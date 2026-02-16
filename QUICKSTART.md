# Quick Start Guide

## Installation

### Linux/macOS

```bash
# Clone or navigate to project directory
cd ImageEditor

# Setup dependencies
chmod +x setup_dependencies.sh
./setup_dependencies.sh

# Build the project
chmod +x build.sh
./build.sh Release

# Run the application
./install/bin/ProImageEditor
```

### Windows

```batch
cd ImageEditor

:: Setup dependencies
setup_dependencies.sh

:: Build the project
build.bat Release

:: Run the application
install\bin\ProImageEditor.exe
```

## First Steps

### Creating a New Project
1. Launch ProImageEditor
2. Select **File → New** or press `Ctrl+N`
3. Choose image dimensions and color mode
4. Click **Create**

### Opening an Image
1. Select **File → Open** or press `Ctrl+O`
2. Browse to your image file
3. Supported formats: PNG, JPG, TIFF, BMP, PSD
4. Click **Open**

### Basic Editing Workflow

#### 1. Using the Brush Tool
```
1. Press 'B' to activate Brush Tool
2. Select foreground color in Color panel
3. Adjust brush size with '[' and ']' keys
4. Click and drag on canvas to paint
5. Press 'Ctrl+Z' to undo if needed
```

#### 2. Making Selections
```
1. Press 'M' for Rectangle Select
2. Click and drag to create rectangular selection
3. Press 'L' for Lasso Select to draw freehand
4. Press 'W' for Magic Wand to select by color
5. Modify with Shift (Add) and Alt (Subtract)
```

#### 3. Applying Filters
```
1. Go to Filter menu
2. Choose Blur → Gaussian Blur
3. Adjust radius parameter
4. Click Apply
5. Use Preview to see result before committing
```

#### 4. Managing Layers
```
1. Right-click in Layers panel
2. Select "New Layer"
3. Edit the new layer
4. Adjust opacity and blend mode
5. Right-click to delete or merge layers
```

### Common Keyboard Shortcuts

| Action | Shortcut |
|--------|----------|
| New | Ctrl+N |
| Open | Ctrl+O |
| Save | Ctrl+S |
| Export | Ctrl+E |
| Undo | Ctrl+Z |
| Redo | Ctrl+Y |
| Zoom In | Ctrl+Plus |
| Zoom Out | Ctrl+Minus |
| Fit to Window | Ctrl+0 |
| 100% Zoom | Ctrl+1 |

### Tools Quick Reference

| Key | Tool | Purpose |
|-----|------|---------|
| V | Move | Move layers and selections |
| M | Rect Select | Create rectangular selections |
| L | Lasso Select | Draw freehand selections |
| W | Magic Wand | Select by color |
| B | Brush | Paint on layers |
| E | Eraser | Erase content |
| S | Clone Stamp | Clone from source to canvas |
| G | Gradient | Fill with gradient |
| F | Fill | Fill selection with color |
| I | Eyedropper | Sample colors |
| H | Hand | Pan canvas |
| Z | Zoom | Zoom in/out |

## Tips & Tricks

### Brush Tips
- Hold `Space` and drag to pan the canvas
- Hold `Alt` and scroll to zoom
- Use `[` and `]` to adjust brush size on the fly
- Press `X` to swap foreground and background colors

### Selection Tips
- Hold `Shift` to add to selection
- Hold `Alt` to subtract from selection
- Hold `Ctrl+Alt` to intersect selections
- Use Select → All to select entire image
- Use Select → Invert to invert selection

### Layer Tips
- Drag layers in panel to reorder
- Double-click layer name to rename
- Right-click for layer options
- Opacity slider for transparency
- Blend mode dropdown for blending

### Filter Tips
- Use Filter preview before applying
- Chain multiple filters for complex effects
- Undo individual filter steps
- Adjust filter parameters in real-time
- Some filters support multi-pass for better quality

## Performance Tips

### For Large Images
1. Work with lower resolution previews
2. Disable real-time filter preview
3. Use GPU-accelerated filters when available
4. Merge layers when composition is final
5. Export at desired resolution rather than editing large

### Memory Management
1. Monitor memory usage in status bar
2. Trim undo history if memory is low
3. Close unused images
4. Restart application if memory grows excessively
5. Use "Flatten Image" when layer count is high

### GPU Optimization
1. Update your graphics drivers
2. Use NVIDIA CUDA or AMD HIP plugins if available
3. Disable V-Sync for faster interaction (Edit → Preferences)
4. Use OpenGL 4.6 if available (automatic detection)

## Troubleshooting

### Black Screen
- **Issue**: Application starts but shows black window
- **Solution**: 
  - Update GPU drivers
  - Check OpenGL 4.5+ support
  - Try windowed mode: View → Window → Windowed

### Slow Performance
- **Issue**: Editing is sluggish or freezes
- **Solution**:
  - Close other applications
  - Reduce image resolution
  - Disable filter preview
  - Check GPU temperature (may be throttling)

### Crashes on Startup
- **Issue**: Application crashes immediately
- **Solution**:
  - Delete settings: `~/.proimageeditor/settings.ini`
  - Verify OpenGL drivers
  - Check log file: `~/.proimageeditor/log.txt`
  - Try clean rebuild: `rm -rf build/ && ./build.sh Release`

### Missing Fonts
- **Issue**: Text appears garbled or missing
- **Solution**:
  - Install fonts in `resources/fonts/`
  - Restart application
  - Check font file permissions

## Configuration

### Settings File
Location: `~/.proimageeditor/settings.ini`

Common settings:
```ini
[Window]
width=1920
height=1080
maximized=false
vsync=true

[Graphics]
antialiasing=true
anisotropic_filtering=16
max_texture_size=16384

[Performance]
enable_gpu_acceleration=true
thread_pool_size=4
max_undo_history_mb=1024
```

## Getting Help

### Documentation
- Full API documentation: See `docs/API.md`
- Shader development: See `docs/SHADERS.md`
- Plugin creation: See `docs/PLUGINS.md`

### Online Resources
- Official website: [coming soon]
- GitHub repository: [URL]
- Community forum: [URL]
- Issue tracker: [URL]

### Reporting Issues
When reporting a bug, include:
1. Application version (Help → About)
2. Operating system and version
3. GPU model and driver version
4. Steps to reproduce
5. Log file from `~/.proimageeditor/log.txt`
6. Screenshot if applicable

## Next Steps

1. **Explore Filters**: Try different filters to understand capabilities
2. **Create Layers**: Practice layer management and blending
3. **Master Tools**: Become proficient with brush and selection tools
4. **Node Editing**: Experiment with non-destructive node workflow
5. **Create Content**: Start your first project!

## System Requirements

### Minimum
- CPU: Intel i5 or AMD Ryzen 5 (4 cores)
- RAM: 4 GB
- GPU: NVIDIA GTX 960, AMD R9 280X or equivalent
- Storage: 1 GB free space

### Recommended
- CPU: Intel i7 or AMD Ryzen 7 (6+ cores)
- RAM: 16+ GB
- GPU: NVIDIA RTX 3060, AMD RX 5700 XT or equivalent
- Storage: 2-4 GB free space (SSD recommended)

### Software
- Operating System: Windows 10+, macOS 10.14+, Linux (Ubuntu 18.04+)
- OpenGL: 4.5+ support required
- Display: 1920x1080 minimum, 4K recommended

## Advanced Usage

For advanced topics, see:
- [Advanced Filters Guide](docs/ADVANCED_FILTERS.md)
- [Node Editor Tutorial](docs/NODE_EDITOR.md)
- [Plugin Development](docs/PLUGIN_DEVELOPMENT.md)
- [Performance Tuning](docs/PERFORMANCE.md)

Enjoy editing! 🎨
