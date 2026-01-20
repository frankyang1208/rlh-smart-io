#!/bin/sh

# Check parameter
if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <base_directory_name>"
    exit 1
fi

SRC_DIR="/home/arm/smart/build-openstlinuxweston-myd-yf13x-emmc/tmp-glibc/deploy/images/myd-yf13x-emmc"
FLASHLAYOUT_SRC="/home/arm/smart/FlashLayout_emmc_myb-stm32mp135x-512m-optee.tsv"

# Generate timestamp: YYYYMMDDHH
TIMESTAMP=$(date +"%Y%m%d%H")

DST_DIR="/home/arm/Documents/firmware/$1-$TIMESTAMP"

# Check source directory exists
if [ ! -d "$SRC_DIR" ]; then
    echo "Error: source directory '$SRC_DIR' not found"
    exit 1
fi

# Copy directory
cp -a "$SRC_DIR" "$DST_DIR" || exit 1
cd "$DST_DIR" || exit 1

# --------------------------------------------------
# Remove all regular files except target ext4 images
# --------------------------------------------------
find . -maxdepth 1 -type f ! -name "*.ext4" -exec rm -f {} \;

# --------------------------------------------------
# Remove symbolic links ONLY
# --------------------------------------------------
find . -maxdepth 1 -type l -exec rm -f {} \;

# --------------------------------------------------
# Rename image files (remove timestamp + fs suffix)
# --------------------------------------------------

for f in *-*.bootfs.ext4; do
    [ -f "$f" ] || continue
    mv "$f" "$(echo "$f" | sed 's/-[0-9]\{14\}\.bootfs//')"
done

for f in *-*.vendorfs.ext4; do
    [ -f "$f" ] || continue
    mv "$f" "$(echo "$f" | sed 's/-[0-9]\{14\}\.vendorfs//')"
done

for f in *-*.rootfs.ext4; do
    [ -f "$f" ] || continue
    mv "$f" "$(echo "$f" | sed 's/-[0-9]\{14\}\.rootfs//')"
done

for f in *-*.userfs.ext4; do
    [ -f "$f" ] || continue
    mv "$f" "$(echo "$f" | sed 's/-[0-9]\{14\}\.userfs//')"
done

# --------------------------------------------------
# Copy FlashLayout TSV into optee directory
# --------------------------------------------------
FLASHLAYOUT_DST="flashlayout_myir-image-core/optee"

if [ -f "$FLASHLAYOUT_SRC" ]; then
    mkdir -p "$FLASHLAYOUT_DST"
    cp -f "$FLASHLAYOUT_SRC" "$FLASHLAYOUT_DST/"
else
    echo "Warning: FlashLayout file not found: $FLASHLAYOUT_SRC"
fi

echo "Done. Directory prepared: $DST_DIR"
