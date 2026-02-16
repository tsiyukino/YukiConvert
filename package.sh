#!/bin/bash

echo "Creating minimal portable package..."

# Create clean distribution folder
DIST_DIR="YukiConvert-Portable"
rm -rf "$DIST_DIR"
mkdir -p "$DIST_DIR"
mkdir -p "$DIST_DIR/platforms"
mkdir -p "$DIST_DIR/styles"
mkdir -p "$DIST_DIR/imageformats"

cd build

# Copy essential executable
echo "Copying executable..."
cp YukiConvert.exe "../$DIST_DIR/"

# Copy required Qt DLLs (only what we use)
echo "Copying Qt libraries..."
cp Qt6Core.dll "../$DIST_DIR/"
cp Qt6Gui.dll "../$DIST_DIR/"
cp Qt6Widgets.dll "../$DIST_DIR/"

# Copy MinGW runtime (required)
echo "Copying runtime libraries..."
cp libgcc_s_seh-1.dll "../$DIST_DIR/"
cp libstdc++-6.dll "../$DIST_DIR/"
cp libwinpthread-1.dll "../$DIST_DIR/"

# Copy essential platform plugin (REQUIRED for Qt to work)
echo "Copying platform plugin..."
cp platforms/qwindows.dll "../$DIST_DIR/platforms/"

# Copy modern Windows style plugin
echo "Copying style plugin..."
cp styles/qmodernwindowsstyle.dll "../$DIST_DIR/styles/"

# Copy only image format plugins we actually need
echo "Copying image format plugins..."
cp imageformats/qico.dll "../$DIST_DIR/imageformats/"  # For ICO support
cp imageformats/qjpeg.dll "../$DIST_DIR/imageformats/" # For JPG support
cp imageformats/qgif.dll "../$DIST_DIR/imageformats/"  # For GIF support

cd ..

# Calculate sizes
TOTAL_SIZE=$(du -sh "$DIST_DIR" | cut -f1)
FILE_COUNT=$(find "$DIST_DIR" -type f | wc -l)

echo ""
echo "========================================="
echo "✅ Portable package created!"
echo "========================================="
echo "Location: $DIST_DIR/"
echo "Total size: $TOTAL_SIZE"
echo "Files: $FILE_COUNT"
echo ""
echo "Contents:"
ls -lh "$DIST_DIR"/*.dll "$DIST_DIR"/*.exe 2>/dev/null | awk '{print "  " $9 " - " $5}'
echo ""
echo "Removed unnecessary files:"
echo "  ❌ Qt6Network.dll (not used)"
echo "  ❌ Qt6Svg.dll (not critical)"
echo "  ❌ D3Dcompiler_47.dll (DirectX, not needed)"
echo "  ❌ opengl32sw.dll (20 MB software renderer)"
echo "  ❌ generic/, iconengines/, networkinformation/, tls/ folders"
echo "  ❌ All CMake/build files"
echo ""
echo "You can now copy the '$DIST_DIR' folder anywhere!"
