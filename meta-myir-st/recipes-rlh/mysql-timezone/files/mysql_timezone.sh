#!/bin/bash

# ============================================================
# MYSQL TIMEZONE MANAGEMENT SCRIPT
# ============================================================

# Hardcoded database credentials
DB_HOST="localhost"
DB_USER="root"
DB_PASS="rlh@admin"
DB_NAME="smart_db"

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Logging functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# ============================================================
# STEP 1: Map numeric zone to IANA timezone
# ============================================================
get_timezone_name() {
    local zone=$1
    case $zone in
        -12) echo "Etc/GMT+12" ;;
        -11) echo "Pacific/Midway" ;;
        -10) echo "Pacific/Honolulu" ;;
        -9)  echo "America/Anchorage" ;;
        -8)  echo "America/Los_Angeles" ;;
        -7)  echo "America/Denver" ;;
        -6)  echo "America/Chicago" ;;
        -5)  echo "America/New_York" ;;
        -4)  echo "America/Halifax" ;;
        -3)  echo "America/Montevideo" ;;
        0)   echo "UTC" ;;
        1)   echo "Europe/Berlin" ;;
        2)   echo "Africa/Cairo" ;;
        3)   echo "Europe/Moscow" ;;
        4)   echo "Asia/Baku" ;;
        5)   echo "Asia/Tashkent" ;;
        6)   echo "Asia/Dhaka" ;;
        7)   echo "Asia/Bangkok" ;;
        8)   echo "Asia/Shanghai" ;;
        9)   echo "Asia/Tokyo" ;;
        10)  echo "Australia/Sydney" ;;
        11)  echo "Pacific/Noumea" ;;
        12)  echo "Pacific/Auckland" ;;
        *)   echo "UTC" ;;
    esac
}

# ============================================================
# STEP 2: Load MySQL timezone tables
# ============================================================
load_mysql_timezone_tables() {
    log_info "Checking MySQL timezone tables..."
    
    # Check if timezone tables are loaded
    local tz_count=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -sN -e \
        "SELECT COUNT(*) FROM mysql.time_zone_name;" 2>/dev/null)
    
    if [ -z "$tz_count" ] || [ "$tz_count" -eq 0 ]; then
        log_warning "MySQL timezone tables not loaded. Loading now..."
        
        # Load timezone tables
        mysql_tzinfo_to_sql /usr/share/zoneinfo | mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} mysql 2>/dev/null
        
        if [ $? -eq 0 ]; then
            log_success "MySQL timezone tables loaded successfully"
        else
            log_error "Failed to load MySQL timezone tables"
            return 1
        fi
    else
        log_success "MySQL timezone tables already loaded (${tz_count} entries)"
    fi
    
    return 0
}

# ============================================================
# STEP 3: Apply MySQL timezone
# ============================================================
apply_mysql_timezone() {
    local timezone=$1
    log_info "Applying MySQL timezone: ${timezone}"
    
    # Check MySQL connection
    if ! mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e "SELECT 1" &>/dev/null; then
        log_error "Cannot connect to MySQL"
        return 1
    fi
    
    # Step 3.1: Set GLOBAL timezone
    log_info "Setting GLOBAL time_zone..."
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "SET GLOBAL time_zone = '${timezone}';" 2>/dev/null
    
    if [ $? -eq 0 ]; then
        log_success "GLOBAL time_zone set to: ${timezone}"
    else
        log_error "Failed to set GLOBAL time_zone"
    fi
    
    # Step 3.2: Set SESSION timezone
    log_info "Setting SESSION time_zone..."
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "SET SESSION time_zone = '${timezone}';" 2>/dev/null
    
    if [ $? -eq 0 ]; then
        log_success "SESSION time_zone set to: ${timezone}"
    else
        log_error "Failed to set SESSION time_zone"
    fi
    
    # Step 3.3: Set PERSIST for MySQL 8.0+
    log_info "Setting PERSIST time_zone (for MySQL 8.0+)..."
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "SET PERSIST time_zone = '${timezone}';" 2>/dev/null || true
    
    # Step 3.4: Flush timezone tables to force reload
    log_info "Flushing timezone tables..."
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "FLUSH TABLES mysql.time_zone_name;" 2>/dev/null || true
    
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "FLUSH TABLES mysql.time_zone_transition;" 2>/dev/null || true
    
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "FLUSH TABLES mysql.time_zone_transition_type;" 2>/dev/null || true
    
    log_success "MySQL timezone configuration complete"
    return 0
}

# ============================================================
# STEP 4: Verify MySQL timezone
# ============================================================
verify_mysql_timezone() {
    echo ""
    echo "========================================="
    echo "MYSQL TIMEZONE VERIFICATION"
    echo "========================================="
    
    # Get current settings
    local result=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "SELECT @@global.time_zone AS GLOBAL, @@session.time_zone AS SESSION;" 2>/dev/null)
    
    if [ $? -eq 0 ]; then
        echo "$result"
    else
        echo "Failed to query MySQL timezone"
        return 1
    fi
    
    # Check if timezone tables are loaded
    local tz_count=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -sN -e \
        "SELECT COUNT(*) FROM mysql.time_zone_name;" 2>/dev/null)
    
    echo ""
    echo "Timezone tables entries: ${tz_count:-0}"
    
    # Show available timezones (just a sample)
    echo ""
    echo "Sample available timezones:"
    mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -e \
        "SELECT name FROM mysql.time_zone_name LIMIT 5;" 2>/dev/null || echo "No timezone tables"
    
    echo "========================================="
    return 0
}

