#!/bin/bash
PREFIX="F0:DA:7C"  # Fixed prefix (first byte is locally administered)
MAC_DIR="/etc/machine-mac"

# Ensure storage directory exists
mkdir -p "$MAC_DIR"

# Function to set persistent MAC for an interface
set_mac() {
    local IFACE="$1"
    local MAC_FILE="${MAC_DIR}/${IFACE}"

    if [ -f "$MAC_FILE" ]; then
        MAC=$(cat "$MAC_FILE")
    else
        # Generate last 3 bytes randomly
        RAND=$(hexdump -n3 -e '/1 ":%02X"' /dev/urandom)
        MAC="${PREFIX}${RAND}"
        echo "$MAC" > "$MAC_FILE"
    fi

    # Apply MAC
    ip link set dev "$IFACE" down
    ip link set dev "$IFACE" address "$MAC"
    ip link set dev "$IFACE" up
}

# Set MAC for both eth0 and eth1
set_mac eth0
set_mac eth1
