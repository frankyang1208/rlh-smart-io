#!/bin/bash
# _assets/admin/dd-upgrade.sh
# Shell script for executing partition write operations

set -e

echo "Starting firmware upgrade..."

# 1. Get current partition's PARTUUID
CURRENT_PARTUUID=$(cat /proc/cmdline | grep -o 'root=PARTUUID=[^ ]*' | cut -d= -f2)
echo "Current PARTUUID: $CURRENT_PARTUUID"

# 2. Find corresponding device
if [ -n "$CURRENT_PARTUUID" ]; then
    CURRENT_DEVICE=$(blkid -t PARTUUID="$CURRENT_PARTUUID" -o device 2>/dev/null || echo "")
    echo "Current device: $CURRENT_DEVICE"
else
    CURRENT_DEVICE=""
fi

# 3. Determine target partition
if [ "$CURRENT_DEVICE" = "/dev/mmcblk0p8" ]; then
    TARGET_PARTITION="/dev/mmcblk0p10"
elif [ "$CURRENT_DEVICE" = "/dev/mmcblk0p10" ]; then
    TARGET_PARTITION="/dev/mmcblk0p8"
else
    # Default to p10
    TARGET_PARTITION="/dev/mmcblk0p10"
    echo "Warning: Could not determine current device, defaulting to $TARGET_PARTITION"
fi

echo "Target partition: $TARGET_PARTITION"

# 4. Find the latest firmware file
FIRMWARE_DIR="/usr/local/update"
LATEST_FIRMWARE=""

for file in "$FIRMWARE_DIR"/*.ext4; do
    if [ -f "$file" ]; then
        if [ -z "$LATEST_FIRMWARE" ] || [ "$file" -nt "$LATEST_FIRMWARE" ]; then
            LATEST_FIRMWARE="$file"
        fi
    fi
done

if [ -z "$LATEST_FIRMWARE" ]; then
    echo "Error: No firmware file found in $FIRMWARE_DIR"
    exit 1
fi

echo "Firmware file: $LATEST_FIRMWARE"
FIRMWARE_SIZE=$(stat -c %s "$LATEST_FIRMWARE")
echo "Firmware size: $(($FIRMWARE_SIZE / 1024 / 1024)) MB"

# 5. Unmount target partition (if mounted)
if mount | grep -q "^$TARGET_PARTITION "; then
    echo "Unmounting $TARGET_PARTITION..."
    umount "$TARGET_PARTITION" 2>/dev/null || true
    sleep 1
fi

# 6. Execute dd write operation
echo "Starting dd write..."
dd if="$LATEST_FIRMWARE" of="$TARGET_PARTITION" bs=4M conv=fsync status=progress

# 7. Sync
sync
echo "Write completed successfully"

# 8. Clean up firmware file
echo "Cleaning up..."
rm -f "$LATEST_FIRMWARE"
# 删除同目录下的所有.txt文件
for txt_file in "$FIRMWARE_DIR"/*.txt; do
    if [ -f "$txt_file" ]; then
        rm -f "$txt_file"
        echo "Deleted: $txt_file"
    fi
done

# 9. Log the operation
echo "$(date): Firmware upgrade completed - $LATEST_FIRMWARE -> $TARGET_PARTITION" >> /var/log/ota-upgrade.log

exit 0
