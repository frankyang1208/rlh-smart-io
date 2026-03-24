#!/bin/sh

# Define paths
UPGRADE_SCRIPT="/usr/local/smart_upgrade.sql"  # From system upgrade
UPGRADE_FLAG="/usr/local/.system_upgraded"

# Check if smart_db exists

# echo "Creating smart_db database..."

# Create database
# mysql -e "CREATE DATABASE IF NOT EXISTS smart_db;"

# Create user with password
# mysql -e "CREATE USER IF NOT EXISTS 'root'@'localhost' IDENTIFIED WITH mysql_native_password BY 'rlh@admin';"
# mysql -e "GRANT ALL PRIVILEGES ON smart_db.* TO 'root'@'localhost';"
# mysql -e "GRANT ALL PRIVILEGES ON *.* TO 'root'@'localhost' WITH GRANT OPTION;"
# mysql -e "FLUSH PRIVILEGES;"

# Determine which SQL script to use
if [ -f "$UPGRADE_FLAG" ] && [ -f "$UPGRADE_SCRIPT" ]; then
    echo "System upgrade detected. Using upgrade script from /usr/local/smart_upgrade.sql..."
    SQL_SCRIPT_TO_USE="$UPGRADE_SCRIPT"
else
    echo "Normal installation. Using standard initialization script..."
    SQL_SCRIPT_TO_USE="$NORMAL_SCRIPT"
fi

# Import the appropriate SQL script
if [ -f "$SQL_SCRIPT_TO_USE" ]; then
    echo "Initializing database from $SQL_SCRIPT_TO_USE..."
    mysql -uroot -prlh@admin smart_db < "$SQL_SCRIPT_TO_USE"
    
    if [ $? -eq 0 ]; then
        echo "Database initialization successful!"
        # Optional: Remove the upgrade flag after use
        rm -f "$UPGRADE_FLAG"
        # Optional: Remove upgrade script after use
        rm -f "$UPGRADE_SCRIPT"
    else
        echo "Warning: Database initialization may have encountered errors"
    fi
else
    echo "Error: SQL script $SQL_SCRIPT_TO_USE not found!"
fi
