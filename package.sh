#!/bin/bash
# Package creation script for SF-SDK

set -e

# Configuration
PACKAGE_NAME="libsf"
VERSION="1.0.0"
ARCH="amd64"
MAINTAINER="Lenik <libsf@bodz.net>"
DESCRIPTION="Secure File System SDK - Command line tools and libraries for secure file system operations"

# Directories
BUILD_DIR="build"
PACKAGE_DIR="${BUILD_DIR}/${PACKAGE_NAME}_${VERSION}_${ARCH}"
DEBIAN_DIR="${PACKAGE_DIR}/DEBIAN"

echo "Creating package for SF-SDK v${VERSION}..."

# Clean and create build directory
rm -rf ${BUILD_DIR}
mkdir -p ${DEBIAN_DIR}

# Create directory structure
mkdir -p ${PACKAGE_DIR}/usr/bin
mkdir -p ${PACKAGE_DIR}/usr/lib/libsf
mkdir -p ${PACKAGE_DIR}/usr/include/sf
mkdir -p ${PACKAGE_DIR}/usr/share/doc/libsf
mkdir -p ${PACKAGE_DIR}/usr/share/man/man1

# Build the project
echo "Building project..."
if [ -d "builddir" ]; then
    rm -rf builddir
fi
meson setup builddir --prefix=/usr
meson compile -C builddir

# Copy binaries
echo "Copying binaries..."
cp builddir/sf-cmd ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-ls ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-tree ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-push ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-pull ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-format ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-burn ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-rsync ${PACKAGE_DIR}/usr/bin/
cp builddir/sf-du ${PACKAGE_DIR}/usr/bin/

# Copy libraries
echo "Copying libraries..."
if [ -d "lib/linux/x86_64" ]; then
    cp lib/linux/x86_64/* ${PACKAGE_DIR}/usr/lib/libsf/ 2>/dev/null || true
fi

# Copy headers
echo "Copying headers..."
cp include/*.h ${PACKAGE_DIR}/usr/include/sf/

# Copy documentation
echo "Copying documentation..."
if [ -f "README.md" ]; then
    cp README.md ${PACKAGE_DIR}/usr/share/doc/libsf/
fi
if [ -f "LICENSE" ]; then
    cp LICENSE ${PACKAGE_DIR}/usr/share/doc/libsf/
fi

# Create changelog
cat > ${PACKAGE_DIR}/usr/share/doc/libsf/changelog << EOF
libsf (${VERSION}) unstable; urgency=low

  * Added stat command for file system statistics
  * Complete command line interface for secure file operations
  * FUSE filesystem support
  * GUI and burner applications

 -- Lenik <libsf@bodz.net>  $(date -R)
EOF

# Create control file
cat > ${DEBIAN_DIR}/control << EOF
Package: ${PACKAGE_NAME}
Version: ${VERSION}
Section: utils
Priority: optional
Architecture: ${ARCH}
Depends: libc6 (>= 2.17), libmagic1, libfuse2
Maintainer: ${MAINTAINER}
Description: ${DESCRIPTION}
 SF-SDK provides a comprehensive set of command-line tools and libraries
 for working with secure file systems. It includes utilities for file
 operations, directory management, and system administration tasks.
 .
 Key features:
  - Complete command-line interface (sf-cmd)
  - File system utilities (ls, tree, push, pull, etc.)
  - FUSE filesystem support
  - Secure file operations with encryption support
  - Cross-platform compatibility
EOF

# Create postinst script
cat > ${DEBIAN_DIR}/postinst << 'EOF'
#!/bin/bash
set -e

# Add /usr/lib/libsf to library path
echo "/usr/lib/libsf" > /etc/ld.so.conf.d/libsf.conf
ldconfig

# Create symlinks for common commands
ln -sf /usr/bin/sf-cmd /usr/local/bin/sfcmd 2>/dev/null || true

exit 0
EOF

# Create prerm script
cat > ${DEBIAN_DIR}/prerm << 'EOF'
#!/bin/bash
set -e

# Remove symlinks
rm -f /usr/local/bin/sfcmd

exit 0
EOF

# Create postrm script
cat > ${DEBIAN_DIR}/postrm << 'EOF'
#!/bin/bash
set -e

if [ "$1" = "purge" ]; then
    # Remove library configuration
    rm -f /etc/ld.so.conf.d/libsf.conf
    ldconfig
fi

exit 0
EOF

# Make scripts executable
chmod 755 ${DEBIAN_DIR}/postinst
chmod 755 ${DEBIAN_DIR}/prerm
chmod 755 ${DEBIAN_DIR}/postrm

# Copy man pages
echo "Copying man pages..."
mkdir -p ${PACKAGE_DIR}/usr/share/man/man1
mkdir -p ${PACKAGE_DIR}/usr/share/man/sf-cmd

# Copy all man pages from man/man1/ directory
if [ -d "man/man1" ]; then
    cp man/man1/*.1 ${PACKAGE_DIR}/usr/share/man/man1/
else
    echo "Warning: man/man1 directory not found, skipping main man pages"
fi

# Copy cmd-specific man pages from src/cmd/ directory (*.1 files)
if [ -f "src/cmd/*.1" ]; then
    cp src/cmd/*.1 ${PACKAGE_DIR}/usr/share/man/sf-cmd/ 2>/dev/null || true
else
    echo "Warning: No .1 man pages found in src/cmd/, skipping cmd man pages"
fi

# Compress man pages (if they exist)
if [ -n "$(ls -A ${PACKAGE_DIR}/usr/share/man/man1/*.1 2>/dev/null)" ]; then
    gzip -9 ${PACKAGE_DIR}/usr/share/man/man1/*.1
fi
if [ -n "$(ls -A ${PACKAGE_DIR}/usr/share/man/sf-cmd/*.1 2>/dev/null)" ]; then
    gzip -9 ${PACKAGE_DIR}/usr/share/man/sf-cmd/*.1
fi

# Calculate installed size
INSTALLED_SIZE=$(du -sk ${PACKAGE_DIR} | cut -f1)
echo "Installed-Size: ${INSTALLED_SIZE}" >> ${DEBIAN_DIR}/control

# Build the package
echo "Building Debian package..."
dpkg-deb --build ${PACKAGE_DIR}

# Create tarball package
echo "Creating tarball package..."
cd ${BUILD_DIR}
tar -czf ${PACKAGE_NAME}-${VERSION}-linux-${ARCH}.tar.gz -C ${PACKAGE_NAME}_${VERSION}_${ARCH} .
cd ..

echo "Package creation complete!"
echo "Debian package: ${BUILD_DIR}/${PACKAGE_NAME}_${VERSION}_${ARCH}.deb"
echo "Tarball package: ${BUILD_DIR}/${PACKAGE_NAME}-${VERSION}-linux-${ARCH}.tar.gz"
