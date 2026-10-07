<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

require '../includes/db-connection-include.php';
session_start();

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

if (isset($_POST['submit'])) {
    
    // Get values from form
    $enabled = isset($_POST['enable_opcua_client']) ? 1 : 0;
    
    $server_endpoint = isset($_POST['server_endpoint']) ? mysqli_real_escape_string($con, $_POST['server_endpoint']) : '';
    $client_appname = isset($_POST['client_appname']) ? mysqli_real_escape_string($con, $_POST['client_appname']) : '';
    $client_url = isset($_POST['client_url']) ? mysqli_real_escape_string($con, $_POST['client_url']) : 'urn:opcua:client';
    $client_security = isset($_POST['client_security']) ? mysqli_real_escape_string($con, $_POST['client_security']) : '';
    $client_security_mode = isset($_POST['client_security_mode']) ? mysqli_real_escape_string($con, $_POST['client_security_mode']) : '';
    $client_auth_type = isset($_POST['client_auth_type']) ? mysqli_real_escape_string($con, $_POST['client_auth_type']) : '';
    $client_username = isset($_POST['client_username']) ? mysqli_real_escape_string($con, $_POST['client_username']) : '';
    $client_password = isset($_POST['client_password']) ? mysqli_real_escape_string($con, $_POST['client_password']) : '';
    $client_timeout = isset($_POST['client_timeout']) ? intval($_POST['client_timeout']) : 10000;
    
    // First, get current configuration from database to compare
    $current_query = "SELECT enabled, server_endpoint, client_appname, client_security, 
                      client_security_mode, client_auth_type, client_username, 
                      client_password, client_timeout FROM opcua_client_config WHERE id = 1";
    $current_result = mysqli_query($con, $current_query);
    $current_config = mysqli_fetch_assoc($current_result);
    
    // Check if any configuration values have changed
    $config_changed = false;
    
    if ($current_config) {
        if ($current_config['enabled'] != $enabled) $config_changed = true;
        if ($current_config['server_endpoint'] != $server_endpoint) $config_changed = true;
        if ($current_config['client_appname'] != $client_appname) $config_changed = true;
        if ($current_config['client_url'] != $client_url) $config_changed = true;
        if ($current_config['client_security'] != $client_security) $config_changed = true;
        if ($current_config['client_security_mode'] != $client_security_mode) $config_changed = true;
        if ($current_config['client_auth_type'] != $client_auth_type) $config_changed = true;
        if ($current_config['client_username'] != $client_username) $config_changed = true;
        if ($current_config['client_password'] != $client_password) $config_changed = true;
        if ($current_config['client_timeout'] != $client_timeout) $config_changed = true;
    } else {
        $config_changed = true; // If no existing config, treat as changed
    }
    
    // Build SQL
    $sql = "UPDATE opcua_client_config SET 
            enabled = $enabled,
            server_endpoint = '$server_endpoint',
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
        $_SESSION['success_message_opcua'] = 'You successfully updated the OPC UA Client(Output) configuration.';
        $_SESSION['error_message_opcua'] = '';
        
        // Only update the 'updated' table if configuration actually changed
        //if ($config_changed) {
            $update_updated_sql = "UPDATE updated SET opcua_client = 1";
            if (mysqli_query($con, $update_updated_sql)) {
                mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('OPC UA configuration changed')");
            }
        //} 
        
    } else {
        $error = mysqli_error($con);
        $_SESSION['error_message_opcua'] = 'Database error: ' . $error;
    }
    
    // Update relay mappings
    if (isset($_POST['node_id']) && is_array($_POST['node_id'])) {
        for($i = 1; $i <= 4; $i++) {
            if (isset($_POST['node_id'][$i])) {
                // First check if relay mapping changed
                $node_id = mysqli_real_escape_string($con, $_POST['node_id'][$i]);
                $data_type = isset($_POST['data_type'][$i]) ? mysqli_real_escape_string($con, $_POST['data_type'][$i]) : 'Boolean';
                $on_value = isset($_POST['on_value'][$i]) ? mysqli_real_escape_string($con, $_POST['on_value'][$i]) : 'true';
                $off_value = isset($_POST['off_value'][$i]) ? mysqli_real_escape_string($con, $_POST['off_value'][$i]) : 'false';
                $description = isset($_POST['description'][$i]) ? mysqli_real_escape_string($con, $_POST['description'][$i]) : '';
                
                // Get current relay configuration
                $current_relay_query = "SELECT node_id, data_type, on_value, off_value, description 
                                       FROM opcua_output_variables WHERE relay_number = $i";
                $current_relay_result = mysqli_query($con, $current_relay_query);
                $current_relay = mysqli_fetch_assoc($current_relay_result);
                
                // Check if relay config changed
                $relay_changed = false;
                if ($current_relay) {
                    if ($current_relay['node_id'] != $node_id) $relay_changed = true;
                    if ($current_relay['data_type'] != $data_type) $relay_changed = true;
                    if ($current_relay['on_value'] != $on_value) $relay_changed = true;
                    if ($current_relay['off_value'] != $off_value) $relay_changed = true;
                    if ($current_relay['description'] != $description) $relay_changed = true;
                } else {
                    $relay_changed = true;
                }
                
                $sql_vars = "UPDATE opcua_output_variables SET 
                            node_id = '$node_id',
                            data_type = '$data_type',
                            on_value = '$on_value',
                            off_value = '$off_value',
                            description = '$description'
                            WHERE relay_number = $i";
                
                if (mysqli_query($con, $sql_vars) && $relay_changed) {
                    // If any relay changed, also update the opcua flag
                    if (!$config_changed) {
                        // mysqli_query($con, "UPDATE updated SET opcua = 1");
                        // mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('OPC UA relay mapping changed for relay $i - updated table flagged')");
                        $config_changed = true; // Set flag to avoid multiple updates
                    }
                }
            }
        }
    }
    
    // Log overall configuration change
    if ($config_changed) {
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('System: OPC UA Client (output) configuration changed from web interface')");
    } else {
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('System: OPC UA Client (output) configuration submitted with no changes')");
    }
}

// Redirect back
header('Location: ../../opcua-client-config.php');
mysqli_close($con);
exit();
?>