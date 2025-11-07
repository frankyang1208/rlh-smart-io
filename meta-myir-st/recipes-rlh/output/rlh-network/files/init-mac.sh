#!/bin/bash
MAC_DIR="/etc/machine-mac"

# Function to set persistent MAC for an interface
set_mac() {
    local IFACE="$1"
    local MAC_FILE="${MAC_DIR}/${IFACE}"

    if [ -f "$MAC_FILE" ]; then
        # Read MAC from existing file
        MAC=$(cat "$MAC_FILE")
        echo "Using MAC address from file for $IFACE: $MAC"
        
        # Apply MAC only if different from current
        CURRENT_MAC=$(ip link show "$IFACE" 2>/dev/null | grep -oE 'link/ether [0-9a-f:]+' | cut -d' ' -f2)
        if [ "$CURRENT_MAC" != "$MAC" ]; then
            echo "Applying MAC address $MAC to $IFACE"
            ip link set dev "$IFACE" down
            ip link set dev "$IFACE" address "$MAC"
            ip link set dev "$IFACE" up
        else
            echo "MAC address for $IFACE is already set to $MAC"
        fi
    else
        echo "No MAC file found for $IFACE. Using system default MAC address."
    fi
}

# Set MAC for both eth0 and eth1
set_mac eth0
set_mac eth1