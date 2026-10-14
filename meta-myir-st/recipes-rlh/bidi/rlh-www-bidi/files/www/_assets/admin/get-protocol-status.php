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

// ---------------------------------------------------------------------------
// Helper functions
//   Output bits live in positions 0..3  (channel_id 0..3 -> bit 0..3)
//   Input  bits live in positions 4..7  (channel_id 0..3 -> bit 4..7)
// ---------------------------------------------------------------------------
function isOutputChannelConnected($bitmask, $channel_id) {
    return ($bitmask >> $channel_id) & 1;
}

function isInputChannelConnected($bitmask, $channel_id) {
    return ($bitmask >> ($channel_id + 4)) & 1;
}

// ---------------------------------------------------------------------------
// Per-protocol INPUT enable flags
//
//   MQTT  : mqtt_pub_conf.enable
//   DDS   : dds_pub_config.enable
//   OPCUA : opcua_server_config.enabled   (note: "enabled", not "enable")
//
// TCP INPUT is gated by the pairing logic in connection-alarm-config.php,
// so it is not gated here.
// ---------------------------------------------------------------------------

// ---- Per-protocol INPUT enable flags ----
$mqtt_input_enabled  = false;
$dds_input_enabled   = false;
$opcua_input_enabled = false;

// ---- TCP / tunnel input link flags ----
$tcp_bidi_link     = false;
$tcp_input_link    = false;
$tunnel_input_link = false;

// Read pairing flags
if ($r = mysqli_query($con, "SELECT link FROM pair_io")) {
    if ($row = mysqli_fetch_assoc($r)) {
        $tcp_bidi_link = ((int)$row['link']) === 1;
    }
}

if ($r = mysqli_query($con, "SELECT link FROM pair_i")) {
    if ($row = mysqli_fetch_assoc($r)) {
        $tcp_input_link = ((int)$row['link']) === 1;
    }
}

// TCP INPUT is enabled if either pairing mode is active
if ($tcp_input_link === true || $tcp_bidi_link === true) {
    $tunnel_input_link = true;
}

// Read per-protocol INPUT enable flags
if ($r = mysqli_query($con, "SELECT enable FROM mqtt_pub_conf")) {
    if ($row = mysqli_fetch_assoc($r)) {
        $mqtt_input_enabled = ((int)$row['enable']) === 1;
    }
}

if ($r = mysqli_query($con, "SELECT enable FROM dds_pub_config WHERE id = 1")) {
    if ($row = mysqli_fetch_assoc($r)) {
        $dds_input_enabled = ((int)$row['enable']) === 1;
    }
}

if ($r = mysqli_query($con, "SELECT enabled FROM opcua_server_config WHERE id = 1")) {
    if ($row = mysqli_fetch_assoc($r)) {
        $opcua_input_enabled = ((int)$row['enabled']) === 1;
    }
}

// ---------------------------------------------------------------------------
// OUTPUT channels (control == 7 means enabled output channel; id 0..3)
// mapped by mapping_protocol:
//   1 = TCP, 2 = MQTT, 3 = DDS, 4 = OPCUA
// ---------------------------------------------------------------------------
$outputs_query = "SELECT id, mapping_protocol
                  FROM output
                  WHERE control = 7 AND id BETWEEN 0 AND 3
                  ORDER BY id";
$outputs_result = mysqli_query($con, $outputs_query);

if (!$outputs_result) {
    echo json_encode(['error' => 'Query failed: ' . mysqli_error($con)]);
    exit();
}

$tcp_outputs   = [];
$mqtt_outputs  = [];
$dds_outputs   = [];
$opcua_outputs = [];

while ($row = mysqli_fetch_assoc($outputs_result)) {
    $channel_number = ((int)$row['id']) + 1;
    switch ((int)$row['mapping_protocol']) {
        case 1: $tcp_outputs[]   = $channel_number; break;
        case 2: $mqtt_outputs[]  = $channel_number; break;
        case 3: $dds_outputs[]   = $channel_number; break;
        case 4: $opcua_outputs[] = $channel_number; break;
    }
}

// ---------------------------------------------------------------------------
// INPUT channels (pair == 1 means enabled input channel; id 0..3)
// All protocols share the same paired channel set; per-protocol gating is
// applied below using the enable flags read earlier.
// ---------------------------------------------------------------------------
$inputs_query = "SELECT id
                 FROM input
                 WHERE pair = 1 AND id BETWEEN 0 AND 3
                 ORDER BY id";
$inputs_result = mysqli_query($con, $inputs_query);

if (!$inputs_result) {
    echo json_encode(['error' => 'Query failed: ' . mysqli_error($con)]);
    exit();
}

$paired_inputs = [];
while ($row = mysqli_fetch_assoc($inputs_result)) {
    $paired_inputs[] = ((int)$row['id']) + 1;
}

// TCP INPUT: unchanged — driven by pairing gate elsewhere.
// $tcp_inputs = $paired_inputs;

// MQTT / DDS / OPCUA INPUT: expose channels only when the protocol is
// enabled. When disabled, an empty array makes the UI render
// "Not configured".
$tunnel_inputs  = $tunnel_input_link  ? $paired_inputs : [];
$mqtt_inputs    = $mqtt_input_enabled  ? $paired_inputs : [];
$dds_inputs     = $dds_input_enabled   ? $paired_inputs : [];
$opcua_inputs   = $opcua_input_enabled ? $paired_inputs : [];

