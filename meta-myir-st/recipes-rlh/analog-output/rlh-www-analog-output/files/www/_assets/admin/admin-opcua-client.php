<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

require '../includes/db-connection-include.php';
session_start();

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ---- Ensure opcua_config has the 'client_url' column ----
$result = mysqli_query($con, "SHOW COLUMNS FROM opcua_config LIKE 'client_url'");
if (mysqli_num_rows($result) == 0) {
    // Add the column if missing
    $alter = "ALTER TABLE opcua_config ADD client_url VARCHAR(255) DEFAULT 'urn:opcua:client'";
    if (!mysqli_query($con, $alter)) {
        die('Failed to add client_url column: ' . mysqli_error($con));
    }
}

// ---- Ensure table has row id=1 ----
$check = mysqli_query($con, "SELECT id FROM opcua_config WHERE id = 1");
if (!$check || mysqli_num_rows($check) == 0) {
    // Insert with all columns including client_url
    $insert = "INSERT INTO opcua_config (id, enabled, client_endpoint, client_appname, client_url, 
                client_security, client_security_mode, client_auth_type, client_username, client_password, client_timeout) 
                VALUES (1, 0, 'opc.tcp://192.168.1.100:4840', 'GatewayClient', 'urn:opcua:client', 
                'None', 'None', 'Anonymous', '', '', 10000)";
    mysqli_query($con, $insert);
}

if (isset($_POST['submit'])) {
    
    $enabled = isset($_POST['enable_opcua_client']) ? 1 : 0;
     // If disabled, only update the enabled flag and skip everything else
    if ($enabled == 0) {
        // Update only the enabled flag
        $sql = "UPDATE opcua_config SET enabled = 0 WHERE id = 1";
        
        if (mysqli_query($con, $sql)) {
            $_SESSION['success_message_opcua'] = 'OPC UA Client has been disabled.';
            $_SESSION['error_message_opcua'] = '';
            
            // Log the change
            mysqli_query($con, "UPDATE updated SET opcua = 1");
            mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('System: OPC UA Client disabled')");
        } else {
            $_SESSION['error_message_opcua'] = 'Database error: ' . mysqli_error($con);
        }
        
        header('Location: ../../opcua-configuration.php');
        mysqli_close($con);
        exit();
    }
    
    $client_endpoint = isset($_POST['client_endpoint']) ? mysqli_real_escape_string($con, $_POST['client_endpoint']) : '';
    $client_appname = isset($_POST['client_appname']) ? mysqli_real_escape_string($con, $_POST['client_appname']) : '';
    $client_url = isset($_POST['client_url']) ? mysqli_real_escape_string($con, $_POST['client_url']) : 'urn:opcua:client';
    $client_security = isset($_POST['client_security']) ? mysqli_real_escape_string($con, $_POST['client_security']) : '';
    $client_security_mode = isset($_POST['client_security_mode']) ? mysqli_real_escape_string($con, $_POST['client_security_mode']) : '';
    $client_auth_type = isset($_POST['client_auth_type']) ? mysqli_real_escape_string($con, $_POST['client_auth_type']) : '';
    $client_username = isset($_POST['client_username']) ? mysqli_real_escape_string($con, $_POST['client_username']) : '';
    $client_password = isset($_POST['client_password']) ? mysqli_real_escape_string($con, $_POST['client_password']) : '';
    $client_timeout = isset($_POST['client_timeout']) ? intval($_POST['client_timeout']) : 10000;
    
    // Check config change
    $current_query = "SELECT enabled, client_endpoint, client_appname, client_url,
                      client_security, client_security_mode, client_auth_type, client_username, 
                      client_password, client_timeout FROM opcua_config WHERE id = 1";
    $current_result = mysqli_query($con, $current_query);
    $current_config = mysqli_fetch_assoc($current_result);
    $config_changed = false;
    if ($current_config) {
        if ($current_config['enabled'] != $enabled) $config_changed = true;
        if ($current_config['client_endpoint'] != $client_endpoint) $config_changed = true;
        if ($current_config['client_appname'] != $client_appname) $config_changed = true;
        if ($current_config['client_url'] != $client_url) $config_changed = true;
        if ($current_config['client_security'] != $client_security) $config_changed = true;
        if ($current_config['client_security_mode'] != $client_security_mode) $config_changed = true;
        if ($current_config['client_auth_type'] != $client_auth_type) $config_changed = true;
        if ($current_config['client_username'] != $client_username) $config_changed = true;
        if ($current_config['client_password'] != $client_password) $config_changed = true;
        if ($current_config['client_timeout'] != $client_timeout) $config_changed = true;
    } else {
        $config_changed = true;
    }
    
    // Update config
    $sql = "UPDATE opcua_config SET 
            enabled = $enabled,
            client_endpoint = '$client_endpoint',
            client_appname = '$client_appname',
            client_url = '$client_url',
            client_security = '$client_security',
            client_security_mode = '$client_security_mode',
            client_auth_type = '$client_auth_type',
            client_username = '$client_username',
            client_password = '$client_password',
            client_timeout = $client_timeout
            WHERE id = 1";
    
    if (mysqli_query($con, $sql)) {
        $_SESSION['success_message_opcua'] = 'You successfully updated the OPC UA Client configuration.';
        $_SESSION['error_message_opcua'] = '';
    } else {
        $_SESSION['error_message_opcua'] = 'Database error: ' . mysqli_error($con);
    }
    
    // --- Update 4 analog output channels (relay_number 1-4) ---
    if (isset($_POST['node_id']) && is_array($_POST['node_id'])) {
        for ($i = 1; $i <= 4; $i++) {
            if (isset($_POST['node_id'][$i])) {
                $node_id = isset($_POST['node_id'][$i]) ? mysqli_real_escape_string($con, $_POST['node_id'][$i]) : '';
                $data_type = isset($_POST['data_type'][$i]) ? mysqli_real_escape_string($con, $_POST['data_type'][$i]) : 'Double';
                $description = isset($_POST['description'][$i]) ? mysqli_real_escape_string($con, $_POST['description'][$i]) : '';
                
                // Get current channel data
                $current_channel_query = "SELECT node_id, data_type, description FROM opcua_variables WHERE relay_number = $i";
                $current_channel_result = mysqli_query($con, $current_channel_query);
                $current_channel = mysqli_fetch_assoc($current_channel_result);
                $channel_changed = false;
                if ($current_channel) {
                    if ($current_channel['node_id'] != $node_id) $channel_changed = true;
                    if ($current_channel['data_type'] != $data_type) $channel_changed = true;
                    if ($current_channel['description'] != $description) $channel_changed = true;
                } else {
                    $channel_changed = true;
                }
                
                // Update – set on_value and off_value to empty strings
                $sql_vars = "UPDATE opcua_variables SET 
                            node_id = '$node_id',
                            data_type = '$data_type',
                            description = '$description',
                            on_value = '',
                            off_value = ''
                            WHERE relay_number = $i";
                
                if (mysqli_query($con, $sql_vars) && $channel_changed) {
                    if (!$config_changed) $config_changed = true;
                }
            }
        }
    }
    
    // Delete any extra channels > 4 (to be safe)
    mysqli_query($con, "DELETE FROM opcua_variables WHERE relay_number > 4");
    
    // Log and update flag
    if ($config_changed) {
        mysqli_query($con, "UPDATE updated SET opcua = 1");
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('System: OPC UA Client (Analog Output) configuration changed')");
    } else {
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('System: OPC UA Client configuration submitted with no changes')");
    }
}

header('Location: ../../opcua-configuration.php');
mysqli_close($con);
exit();
?>