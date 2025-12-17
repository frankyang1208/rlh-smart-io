#!/bin/sh
# /usr/bin/validate-rootfs.sh - 修复挂载版本并验证版本号

set -e

echo "=== RootFS Validation Started ==="

# 查找文件
ROOTFS_FILE=$(find /usr/local/update/ -maxdepth 1 -name "*.ext4" -type f | head -1)

if [ -z "$ROOTFS_FILE" ]; then
    echo "ERROR: No .ext4 file found in /usr/local/update/"
    echo "Available files:"
    ls -la /usr/local/update/
    exit 1
fi

echo "File: $ROOTFS_FILE"
FILE_SIZE=$(ls -lh "$ROOTFS_FILE" | awk '{print $5}')
echo "Size: $FILE_SIZE"
echo ""

# 1. Check if file exists
if [ ! -f "$ROOTFS_FILE" ]; then
    echo "ERROR: File not found: $ROOTFS_FILE"
    exit 1
fi

echo "File exists"
echo ""

# 2. Check magic number (ext4 = 0xEF53)
echo "Checking filesystem type..."

MAGIC=""
if command -v od >/dev/null 2>&1; then
    MAGIC=$(od -j 1080 -N 2 -t x2 -An "$ROOTFS_FILE" 2>/dev/null | tr -d ' ' || echo "0000")
elif command -v hexdump >/dev/null 2>&1; then
    MAGIC=$(hexdump -n 2 -s 1080 -e '2/1 "%02X"' "$ROOTFS_FILE" 2>/dev/null || echo "0000")
fi

MAGIC=$(echo "$MAGIC" | tr 'A-F' 'a-f')

if [ "$MAGIC" = "ef53" ] || [ "$MAGIC" = "53ef" ]; then
    echo "Valid ext4 filesystem (magic: $MAGIC)"
    IS_EXT4=1
else
    echo "Warning: Not a standard ext4 magic number ($MAGIC)"
    IS_EXT4=0
fi
echo ""

# 3. Mount test - 修复版本
echo "Testing mount capability..."

# 创建临时目录
TEMP_MOUNT=$(mktemp -d)
echo "Mount point: $TEMP_MOUNT"

# 检查是否有可用的 loop 设备
echo "Checking for loop devices..."

# 方法1：使用 losetup 查找空闲设备
if command -v losetup >/dev/null 2>&1; then
    echo "Using losetup to find free loop device..."
    LOOP_DEV=$(losetup -f 2>/dev/null || echo "")
    
    if [ -n "$LOOP_DEV" ]; then
        echo "Found free loop device: $LOOP_DEV"
        
        # 设置 loop 设备
        if losetup -r "$LOOP_DEV" "$ROOTFS_FILE" 2>&1; then
            echo "Loop device setup successful"
            
            # 挂载
            if mount -o ro "$LOOP_DEV" "$TEMP_MOUNT" 2>&1; then
                echo "Mount successful via losetup"
                MOUNTED_VIA_LOSETUP=1
                MOUNTED=1
            else
                echo "Mount failed even with losetup"
                losetup -d "$LOOP_DEV" 2>/dev/null || true
                MOUNTED_VIA_LOSETUP=0
                MOUNTED=0
            fi
        else
            echo "Failed to setup loop device"
            MOUNTED_VIA_LOSETUP=0
            MOUNTED=0
        fi
    else
        echo "No free loop devices found via losetup"
        MOUNTED_VIA_LOSETUP=0
        MOUNTED=0
    fi
else
    echo "losetup not available"
    MOUNTED_VIA_LOSETUP=0
    MOUNTED=0
fi

# 方法2：如果 losetup 失败，尝试直接挂载
if [ "${MOUNTED:-0}" -eq 0 ]; then
    echo ""
    echo "Trying direct mount..."
    
    # 直接尝试挂载
    if mount -o ro,loop "$ROOTFS_FILE" "$TEMP_MOUNT" 2>&1; then
        echo "Direct mount successful"
        MOUNTED=1
    else
        echo "Direct mount failed"
        MOUNTED=0
    fi
fi

if [ "${MOUNTED:-0}" -eq 0 ]; then
    # 如果所有挂载方法都失败，提供诊断信息
    echo ""
    echo "Mount failed. Diagnostics:"
    echo "1. Check loop module: lsmod | grep loop"
    echo "2. Check loop devices: ls -la /dev/loop*"
    echo "3. Try manually: sudo mount -o ro,loop $ROOTFS_FILE /mnt/test"
    
    # 清理
    rmdir "$TEMP_MOUNT" 2>/dev/null || true
    
    echo ""
    echo "INVALID RootFS - cannot mount"
    exit 1
fi

echo ""
echo "Mount successful"
echo ""

# 4. 检查目录结构
echo "Checking directory structure..."

REQ_DIRS="bin etc lib usr var"
MISSING_DIRS=0

for d in $REQ_DIRS; do
    if [ -d "$TEMP_MOUNT/$d" ]; then
        echo "  OK: $d"
    else
        echo "  MISSING: $d"
        MISSING_DIRS=1
    fi
done

