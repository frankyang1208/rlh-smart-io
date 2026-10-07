<?php require '../includes/db-connection-include.php'; ?>
<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

session_start();

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ✅ Define allowed security policies (matching open62541 1.4.6)
$ALLOWED_POLICIES = ['None', 'Basic256Sha256', 'Aes128_Sha256_RsaOaep', 'Aes256_Sha256_RsaPss'];

// Handle Server Configuration Update
if (isset($_POST['submit_server'])) {
    $enabled = isset($_POST['enable_opcua_server']) ? 1 : 0;
    $server_endpoint = isset($_POST['server_endpoint']) ? mysqli_real_escape_string($con, $_POST['server_endpoint']) : 'opc.tcp://0.0.0.0:4840';
    $server_name = isset($_POST['server_name']) ? mysqli_real_escape_string($con, $_POST['server_name']) : 'OPC UA Server';
    $server_url = isset($_POST['server_url']) ? mysqli_real_escape_string($con, $_POST['server_url']) : 'urn:opcua:server';
    
    // ✅ Validate security policy against allowed list
    $security_policy = isset($_POST['security_policy']) ? $_POST['security_policy'] : 'None';
    if (!in_array($security_policy, $ALLOWED_POLICIES)) {
        $security_policy = 'None';
        $_SESSION['error_message_opcua_server'] = 'Invalid security policy selected. Using "None" as fallback.';
    }
    $security_policy = mysqli_real_escape_string($con, $security_policy);
    
    // $security_policy = isset($_POST['security_policy']) ? mysqli_real_escape_string($con, $_POST['security_policy']) : 'None';
    $security_mode = isset($_POST['security_mode']) ? mysqli_real_escape_string($con, $_POST['security_mode']) : 'None';
    
    // ✅ VALIDATION: If policy is None, force mode to None
    if ($security_policy == 'None' && $security_mode != 'None') {
        $security_mode = 'None';
        $_SESSION['warning_message_opcua_server'] = 'Security mode forced to "None" because security policy is "None"';
    }
    
    $auth_type = isset($_POST['auth_type']) ? mysqli_real_escape_string($con, $_POST['auth_type']) : 'Anonymous';
    $username = isset($_POST['server_username']) ? mysqli_real_escape_string($con, $_POST['server_username']) : '';
    $password = isset($_POST['server_password']) ? mysqli_real_escape_string($con, $_POST['server_password']) : '';
    $timeout_ms = isset($_POST['timeout_ms']) ? intval($_POST['timeout_ms']) : 10000;
    $scan_interval_ms = isset($_POST['scan_interval_ms']) ? intval($_POST['scan_interval_ms']) : 1000;  // ← ADD THIS
    
    // Get current configuration to check if anything changed
    $current_sql = "SELECT * FROM opcua_server_config WHERE id = 1";
    $current_result = mysqli_query($con, $current_sql);
    $current_config = mysqli_fetch_assoc($current_result);
    
    $config_changed = false;
    if ($current_config) {
        if ($current_config['enabled'] != $enabled) $config_changed = true;
        if ($current_config['server_endpoint'] != $server_endpoint) $config_changed = true;
        if ($current_config['server_name'] != $server_name) $config_changed = true;
        if ($current_config['server_url'] != $server_url) $config_changed = true;
        if ($current_config['security_policy'] != $security_policy) $config_changed = true;
        if ($current_config['security_mode'] != $security_mode) $config_changed = true;
        if ($current_config['auth_type'] != $auth_type) $config_changed = true;
        if ($current_config['username'] != $username) $config_changed = true;
        if ($current_config['password'] != $password) $config_changed = true;
        if ($current_config['timeout_ms'] != $timeout_ms) $config_changed = true;
        if ($current_config['scan_interval_ms'] != $scan_interval_ms) $config_changed = true;  // ← ADD THIS
    } else {
        $config_changed = true;
    }
    
    // Build the UPDATE query with all fields including scan_interval_ms
    $sql = "UPDATE opcua_server_config SET 
            enabled = $enabled,
            server_endpoint = '$server_endpoint',
            server_name = '$server_name',
            server_url = '$server_url',
            security_policy = '$security_policy',
            security_mode = '$security_mode',
            auth_type = '$auth_type',
            username = '$username',
            password = '$password',
            timeout_ms = $timeout_ms,
            scan_interval_ms = $scan_interval_ms  /* ← ADD THIS */
            WHERE id = 1";
    
    if (mysqli_query($con, $sql)) {
        $_SESSION['success_message_opcua_server'] = 'OPC UA Server configuration updated successfully';
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('OPC UA Server configuration updated from web interface')");
        
        // Only update the 'updated' table if configuration actually changed
        //if ($config_changed) {
            mysqli_query($con, "UPDATE updated SET opcua_server = 1");
        //}
    } else {
        $_SESSION['error_message_opcua_server'] = 'Database error: ' . mysqli_error($con);
    }
}

// Handle Channel Configuration Update
if (isset($_POST['update_channels'])) {
    $channels_updated = false;
    
    for($i = 1; $i <= 4; $i++) {
        $channel_name = isset($_POST['channel_name'][$i]) ? mysqli_real_escape_string($con, $_POST['channel_name'][$i]) : "Channel $i";
        $node_id = isset($_POST['node_id'][$i]) ? mysqli_real_escape_string($con, $_POST['node_id'][$i]) : "ns=2;s=Channel$i";
        $data_type = isset($_POST['data_type'][$i]) ? mysqli_real_escape_string($con, $_POST['data_type'][$i]) : 'Boolean';
        $description = isset($_POST['description'][$i]) ? mysqli_real_escape_string($con, $_POST['description'][$i]) : '';
        
        // Get current channel config to check if changed
        $current_channel_sql = "SELECT * FROM opcua_server_channels WHERE channel_number = $i";
        $current_channel_result = mysqli_query($con, $current_channel_sql);
        $current_channel = mysqli_fetch_assoc($current_channel_result);
        
        $channel_changed = false;
        if ($current_channel) {
            if ($current_channel['channel_name'] != $channel_name) $channel_changed = true;
            if ($current_channel['node_id'] != $node_id) $channel_changed = true;
            if ($current_channel['data_type'] != $data_type) $channel_changed = true;
            if ($current_channel['description'] != $description) $channel_changed = true;
        } else {
            $channel_changed = true;
        }
        
        if ($current_channel && !$channel_changed) {
            // No change, skip update
            continue;
        }
        
        $sql = "UPDATE opcua_server_channels SET 
                channel_name = '$channel_name',
                node_id = '$node_id',
                data_type = '$data_type',
                description = '$description'
                WHERE channel_number = $i";
        
        if (mysqli_query($con, $sql)) {
            $channels_updated = true;
        }
    }
    
    if ($channels_updated) {
        $_SESSION['success_message_opcua_server'] = 'Input channel configuration updated successfully';
        mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('OPC UA Server(Input) channel configuration updated from web interface')");
        
        // Update the updated table to trigger service restart
        mysqli_query($con, "UPDATE updated SET opcua = 1");
    } else {
        if (!isset($_SESSION['success_message_opcua_server'])) {
            $_SESSION['success_message_opcua_server'] = 'No changes detected in channel configuration';
        }
    }
}

header('Location: ../../opcua-server-config.php');
mysqli_close($con);
exit();
?>