#!/bin/sh
# /usr/bin/validate-rootfs.sh - 修复挂载版本并验证版本号

set -e  # 任何命令失败都会立即退出

# 将标准输出重定向到/dev/null，只输出错误信息
exec 2>&1  # 将stderr重定向到stdout，这样所有输出都能被PHP捕获

# 定义清理函数：删除/usr/local/update/下的所有文件（保留目录）
cleanup_update_dir() {
    echo "Cleaning up update directory..." >&2
    # 删除/usr/local/update/下的所有文件，但不删除目录本身
    if [ -d "/usr/local/update/" ]; then
        # 使用find命令删除所有文件（不包括目录）
        find "/usr/local/update/" -maxdepth 1 -type f -exec rm -f {} \; 2>/dev/null || true
        
        # 可选：同时删除可能的子目录中的文件（但不删除子目录）
        find "/usr/local/update/" -mindepth 2 -type f -exec rm -f {} \; 2>/dev/null || true
        
        # 保持目录结构完整
        echo "Update directory cleaned (files removed, directories kept)" >&2
    fi
}

# 定义错误处理函数
error_exit() {
    local error_msg="$1"
    local cleanup_needed="${2:-1}"  # 默认需要清理
    
    # 输出错误信息
    echo "$error_msg"
    
    # 如果需要清理，则删除更新文件
    if [ "$cleanup_needed" -eq 1 ]; then
        cleanup_update_dir
    fi
    
    exit 1
}

# 1. 查找ext4文件
ROOTFS_FILE=$(find /usr/local/update/ -maxdepth 1 -name "*.ext4" -type f | head -1)
[ -n "$ROOTFS_FILE" ] || error_exit "RESULT:ERROR:NO_EXT4_FILE"

# 2. 检查文件是否存在
[ -f "$ROOTFS_FILE" ] || error_exit "RESULT:ERROR:FILE_NOT_FOUND"

# 3. 检查文件系统类型
MAGIC=""
if command -v od >/dev/null 2>&1; then
    MAGIC=$(od -j 1080 -N 2 -t x2 -An "$ROOTFS_FILE" 2>/dev/null | tr -d ' ' || echo "0000")
elif command -v hexdump >/dev/null 2>&1; then
    MAGIC=$(hexdump -n 2 -s 1080 -e '2/1 "%02X"' "$ROOTFS_FILE" 2>/dev/null || echo "0000")
else
    error_exit "RESULT:ERROR:Bad formatMISSING_COMMAND"
fi

MAGIC=$(echo "$MAGIC" | tr 'A-F' 'a-f')
[ "$MAGIC" = "ef53" ] || [ "$MAGIC" = "53ef" ] || error_exit "RESULT:ERROR:INVALID_FILESYSTEM:$MAGIC"

# 4. 创建临时挂载点
TEMP_MOUNT=$(mktemp -d) || error_exit "RESULT:ERROR:CANNOT_CREATE_TEMP_DIR"

# 5. 尝试挂载
MOUNTED=0
MOUNTED_VIA_LOSETUP=0
LOOP_DEV=""

# 尝试使用losetup挂载
if command -v losetup >/dev/null 2>&1; then
    LOOP_DEV=$(losetup -f 2>/dev/null || echo "")
    if [ -n "$LOOP_DEV" ]; then
        if losetup -r "$LOOP_DEV" "$ROOTFS_FILE" >/dev/null 2>&1; then
            if mount -o ro "$LOOP_DEV" "$TEMP_MOUNT" >/dev/null 2>&1; then
                MOUNTED_VIA_LOSETUP=1
                MOUNTED=1
            else
                losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
                rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
                error_exit "RESULT:ERROR:MOUNT_FAILED_LOSETUP"
            fi
        else
            rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
            error_exit "RESULT:ERROR:LOOP_DEVICE_FAILED"
        fi
    fi
fi

# 如果losetup失败，尝试直接挂载
if [ "${MOUNTED:-0}" -eq 0 ]; then
    if mount -o ro,loop "$ROOTFS_FILE" "$TEMP_MOUNT" >/dev/null 2>&1; then
        MOUNTED=1
    else
        rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
        error_exit "RESULT:ERROR:MOUNT_FAILED_DIRECT"
    fi
