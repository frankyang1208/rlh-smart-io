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

// Helper function to check if a channel is connected
// For outputs: channel_id from 0-3, bit position is channel_id (bits 0-3)
// For inputs: channel_id from 0-3, bit position is channel_id (bits 4-7)
function isOutputChannelConnected($bitmask, $channel_id) {
    return ($bitmask >> ($channel_id)) & 1;
}

function isInputChannelConnected($bitmask, $channel_id) {
    return ($bitmask >> ($channel_id + 4)) & 1;
}

// Get all configured outputs (control == 7 means enabled output channel)
// id is from 0 to 11
$outputs_query = "SELECT id, mapping_protocol FROM output WHERE control = 7 AND id BETWEEN 0 AND 3 ORDER BY id";
$outputs_result = mysqli_query($con, $outputs_query);

if (!$outputs_result) {
    echo json_encode(['error' => 'Query failed: ' . mysqli_error($con)]);
    exit();
}

$tcp_outputs = [];
$mqtt_outputs = [];
$dds_outputs = [];
$opcua_outputs = [];

// Process outputs only (inputs don't have protocol mapping)
while ($row = mysqli_fetch_assoc($outputs_result)) {
    $channel_id = $row['id'];  // 0 to 11
    $protocol = $row['mapping_protocol'];
    $channel_number = $channel_id + 1; // Human-readable channel number (1-12)
    
    if ($protocol == 1) {
        $tcp_outputs[] = $channel_number;
    } elseif ($protocol == 2) {
        $mqtt_outputs[] = $channel_number;
    } elseif ($protocol == 3) {
        $dds_outputs[] = $channel_number;
    } elseif ($protocol == 4) {
        $opcua_outputs[] = $channel_number;
    }
}

// Get all enabled inputs (pair = 1 means input channel is enabled to send status)
// id is from 0 to 3
$inputs_query = "SELECT id FROM input WHERE pair = 1 AND id BETWEEN 0 AND 3 ORDER BY id";
$inputs_result = mysqli_query($con, $inputs_query);

if (!$inputs_result) {
    echo json_encode(['error' => 'Query failed: ' . mysqli_error($con)]);
    exit();
}

$enabled_inputs = [];
while ($row = mysqli_fetch_assoc($inputs_result)) {
    $channel_id = $row['id'];
    $channel_number = $channel_id + 1;
    $enabled_inputs[] = $channel_number;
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

// Build response
$response = [
    'last_update' => $last_update,
    'max_channels' => 12,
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
            ],
            'inputs' => [
                'configured_channels' => $enabled_inputs, // Only channels with pair = 1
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
            ],
            'inputs' => [
                'configured_channels' => $enabled_inputs, // Only channels with pair = 1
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
            ],
            'inputs' => [
                'configured_channels' => $enabled_inputs, // Only channels with pair = 1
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
            ],
            'inputs' => [
                'configured_channels' => $enabled_inputs, // Only channels with pair = 1
                'connected_channels' => [],
                'disconnected_channels' => []
            ]
        ]
    ]
];

// Calculate connected/disconnected channels for each protocol (Outputs)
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

// Calculate connected/disconnected channels for inputs (only enabled channels)
// Input bits are in positions 0-11
foreach ($enabled_inputs as $channel_number) {
    $channel_id = $channel_number - 1;
    
    // TCP inputs
    if (isInputChannelConnected($tcp_mask, $channel_id)) {
        $response['protocols']['tcp']['inputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['tcp']['inputs']['disconnected_channels'][] = $channel_number;
    }
    
    // MQTT inputs
    if (isInputChannelConnected($mqtt_mask, $channel_id)) {
        $response['protocols']['mqtt']['inputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['mqtt']['inputs']['disconnected_channels'][] = $channel_number;
    }
    
    // DDS inputs
    if (isInputChannelConnected($dds_mask, $channel_id)) {
        $response['protocols']['dds']['inputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['dds']['inputs']['disconnected_channels'][] = $channel_number;
    }
    
    // OPCUA inputs
    if (isInputChannelConnected($opcua_mask, $channel_id)) {
        $response['protocols']['opcua']['inputs']['connected_channels'][] = $channel_number;
    } else {
        $response['protocols']['opcua']['inputs']['disconnected_channels'][] = $channel_number;
    }
}

mysqli_close($con);
echo json_encode($response);
?>