# ============================================================
# STEP 5: Health check
# ============================================================
check_timezone_ready() {
    local timezone=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -sN -e \
        "SELECT @@global.time_zone;" 2>/dev/null)
    
    if [ -z "$timezone" ]; then
        log_error "Cannot query MySQL timezone"
        return 1
    fi
    
    if [ "$timezone" != "SYSTEM" ]; then
        log_success "Timezone is configured: $timezone"
        return 0
    else
        log_warning "Timezone is still set to 'SYSTEM' (not configured)"
        return 1
    fi
}

# ============================================================
# STEP 6: Read zone from database
# ============================================================
read_zone_from_db() {
    log_info "Reading timezone from database..."
    
    # Check if table exists
    local table_exists=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -sN -e \
        "SELECT COUNT(*) FROM information_schema.tables WHERE table_schema='${DB_NAME}' AND table_name='ntp';" 2>/dev/null)
    
    if [ "$table_exists" -eq 0 ]; then
        log_error "Table 'ntp' does not exist in database"
        return 1
    fi
    
    # Read zone from ntp table
    local zone=$(mysql -h${DB_HOST} -u${DB_USER} -p${DB_PASS} -sN -e \
        "SELECT zone FROM ntp LIMIT 1;" 2>/dev/null)
    
    if [ -z "$zone" ]; then
        log_error "No zone found in ntp table"
        return 1
    fi
    
    echo "$zone"
    return 0
}

# ============================================================
# STEP 7: Main function
# ============================================================
main() {
    echo ""
    echo "========================================="
    echo "MYSQL TIMEZONE CONFIGURATION"
    echo "========================================="
    echo "Started at: $(date)"
    echo ""
    
    # Step 7.1: Read zone from database
    log_info "Step 7.1: Reading zone from database..."
    local zone=$(read_zone_from_db)
    
    if [ $? -ne 0 ] || [ -z "$zone" ]; then
        log_error "Failed to read zone from database"
        return 1
    fi
    
    log_info "Zone from database: ${zone}"
    
    # Step 7.2: Map to IANA timezone
    log_info "Step 7.2: Mapping zone to IANA timezone..."
    local iana_tz=$(get_timezone_name "$zone")
    log_info "Zone ${zone} -> ${iana_tz}"
    
    # Step 7.3: Load MySQL timezone tables if needed
    log_info "Step 7.3: Ensuring MySQL timezone tables are loaded..."
    if ! load_mysql_timezone_tables; then
        log_error "Failed to load MySQL timezone tables"
        return 1
    fi
    
    # Step 7.4: Apply MySQL timezone
    log_info "Step 7.4: Applying MySQL timezone..."
    if ! apply_mysql_timezone "$iana_tz"; then
        log_error "Failed to apply MySQL timezone"
        return 1
    fi
    
    # Step 7.5: Verify
    log_info "Step 7.5: Verifying configuration..."
    verify_mysql_timezone
    
    # Step 7.6: Final check
    log_info "Step 7.6: Final health check..."
    if check_timezone_ready; then
        log_success "MySQL timezone configuration completed successfully!"
        return 0
    else
        log_error "MySQL timezone configuration may have issues!"
        return 1
    fi
}

# ============================================================
# STEP 8: Command line interface
# ============================================================
show_usage() {
    cat << EOF
Usage: $0 [OPTION]

MySQL Timezone Management Script

Options:
    --init          Full initialization (default)
    --verify        Verify current MySQL timezone configuration
    --check         Check if MySQL timezone is ready
    --zone ZONE     Set specific zone (e.g., -8)
    --help          Show this help message

Examples:
    $0              # Read zone from database and configure
    $0 --zone -8    # Configure America/Los_Angeles
    $0 --verify     # Verify current settings
    $0 --check      # Check if ready
EOF
}

# ============================================================
# MAIN
# ============================================================

case "$1" in
    --verify)
        verify_mysql_timezone
        exit $?
        ;;
    --check)
        if check_timezone_ready; then
            exit 0
        else
            exit 1
        fi
        ;;
    --zone)
        if [ -z "$2" ]; then
            log_error "Zone value required"
            exit 1
        fi
        local iana_tz=$(get_timezone_name "$2")
        log_info "Setting zone $2 -> $iana_tz"
        load_mysql_timezone_tables
        apply_mysql_timezone "$iana_tz"
        verify_mysql_timezone
        exit $?
        ;;
    --help|-h)
        show_usage
        exit 0
        ;;
    --init|"")
        main
        exit $?
        ;;
    *)
        echo "Unknown option: $1"
        show_usage
        exit 1
        ;;
esac