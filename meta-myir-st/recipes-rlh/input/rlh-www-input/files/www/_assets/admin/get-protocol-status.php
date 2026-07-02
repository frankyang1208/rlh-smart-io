<?php
// File: _assets/admin/get-protocol-status.php
require_once '../includes/db-connection-include.php';

header('Content-Type: application/json');
header('Cache-Control: no-cache, must-revalidate');

// Check if database connection variables are defined
global $DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME;

// If the variables are not set, try to find them
if (!isset($DATABASE_HOST) || !isset($DATABASE_USER) || !isset($DATABASE_PASS) || !isset($DATABASE_NAME)) {
    // Try to include the file again or define defaults
    echo json_encode(['error' => 'Database configuration not found', 'debug' => 'Variables not set']);
    exit();
}

// Create connection
$conn = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);

if (!$conn) {
    echo json_encode(['error' => 'Database connection failed: ' . mysqli_connect_error()]);
    exit();
}

$response = [];

// Get overall_bitmask for alarm status
$query = "SELECT overall_bitmask FROM connection_status WHERE id = 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['overall_bitmask'] = isset($row['overall_bitmask']) ? (int)$row['overall_bitmask'] : 0;
} else {
    $response['overall_bitmask'] = 0;
}

// Get TCP/TLS status: link from pair_i, tcp_bitmask from connection_status
$query = "SELECT link FROM pair_i LIMIT 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['tcp_link'] = isset($row['link']) ? (int)$row['link'] : 0;
} else {
    $response['tcp_link'] = 0;
}

$query = "SELECT tcp_bitmask FROM connection_status WHERE id = 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['tcp_bitmask'] = isset($row['tcp_bitmask']) ? (int)$row['tcp_bitmask'] : 0;
} else {
    $response['tcp_bitmask'] = 0;
}

// Get MQTT status: enable from mqtt_pub_conf, mqtt_bitmask from connection_status
$query = "SELECT enable FROM mqtt_pub_conf LIMIT 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['mqtt_enable'] = isset($row['enable']) ? (int)$row['enable'] : 0;
} else {
    $response['mqtt_enable'] = 0;
}

$query = "SELECT mqtt_bitmask FROM connection_status WHERE id = 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['mqtt_bitmask'] = isset($row['mqtt_bitmask']) ? (int)$row['mqtt_bitmask'] : 0;
} else {
    $response['mqtt_bitmask'] = 0;
}

// Get DDS status: enable from dds_config, dds_bitmask from connection_status
$query = "SELECT enable FROM dds_config LIMIT 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['dds_enable'] = isset($row['enable']) ? (int)$row['enable'] : 0;
} else {
    $response['dds_enable'] = 0;
}

$query = "SELECT dds_bitmask FROM connection_status WHERE id = 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['dds_bitmask'] = isset($row['dds_bitmask']) ? (int)$row['dds_bitmask'] : 0;
} else {
    $response['dds_bitmask'] = 0;
}

// Get OPCUA status: enable from opcua_config, status from opcua_client_connections
$query = "SELECT enabled FROM opcua_server_config LIMIT 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['opcua_enable'] = isset($row['enabled']) ? (int)$row['enabled'] : 0;
} else {
    $response['opcua_enable'] = 0;
}

$query = "SELECT opcua_bitmask FROM connection_status WHERE id = 1";
$result = mysqli_query($conn, $query);
if ($result && $row = mysqli_fetch_assoc($result)) {
    $response['opcua_bitmask'] = isset($row['opcua_bitmask']) ? (int)$row['opcua_bitmask'] : 0;
} else {
    $response['opcua_bitmask'] = 0;
}


$response['last_update'] = date('Y-m-d H:i:s');

// Close connection
mysqli_close($conn);

// Output JSON response
echo json_encode($response);
?>