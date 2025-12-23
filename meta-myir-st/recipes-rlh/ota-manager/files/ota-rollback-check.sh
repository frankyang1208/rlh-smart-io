#!/bin/sh
set -e

BOOT=/boot
CONF="$BOOT/mmc1_extlinux/myb-stm32mp135x-512m_extlinux.conf"
MAX_ATTEMPTS=3

[ -f "$BOOT/.ota_pending" ] || exit 0

ATTEMPTS=$(cat "$BOOT/.ota_attempts" 2>/dev/null || echo 0)
ATTEMPTS=$((ATTEMPTS + 1))
echo "$ATTEMPTS" > "$BOOT/.ota_attempts"
sync

echo "[OTA] Attempt $ATTEMPTS/$MAX_ATTEMPTS"

# Success marker present → do nothing
[ -f /usr/local/.system_upgraded ] && exit 0

if [ "$ATTEMPTS" -ge "$MAX_ATTEMPTS" ]; then
    echo "[OTA] Rollback triggered"

    PREV_UUID=$(cat "$BOOT/.ota_prev_partuuid")

    sed -i "s|root=PARTUUID=[a-fA-F0-9-]*|root=PARTUUID=$PREV_UUID|g" "$CONF"

    rm -f "$BOOT/.ota_pending" \
          "$BOOT/.ota_attempts" \
          "$BOOT/.ota_prev_partuuid" \
          "$BOOT/.ota_target_partuuid"

    sync
    reboot -f
fi

exit 0
