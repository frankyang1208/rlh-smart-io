#!/bin/sh
set -e

BOOT=/boot

[ -f "$BOOT/.ota_pending" ] || exit 0

echo "[OTA] Marking upgrade successful"

rm -f "$BOOT/.ota_pending" \
      "$BOOT/.ota_attempts" \
      "$BOOT/.ota_prev_partuuid" \
      "$BOOT/.ota_target_partuuid"

sync
