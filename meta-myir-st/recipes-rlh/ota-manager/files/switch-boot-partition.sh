#!/bin/bash
# /usr/bin/switch-boot-partition.sh - 非交互式版本

set -e

LOG_FILE="/var/log/boot-switch.log"

log() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S')] $1" | tee -a "$LOG_FILE"
}

# Get current boot PARTUUID and device from /proc/cmdline
get_current_boot_info() {
    local cmdline=$(cat /proc/cmdline 2>/dev/null)
    
    if [ -z "$cmdline" ]; then
        echo "ERROR: Cannot read /proc/cmdline" >&2
        return 1
    fi
    
    local root_param=$(echo "$cmdline" | grep -o 'root=[^ ]*' | head -1)
    
    if [ -z "$root_param" ]; then
        echo "ERROR: No root= parameter found in /proc/cmdline" >&2
        return 1
    fi
    
    local partuuid=""
    
    if [[ "$root_param" =~ root=PARTUUID=([a-fA-F0-9-]+) ]]; then
        partuuid="${BASH_REMATCH[1]}"
    elif [[ "$root_param" =~ PARTUUID=([a-fA-F0-9-]+) ]]; then
        partuuid="${BASH_REMATCH[1]}"
    fi
    
    if [ -z "$partuuid" ]; then
        echo "ERROR: Failed to extract PARTUUID from: $root_param" >&2
        return 1
    fi
    
    local device=""
    
    if [ -e "/dev/disk/by-partuuid/$partuuid" ]; then
        device=$(readlink -f "/dev/disk/by-partuuid/$partuuid" 2>/dev/null)
    fi
    
    if [ -z "$device" ] || [ ! -b "$device" ]; then
        device=$(findfs "PARTUUID=$partuuid" 2>/dev/null)
    fi
    
    if [ -z "$device" ] || [ ! -b "$device" ]; then
        echo "ERROR: Cannot find device for PARTUUID: $partuuid" >&2
        return 1
    fi
    
    echo "$partuuid:$device"
    return 0
}

# Identify active and inactive partitions
identify_partitions() {
    
    local current_info
    if ! current_info=$(get_current_boot_info); then
        exit 1
    fi
    
    IFS=':' read -r CURRENT_PARTUUID CURRENT_DEVICE <<< "$current_info"
    
    CURRENT_DEVICE_NAME=$(basename "$CURRENT_DEVICE")
    
    if [ "$CURRENT_DEVICE_NAME" = "mmcblk0p8" ]; then
        ACTIVE_PARTITION="/dev/mmcblk0p8"
        INACTIVE_PARTITION="/dev/mmcblk0p10"
        ACTIVE_PARTUUID="$CURRENT_PARTUUID"
        ACTIVE_NAME="primary"
        INACTIVE_NAME="secondary"
    elif [ "$CURRENT_DEVICE_NAME" = "mmcblk0p10" ]; then
        ACTIVE_PARTITION="/dev/mmcblk0p10"
        INACTIVE_PARTITION="/dev/mmcblk0p8"
        ACTIVE_PARTUUID="$CURRENT_PARTUUID"
        ACTIVE_NAME="secondary"
        INACTIVE_NAME="primary"
    else
        exit 1
    fi
    
    if [ ! -b "$ACTIVE_PARTITION" ]; then
        exit 1
    fi
    
    if [ ! -b "$INACTIVE_PARTITION" ]; then
        exit 1
    fi
    
    INACTIVE_PARTUUID=$(blkid "$INACTIVE_PARTITION" -s PARTUUID -o value 2>/dev/null)
    if [ -z "$INACTIVE_PARTUUID" ]; then
        log "ERROR: Cannot get PARTUUID for $INACTIVE_PARTITION"
        exit 1
    fi
    
    ACTIVE_LABEL=$(blkid "$ACTIVE_PARTITION" -s LABEL -o value 2>/dev/null || echo "unknown")
    INACTIVE_LABEL=$(blkid "$INACTIVE_PARTITION" -s LABEL -o value 2>/dev/null || echo "unknown")
    
    if [ "$ACTIVE_PARTUUID" = "$INACTIVE_PARTUUID" ]; then
        exit 1
    fi
}

# Update bootloader configuration
# update_bootloader_config() {
#     local target_partuuid="$1"
#       
#     local config_file="/boot/mmc1_extlinux/myb-stm32mp135x-512m_extlinux.conf"
#     if [ ! -f "$config_file" ]; then
#         return 1
#     fi
#     
#     # Backup current configuration
#     cp "$config_file" "${config_file}.backup"
#     
#     # Update PARTUUID in the file
#     sed -i "s|root=PARTUUID=[a-f0-9-]*|root=PARTUUID=$target_partuuid|g" "$config_file"
#     
#     if ! grep -q "root=PARTUUID=$target_partuuid" "$config_file"; then
#         return 1
#     fi
#     
#     # ===================================================
#     # ADDED: Backup database before reboot
#     # ===================================================
#     # Backup the entire database
#     if mysqldump -uroot -prlh@admin smart_db > /usr/local/smart_upgrade.sql 2>/dev/null; then
#         # Check if backup was successful
#         if [ -s /usr/local/smart_upgrade.sql ]; then
#             # Count tables in backup
#             table_count=$(grep -c "^CREATE TABLE" /usr/local/smart_upgrade.sql || echo "unknown")
#             log "Number of tables backed up: $table_count"
#             
#             # Set proper permissions
#             chmod 644 /usr/local/smart_upgrade.sql
#         else
#             rm -f /usr/local/smart_upgrade.sql
#         fi
#     else
#         log "WARNING: Failed to backup database"
#         log "Check MySQL status and credentials"
#         rm -f /usr/local/smart_upgrade.sql
#     fi
#     
#     # Create system upgrade flag
#     touch /usr/local/.system_upgraded
#     chmod 644 /usr/local/.system_upgraded
#     
#     # Verify files were created
#     if [ -f /usr/local/.system_upgraded ]; then
#         log "System upgrade flag created successfully"
#     fi
#     
#     if [ -f /usr/local/smart_upgrade.sql ]; then
#         log "Database backup available at: /usr/local/smart_upgrade.sql"
#     fi
#     # ===================================================
#     
#     return 0
# }

