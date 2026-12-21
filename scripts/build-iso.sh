
#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BUILD_DIR="$ROOT_DIR/build"
LIMINE_DIR="$ROOT_DIR/limine-binary"
ISO_ROOT="$BUILD_DIR/iso-root"

ISO_FILE="$BUILD_DIR/neptune-arcade.iso"

if [[ ! -f "$BUILD_DIR/kernel.elf" ]]; then
    echo "Error: kernel.elf has not been built."
    exit 1
fi

if [[ ! -x "$LIMINE_DIR/limine" ]]; then
    echo "Error: Limine utility not found."
    exit 1
fi

rm -rf "$ISO_ROOT"

mkdir -p "$ISO_ROOT/boot/limine"
mkdir -p "$ISO_ROOT/EFI/BOOT"

# Copy Neptune Arcade kernel.
cp "$BUILD_DIR/kernel.elf" \
   "$ISO_ROOT/boot/kernel.elf"

# Copy boot configuration.
cp "$ROOT_DIR/boot/limine.conf" \
   "$ISO_ROOT/boot/limine/limine.conf"

# Copy Limine bootloader files.
cp "$LIMINE_DIR/limine-bios.sys" \
   "$ISO_ROOT/boot/limine/"

cp "$LIMINE_DIR/limine-bios-cd.bin" \
   "$ISO_ROOT/boot/limine/"

cp "$LIMINE_DIR/limine-uefi-cd.bin" \
   "$ISO_ROOT/boot/limine/"

cp "$LIMINE_DIR/BOOTX64.EFI" \
   "$ISO_ROOT/EFI/BOOT/"

# Generate hybrid ISO.
xorriso -as mkisofs \
    -R -r -J \
    -b boot/limine/limine-bios-cd.bin \
    -no-emul-boot \
    -boot-load-size 4 \
    -boot-info-table \
    -hfsplus \
    -apm-block-size 2048 \
    --efi-boot boot/limine/limine-uefi-cd.bin \
    -efi-boot-part \
    --efi-boot-image \
    --protective-msdos-label \
    "$ISO_ROOT" \
    -o "$ISO_FILE"

# Install Limine BIOS boot data.
"$LIMINE_DIR/limine" bios-install "$ISO_FILE"

echo ""
echo "================================"
echo " Neptune Arcade ISO generated"
echo "================================"
echo "$ISO_FILE"