echo ""
echo "Checking critical files..."

REQ_FILES="bin/sh etc/passwd etc/fstab"
MISSING_FILES=0

for f in $REQ_FILES; do
    if [ -e "$TEMP_MOUNT/$f" ]; then
        echo "  OK: $f"
    else
        echo "  MISSING: $f"
        MISSING_FILES=1
    fi
done

# 5. 版本验证功能
echo ""
echo "=== Version Validation ==="

# 检查本地版本文件
LOCAL_VERSION_FILE="/var/version"
if [ ! -f "$LOCAL_VERSION_FILE" ]; then
    echo "ERROR: Local version file not found: $LOCAL_VERSION_FILE"
    MISSING_FILES=1
else
    LOCAL_VERSION=$(cat "$LOCAL_VERSION_FILE" 2>/dev/null | tr -d '\n\r')
    if [ -z "$LOCAL_VERSION" ]; then
        echo "ERROR: Local version file is empty"
        MISSING_FILES=1
    else
        echo "Local version: $LOCAL_VERSION"
    fi
fi

# 检查rootfs中的版本文件
ROOTFS_VERSION_FILE="$TEMP_MOUNT/var/version"
if [ ! -f "$ROOTFS_VERSION_FILE" ]; then
    echo "ERROR: RootFS version file not found: /var/version"
    MISSING_FILES=1
else
    ROOTFS_VERSION=$(cat "$ROOTFS_VERSION_FILE" 2>/dev/null | tr -d '\n\r')
    if [ -z "$ROOTFS_VERSION" ]; then
        echo "ERROR: RootFS version file is empty"
        MISSING_FILES=1
    else
        echo "RootFS version: $ROOTFS_VERSION"
    fi
fi

# 如果两个版本文件都存在，进行版本比较
if [ -n "$LOCAL_VERSION" ] && [ -n "$ROOTFS_VERSION" ]; then
    echo ""
    echo "Comparing versions..."
    
    # 提取前缀部分（时间前面的字符）
    LOCAL_PREFIX=$(echo "$LOCAL_VERSION" | sed 's/[0-9]\{12\}$//')
    ROOTFS_PREFIX=$(echo "$ROOTFS_VERSION" | sed 's/[0-9]\{12\}$//')
    
    echo "Local prefix: '$LOCAL_PREFIX'"
    echo "RootFS prefix: '$ROOTFS_PREFIX'"
    
    # 检查前缀是否相同
    if [ "$LOCAL_PREFIX" != "$ROOTFS_PREFIX" ]; then
        echo "ERROR: Version prefixes do not match!"
        echo "Local prefix: '$LOCAL_PREFIX'"
        echo "RootFS prefix: '$ROOTFS_PREFIX'"
        MISSING_FILES=1
    else
        echo "✓ Version prefixes match"
        
        # 提取时间部分（最后12位数字）
        LOCAL_TIME=$(echo "$LOCAL_VERSION" | sed 's/^.*\([0-9]\{12\}\)$/\1/')
        ROOTFS_TIME=$(echo "$ROOTFS_VERSION" | sed 's/^.*\([0-9]\{12\}\)$/\1/')
        
        echo "Local time: $LOCAL_TIME"
        echo "RootFS time: $ROOTFS_TIME"
        
        # 检查时间格式是否正确（12位数字）
        if ! echo "$LOCAL_TIME" | grep -q '^[0-9]\{12\}$' || ! echo "$ROOTFS_TIME" | grep -q '^[0-9]\{12\}$'; then
            echo "ERROR: Invalid time format. Expected 12 digits (YYYYMMDDHHMM)"
            MISSING_FILES=1
        else
            # 比较时间，ROOTFS时间必须比本地时间更新（数值更大）
            if [ "$ROOTFS_TIME" -gt "$LOCAL_TIME" ]; then
                echo "✓ RootFS version is newer than local version"
                VERSION_VALID=1
            elif [ "$ROOTFS_TIME" -eq "$LOCAL_TIME" ]; then
                echo "WARNING: RootFS version is the same as local version"
                VERSION_VALID=1
            else
                echo "ERROR: RootFS version is older than local version!"
                echo "Cannot downgrade to an older version."
                VERSION_VALID=0
                MISSING_FILES=1
            fi
        fi
    fi
fi

echo ""
FILE_COUNT=$(find "$TEMP_MOUNT" -type f 2>/dev/null | wc -l)
echo "Total files found: $FILE_COUNT"

# 6. 卸载
echo ""
echo "Unmounting..."

# 根据挂载方式卸载
if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ]; then
    umount "$TEMP_MOUNT"
    if [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" 2>/dev/null || true
    fi
else
    umount "$TEMP_MOUNT"
fi

rmdir "$TEMP_MOUNT"
echo "Unmounted successfully"

echo ""
echo "=== Validation Summary ==="

if [ "$MISSING_DIRS" -eq 0 ] && [ "$MISSING_FILES" -eq 0 ]; then
    echo "VALID RootFS - Ready for upgrade"
    exit 0
else
    echo "INVALID RootFS - Missing directories/files or version check failed"
    exit 1
fi