update_bootloader_config_atomic() {
    local target_partuuid="$1"
    local config_file="/boot/mmc1_extlinux/myb-stm32mp135x-512m_extlinux.conf"
    local tmp="${config_file}.tmp"

    # Ensure /boot is mounted
    mountpoint -q /boot || mount /boot

    # Backup current configuration
    cp "$config_file" "${config_file}.backup"

    # Update PARTUUID atomically
    sed "s|root=PARTUUID=[a-fA-F0-9-]*|root=PARTUUID=$target_partuuid|g" \
        "$config_file" > "$tmp"

    # Verify update
    grep -q "root=PARTUUID=$target_partuuid" "$tmp" || {
        echo "ERROR: root PARTUUID not updated"
        rm -f "$tmp"
        return 1
    }

    sync
    mv "$tmp" "$config_file"
    sync

    # ===================================================
    # Backup database before reboot
    # ===================================================
    local db_backup="/usr/local/smart_upgrade.sql"
    if mysqldump -uroot -prlh@admin smart_db > "$db_backup" 2>/dev/null; then
        if [ -s "$db_backup" ]; then
            local table_count
            table_count=$(grep -c "^CREATE TABLE" "$db_backup" || echo "unknown")
            echo "INFO: Number of tables backed up: $table_count"
            chmod 644 "$db_backup"
        else
            rm -f "$db_backup"
            echo "WARNING: Database backup is empty"
        fi
    else
        echo "WARNING: Failed to backup database"
        rm -f "$db_backup"
    fi

    # Create system upgrade flag
    local upgrade_flag="/usr/local/.system_upgraded"
    touch "$upgrade_flag"
    chmod 644 "$upgrade_flag"

    if [ -f "$upgrade_flag" ]; then
        echo "INFO: System upgrade flag created successfully"
    fi

    if [ -f "$db_backup" ]; then
        echo "INFO: Database backup available at: $db_backup"
    fi
    # ===================================================

    return 0
}


# Non-interactive reboot function
perform_reboot() {
    # log "=== Ready to reboot ==="
    # log "Switching from: $ACTIVE_PARTUUID ($ACTIVE_LABEL)"
    # log "Switching to:   $INACTIVE_PARTUUID ($INACTIVE_LABEL)"
    
    # Create reboot marker file
#     cat > "/tmp/boot-switch-pending" << EOF
# active_partuuid=$ACTIVE_PARTUUID
# new_partuuid=$INACTIVE_PARTUUID
# active_device=$ACTIVE_PARTITION
# new_device=$INACTIVE_PARTITION
# config_file=/boot/mmc1_extlinux/myb-stm32mp135x-512m_extlinux.conf
# switch_time=$(date +%s)
# EOF
    
    #log "Reboot marker created: /tmp/boot-switch-pending"
    #log "Initiating reboot in 3 seconds..."
    
    # Short countdown (non-interactive)
    sleep 1
    
    # log "Executing reboot command..."
    
    # Execute reboot (non-interactive)
    reboot
}


create_ota_markers() {
    log "Creating OTA rollback markers in /boot"

    echo "$ACTIVE_PARTUUID"   > /boot/.ota_prev_partuuid
    echo "$INACTIVE_PARTUUID" > /boot/.ota_target_partuuid
    echo 0                    > /boot/.ota_attempts
    touch /boot/.ota_pending

    sync
}


# Main function - simplified non-interactive version
main() {
    local action="${1:-switch}"
    
    case "$action" in
        switch)
            log "=== Starting automatic boot partition switch ==="
            
            # 1. Identify partitions
            identify_partitions
            
            # 2. Update bootloader configuration
            if ! update_bootloader_config_atomic "$INACTIVE_PARTUUID"; then
                log "ERROR: Failed to update bootloader configuration"
                exit 1
            fi
            
            # 2.5 Create OTA rollback metadata  ← ADD THIS
            create_ota_markers
            
            # 3. Perform reboot (non-interactive)
            perform_reboot
            ;;
            
        info|status)
            echo "Current boot information:"
            echo "Kernel cmdline: $(cat /proc/cmdline)"
            
            local current_info
            if current_info=$(get_current_boot_info); then
                IFS=':' read -r partuuid device <<< "$current_info"
                echo "Current device: $device"
                echo "Current PARTUUID: $partuuid"
            fi
            ;;
            
        test)
            identify_partitions
            echo "Test successful:"
            echo "  Active: $ACTIVE_PARTITION ($ACTIVE_PARTUUID)"
            echo "  Inactive: $INACTIVE_PARTITION ($INACTIVE_PARTUUID)"
            ;;
            
        help|--help|-h)
            echo "Usage: $0 [command]"
            echo "Commands:"
            echo "  switch    Switch to inactive partition and reboot (non-interactive)"
            echo "  info      Show current boot information"
            echo "  test      Test partition identification"
            echo "  help      Show this help"
            ;;
            
        *)
            echo "Unknown command: $action"
            echo "Use '$0 help' for usage information"
            exit 1
            ;;
    esac
}

# Run main function
main "$@"