fi

# 6. 检查目录结构
REQ_DIRS="bin etc lib usr var"
for d in $REQ_DIRS; do
    [ -d "$TEMP_MOUNT/$d" ] || {
        # 清理挂载资源（不需要清理更新文件）
        umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
        if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
            losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
        fi
        rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
        error_exit "RESULT:ERROR:MISSING_DIR:$d"
    }
done

# 7. 检查关键文件
REQ_FILES="bin/sh etc/passwd etc/fstab"
for f in $REQ_FILES; do
    [ -e "$TEMP_MOUNT/$f" ] || {
        # 清理挂载资源（不需要清理更新文件）
        umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
        if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
            losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
        fi
        rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
        error_exit "RESULT:ERROR:MISSING_FILE:$f"
    }
done

# 8. 版本验证
LOCAL_VERSION_FILE="/var/version"
[ -f "$LOCAL_VERSION_FILE" ] || {
    # 清理挂载资源（不需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:MISSING_LOCAL_VERSION" 0  # 不清理更新文件
}

LOCAL_VERSION=$(cat "$LOCAL_VERSION_FILE" 2>/dev/null | tr -d '\n\r')
[ -n "$LOCAL_VERSION" ] || {
    # 清理挂载资源（不需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:EMPTY_LOCAL_VERSION" 0  # 不清理更新文件
}

ROOTFS_VERSION_FILE="$TEMP_MOUNT/var/version"
[ -f "$ROOTFS_VERSION_FILE" ] || {
    # 清理挂载资源（需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:MISSING_ROOTFS_VERSION"
}

ROOTFS_VERSION=$(cat "$ROOTFS_VERSION_FILE" 2>/dev/null | tr -d '\n\r')
[ -n "$ROOTFS_VERSION" ] || {
    # 清理挂载资源（需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:EMPTY_ROOTFS_VERSION"
}

# 比较版本
LOCAL_PREFIX=$(echo "$LOCAL_VERSION" | sed 's/[0-9]\{12\}$//')
ROOTFS_PREFIX=$(echo "$ROOTFS_VERSION" | sed 's/[0-9]\{12\}$//')
[ "$LOCAL_PREFIX" = "$ROOTFS_PREFIX" ] || {
    # 清理挂载资源（需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:VERSION_PREFIX_MISMATCH:$LOCAL_PREFIX:$ROOTFS_PREFIX"
}

LOCAL_TIME=$(echo "$LOCAL_VERSION" | sed 's/^.*\([0-9]\{12\}\)$/\1/')
ROOTFS_TIME=$(echo "$ROOTFS_VERSION" | sed 's/^.*\([0-9]\{12\}\)$/\1/')

echo "$LOCAL_TIME" | grep -q '^[0-9]\{12\}$' || {
    # 清理挂载资源（不清理更新文件，因为这是本地版本格式错误）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:INVALID_LOCAL_TIME_FORMAT:$LOCAL_TIME" 0
}

echo "$ROOTFS_TIME" | grep -q '^[0-9]\{12\}$' || {
    # 清理挂载资源（需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:INVALID_ROOTFS_TIME_FORMAT:$ROOTFS_TIME"
}

[ "$ROOTFS_TIME" -ge "$LOCAL_TIME" ] || {
    # 清理挂载资源（需要清理更新文件）
    umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
    if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
        losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
    fi
    rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true
    error_exit "RESULT:ERROR:VERSION_DOWNGRADE:$ROOTFS_TIME:$LOCAL_TIME"
}

# 9. 清理挂载资源（验证成功）
umount "$TEMP_MOUNT" >/dev/null 2>&1 || true
if [ "${MOUNTED_VIA_LOSETUP:-0}" -eq 1 ] && [ -n "$LOOP_DEV" ]; then
    losetup -d "$LOOP_DEV" >/dev/null 2>&1 || true
fi
rmdir "$TEMP_MOUNT" >/dev/null 2>&1 || true

# 10. 成功 - 保留更新文件
echo "RESULT:SUCCESS:VALIDATION_PASSED:$ROOTFS_VERSION"
exit 0
