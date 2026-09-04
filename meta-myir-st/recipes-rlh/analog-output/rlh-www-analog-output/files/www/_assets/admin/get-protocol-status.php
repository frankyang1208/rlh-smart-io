<?php require '../includes/db-connection-include.php'; ?>

<?php
// _assets/admin/get-protocol-status.php
header('Content-Type: application/json');

error_reporting(E_ALL);
ini_set('display_errors', 0);
ini_set('log_errors', 1);

session_start();

if (!isset($_SESSION['loggedin'])) {
    http_response_code(401);
    echo json_encode(['error' => 'Unauthorized']);
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);

if (mysqli_connect_errno()) {
    http_response_code(500);
    echo json_encode(['error' => 'Database connection failed: ' . mysqli_connect_error()]);
    exit();
}

// Helper function to check if an output channel is connected
function isOutputChannelConnected($bitmask, $channel_id) {
    return ($bitmask >> $channel_id) & 1;
}

// Get all configured outputs (control == 7 means enabled output channel)
// id is from 0 to 7 (8 channels only)
$outputs_query = "SELECT id, mapping_protocol FROM analog_output WHERE source = 1 AND id BETWEEN 1 AND 4 ORDER BY id";
$outputs_result = mysqli_query($con, $outputs_query);

if (!$outputs_result) {
    echo json_encode(['error' => 'Query failed: ' . mysqli_error($con)]);
    exit();
}

$tcp_outputs = [];
$mqtt_outputs = [];
$dds_outputs = [];
$opcua_outputs = [];

// Process outputs only
while ($row = mysqli_fetch_assoc($outputs_result)) {
    $channel_id = $row['id'];  // 1 to 4
    $protocol = $row['mapping_protocol'];
    $channel_number = $channel_id; // Human-readable channel number (1-4)
    
    if ($protocol == 1) {
        $tcp_outputs[] = $channel_number;
    } elseif ($protocol == 2) {
        $mqtt_outputs[] = $channel_number;
    } elseif ($protocol == 3) {
        $dds_outputs[] = $channel_number;
    }  elseif ($protocol == 4) {
        $opcua_outputs[] = $channel_number;
    }
}

// Get current connection status from connection_status table
$status_query = "SELECT tcp_bitmask, mqtt_bitmask, dds_bitmask, opcua_bitmask, last_update FROM connection_status WHERE id = 1";
$status_result = mysqli_query($con, $status_query);

if (!$status_result || mysqli_num_rows($status_result) == 0) {
    // Initialize default
    $insert = "INSERT INTO connection_status (id, tcp_bitmask, mqtt_bitmask, dds_bitmask, opcua_bitmask) VALUES (1, 0, 0, 0, 0)";
    mysqli_query($con, $insert);
    $tcp_mask = 0;
    $mqtt_mask = 0;
    $dds_mask = 0;
    $opcua_mask = 0;
    $last_update = date('Y-m-d H:i:s');
} else {
    $row = mysqli_fetch_assoc($status_result);
    $tcp_mask = (int)$row['tcp_bitmask'];
    $mqtt_mask = (int)$row['mqtt_bitmask'];
    $dds_mask = (int)$row['dds_bitmask'];
    $opcua_mask = (int)$row['opcua_bitmask'];
    $last_update = $row['last_update'];
}

// Get system alarm status
$alarm_query = "SELECT alarm_active, triggered_protocols, last_trigger_time FROM system_alarm_status WHERE id = 1";
$alarm_result = mysqli_query($con, $alarm_query);
$alarm = mysqli_fetch_assoc($alarm_result);

// Build response (only outputs, no inputs)
$response = [
    'last_update' => $last_update,
    'max_channels' => 4,
    'alarm' => [
        'active' => isset($alarm['alarm_active']) ? (bool)$alarm['alarm_active'] : false,
        'triggered_protocols' => isset($alarm['triggered_protocols']) ? $alarm['triggered_protocols'] : '',
        'last_trigger_time' => $alarm['last_trigger_time'] ?? null
    ],
    'protocols' => [
        'tcp' => [
            'name' => 'TCP/TLS',
            'bitmask' => $tcp_mask,
            'connected' => ($tcp_mask > 0),
            'outputs' => [
                'configured_channels' => $tcp_outputs,
                'connected_channels' => [],
                'disconnected_channels' => []
            ]
        ],
        'mqtt' => [
            'name' => 'MQTT',
            'bitmask' => $mqtt_mask,
            'connected' => ($mqtt_mask > 0),
            'outputs' => [
                'configured_channels' => $mqtt_outputs,
                'connected_channels' => [],
                'disconnected_channels' => []
            ]
        ],
        'dds' => [
            'name' => 'DDS',
            'bitmask' => $dds_mask,
            'connected' => ($dds_mask > 0),
            'outputs' => [
                'configured_channels' => $dds_outputs,
                'connected_channels' => [],
                'disconnected_channels' => []
            ]
        ],
        'opcua' => [
            'name' => 'OPCUA',
            'bitmask' => $opcua_mask,
            'connected' => ($opcua_mask > 0),
            'outputs' => [
                'configured_channels' => $opcua_outputs,
                'connected_channels' => [],
                'disconnected_channels' => []
            ]
        ]
    ]
];

// Calculate connected/disconnected channels for each protocol (Outputs only)
foreach ($tcp_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($tcp_mask, $channel_id)) {
        $response['protocols']['tcp']['outputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['tcp']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($mqtt_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($mqtt_mask, $channel_id)) {
        $response['protocols']['mqtt']['outputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['mqtt']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($dds_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($dds_mask, $channel_id)) {
        $response['protocols']['dds']['outputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['dds']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($opcua_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($opcua_mask, $channel_id)) {
        $response['protocols']['opcua']['outputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['opcua']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

mysqli_close($con);
echo json_encode($response);
?>