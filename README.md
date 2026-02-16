# YukiConvert

A modern image format converter with a Win11-style dark theme UI built with Qt6.

## Features

- **Multiple Format Support**: Convert between PNG, JPG, BMP, SVG, WEBP, and ICO
- **Live Preview**: See your converted image before saving
- **Format-Specific Settings**: Customizable quality, compression, and size settings
- **Modern UI**: Win11-style dark theme with rounded corners and smooth interactions
- **Easy to Use**: Simple drag-and-drop workflow

## Building

### Requirements
- CMake 3.16 or higher
- Qt 6.x
- C++17 compatible compiler

### Build Instructions

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Running
```bash
./YukiConvert
```

## Usage

1. Select source and target formats from the dropdown menus
2. Click "Upload" to select your image
3. Adjust settings in the right panel (varies by format)
4. Preview the result in real-time
5. Click "Download to" to save the converted image

## Settings by Format

- **ICO**: Icon size, multi-size support
- **JPG**: Quality (1-100%), progressive encoding
- **PNG**: Compression level (0-9), alpha channel preservation
- **WEBP**: Quality (1-100%), lossless option
- **All formats**: Custom width/height with aspect ratio control

## License

MIT License