// ---------------------------------------------------------------------------
// Current connection status (bitmasks)
// ---------------------------------------------------------------------------
$status_query = "SELECT tcp_bitmask, mqtt_bitmask, dds_bitmask, opcua_bitmask, last_update
                 FROM connection_status WHERE id = 1";
$status_result = mysqli_query($con, $status_query);

if (!$status_result || mysqli_num_rows($status_result) == 0) {
    // Initialize default
    $insert = "INSERT INTO connection_status
               (id, tcp_bitmask, mqtt_bitmask, dds_bitmask, opcua_bitmask)
               VALUES (1, 0, 0, 0, 0)";
    mysqli_query($con, $insert);
    $tcp_mask   = 0;
    $mqtt_mask  = 0;
    $dds_mask   = 0;
    $opcua_mask = 0;
    $last_update = date('Y-m-d H:i:s');
} else {
    $row = mysqli_fetch_assoc($status_result);
    $tcp_mask    = (int)$row['tcp_bitmask'];
    $mqtt_mask   = (int)$row['mqtt_bitmask'];
    $dds_mask    = (int)$row['dds_bitmask'];
    $opcua_mask  = (int)$row['opcua_bitmask'];
    $last_update = $row['last_update'];
}

// ---------------------------------------------------------------------------
// System alarm status
// ---------------------------------------------------------------------------
$alarm_query  = "SELECT alarm_active, triggered_protocols, last_trigger_time
                 FROM system_alarm_status WHERE id = 1";
$alarm_result = mysqli_query($con, $alarm_query);
$alarm        = mysqli_fetch_assoc($alarm_result);

// ---------------------------------------------------------------------------
// Build response
// ---------------------------------------------------------------------------
$response = [
    'last_update'  => $last_update,
    'max_channels' => 12,
    'alarm' => [
        'active'              => isset($alarm['alarm_active']) ? (bool)$alarm['alarm_active'] : false,
        'triggered_protocols' => isset($alarm['triggered_protocols']) ? $alarm['triggered_protocols'] : '',
        'last_trigger_time'   => $alarm['last_trigger_time'] ?? null
    ],
    'protocols' => [
        'tcp' => [
            'name'      => 'TCP/TLS',
            'bitmask'   => $tcp_mask,
            'connected' => ($tcp_mask > 0),
            'outputs' => [
                'configured_channels'   => $tcp_outputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ],
            'inputs' => [
                'configured_channels'   => $tunnel_inputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ]
        ],
        'mqtt' => [
            'name'      => 'MQTT',
            'bitmask'   => $mqtt_mask,
            'connected' => ($mqtt_mask > 0),
            'outputs' => [
                'configured_channels'   => $mqtt_outputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ],
            'inputs' => [
                'configured_channels'   => $mqtt_inputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ]
        ],
        'dds' => [
            'name'      => 'DDS',
            'bitmask'   => $dds_mask,
            'connected' => ($dds_mask > 0),
            'outputs' => [
                'configured_channels'   => $dds_outputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ],
            'inputs' => [
                'configured_channels'   => $dds_inputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ]
        ],
        'opcua' => [
            'name'      => 'OPCUA',
            'bitmask'   => $opcua_mask,
            'connected' => ($opcua_mask > 0),
            'outputs' => [
                'configured_channels'   => $opcua_outputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ],
            'inputs' => [
                'configured_channels'   => $opcua_inputs,
                'connected_channels'    => [],
                'disconnected_channels' => []
            ]
        ]
    ]
];

// ---------------------------------------------------------------------------
// Populate connected / disconnected channels — OUTPUTS
// ---------------------------------------------------------------------------
foreach ($tcp_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($tcp_mask, $channel_id)) {
        $response['protocols']['tcp']['outputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['tcp']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($mqtt_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($mqtt_mask, $channel_id)) {
        $response['protocols']['mqtt']['outputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['mqtt']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($dds_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($dds_mask, $channel_id)) {
        $response['protocols']['dds']['outputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['dds']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($opcua_outputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isOutputChannelConnected($opcua_mask, $channel_id)) {
        $response['protocols']['opcua']['outputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['opcua']['outputs']['disconnected_channels'][] = $channel_number;
    }
}

// ---------------------------------------------------------------------------
// Populate connected / disconnected channels — INPUTS
// Each protocol iterates only over its OWN configured list. When a protocol
// is disabled, its list is empty, so both connected/disconnected stay empty
// and the UI shows "Not configured".
// ---------------------------------------------------------------------------
foreach ($tunnel_inputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isInputChannelConnected($tcp_mask, $channel_id)) {
        $response['protocols']['tcp']['inputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['tcp']['inputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($mqtt_inputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isInputChannelConnected($mqtt_mask, $channel_id)) {
        $response['protocols']['mqtt']['inputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['mqtt']['inputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($dds_inputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isInputChannelConnected($dds_mask, $channel_id)) {
        $response['protocols']['dds']['inputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['dds']['inputs']['disconnected_channels'][] = $channel_number;
    }
}

foreach ($opcua_inputs as $channel_number) {
    $channel_id = $channel_number - 1;
    if (isInputChannelConnected($opcua_mask, $channel_id)) {
        $response['protocols']['opcua']['inputs']['connected_channels'][]    = $channel_number;
    } else {
        $response['protocols']['opcua']['inputs']['disconnected_channels'][] = $channel_number;
    }
}

mysqli_close($con);
echo json_encode($response);
?>