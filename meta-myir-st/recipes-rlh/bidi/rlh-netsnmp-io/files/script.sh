#!/bin/bash

# This script gets triggered by snmptrapd

LOG_FILE="/var/log/snmptrapd/snmptrapd.log"
PYTHON_SCRIPT="/usr/bin/trapfilter.py"

# Log the incoming trap message

trap_message ="Received:  "

while read line; do
    trap_message+=" $line"
done

echo "$trap_message" > "$LOG_FILE"
# Call the Python script to process the log file
python3 "$PYTHON_SCRIPT"

