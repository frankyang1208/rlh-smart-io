<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

require '../includes/db-connection-include.php';

session_start();

if (!isset($_SESSION['loggedin'])) {
    header('Location: ../../login.php');
    exit();
}

if ($_SESSION['id'] == 2) {
    header('Location: ../../overview.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Process form submission
if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_POST['submit'])) {
    
    // Get form values
    $enable_alarm = isset($_POST['enable_alarm']) ? 1 : 0;
    $monitor_tcp = isset($_POST['monitor_tcp']) ? 1 : 0;
    $monitor_mqtt = isset($_POST['monitor_mqtt']) ? 1 : 0;
    $monitor_dds = isset($_POST['monitor_dds']) ? 1 : 0;
    $monitor_opcua = isset($_POST['monitor_opcua']) ? 1 : 0;
    $email_notifications = isset($_POST['email_notifications']) ? 1 : 0;
    $snmp_notifications = isset($_POST['snmp_notifications']) ? 1 : 0;
    $alarm_cooldown = isset($_POST['alarm_cooldown']) ? (int)$_POST['alarm_cooldown'] : 5;
    
    // Validate
    if ($alarm_cooldown < 1) $alarm_cooldown = 1;
    if ($alarm_cooldown > 60) $alarm_cooldown = 60;
    
    // Check if table exists
    $table_check = "SHOW TABLES LIKE 'system_alarm_config'";
    $table_result = mysqli_query($con, $table_check);
    
    if (mysqli_num_rows($table_result) == 0) {
        // Create table
        $create_table = "CREATE TABLE system_alarm_config (
            id INT PRIMARY KEY DEFAULT 1,
            enable_alarm TINYINT(1) DEFAULT 0,
            monitor_tcp TINYINT(1) DEFAULT 1,
            monitor_mqtt TINYINT(1) DEFAULT 1,
            monitor_dds TINYINT(1) DEFAULT 1,
            monitor_opcua TINYINT(1) DEFAULT 1,
            notification_email VARCHAR(255),
            email_notifications TINYINT(1) DEFAULT 0,
            snmp_trap_notifications TINYINT(1) DEFAULT 0,
            alarm_cooldown_minutes INT DEFAULT 5,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        )";
        mysqli_query($con, $create_table);
    }
    
    // Check if row exists
    $check_row = "SELECT id FROM system_alarm_config WHERE id = 1";
    $row_result = mysqli_query($con, $check_row);
    
    if (mysqli_num_rows($row_result) == 0) {
        // Insert
        $sql = "INSERT INTO system_alarm_config 
                (id, enable_alarm, monitor_tcp, monitor_mqtt, monitor_dds, monitor_opcua, email_notifications, snmp_trap_notifications, alarm_cooldown_minutes) 
                VALUES 
                (1, $enable_alarm, $monitor_tcp, $monitor_mqtt, $monitor_dds, $monitor_opcua, $email_notifications, $snmp_notifications, $alarm_cooldown)";
    } else {
        // Update
        $sql = "UPDATE system_alarm_config SET 
                enable_alarm = $enable_alarm,
                monitor_tcp = $monitor_tcp,
                monitor_mqtt = $monitor_mqtt,
                monitor_dds = $monitor_dds,
                monitor_opcua = $monitor_opcua,
                email_notifications = $email_notifications,
                snmp_trap_notifications = $snmp_notifications,
                alarm_cooldown_minutes = $alarm_cooldown
                WHERE id = 1";
    }
    
    if (mysqli_query($con, $sql)) {
        $_SESSION['success_message'] = 'Connection Alarm configuration saved successfully.';
        $_SESSION['error_message'] = '';
    } else {
        $_SESSION['error_message'] = 'Database error: ' . mysqli_error($con);
        $_SESSION['success_message'] = '';
    }
    
    // Log the change
    $log_sql = "INSERT INTO event_log (log_text) VALUES ('System: Connection Alarm configuration updated')";
    mysqli_query($con, $log_sql);
}

mysqli_close($con);
header('Location: ../../connection-alarm-config.php');
exit();
?>