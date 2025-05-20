#!/bin/bash

# === Configuration ===
MYSQL_USER="root"
MYSQL_PASS="rlh@admin"   # Replace with your actual MySQL root password
MYSQL_HOST="localhost"
DB_NAME="smart_db"
MYSQL_CMD="mysql -u$MYSQL_USER -p$MYSQL_PASS -h$MYSQL_HOST"

# === Get all MyISAM tables in smart_db ===
TABLES=$($MYSQL_CMD -N -B -e "
  SELECT CONCAT('ALTER TABLE \`', table_schema, '\`.\`', table_name, '\` ENGINE=InnoDB;')
  FROM information_schema.tables
  WHERE engine = 'MyISAM'
    AND table_schema = '${DB_NAME}';
")

if [ -z "$TABLES" ]; then
  echo "✅ No MyISAM tables found in database '${DB_NAME}'."
  exit 0
fi

# === Convert MyISAM tables to InnoDB ===
echo "🔄 Converting MyISAM tables in '${DB_NAME}' to InnoDB..."
echo "$TABLES" | $MYSQL_CMD

echo "✅ Conversion complete."
