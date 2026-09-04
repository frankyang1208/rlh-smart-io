<?php 
require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

session_start();

// Refresh the session cookie to extend expiration
setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// If the user is not logged in redirect to the login page...
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

// Get channel number from URL parameter (e.g., ch=1 for analog output 1)
$channel_display = isset($_GET['ch']) ? (int)$_GET['ch'] : 1;
// Allow up to 4 outputs (adjust if you have more)
if ($channel_display < 1 || $channel_display > 4) {
    $channel_display = 1; // Default to channel 1 if invalid
}

// The database ID matches the display number
$analog_id = $channel_display;

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values from analog_output table using the id
$stmt = $con->prepare("SELECT * FROM analog_output WHERE id = ?");
$stmt->bind_param("i", $analog_id);
$stmt->execute();
$result = $stmt->get_result();
$row = $result->fetch_assoc();

// If no row exists, provide defaults to avoid undefined index warnings
if (!$row) {
    $row = [
        'name'            => '',
        'note'            => '',
        'source'          => 0,
        'selected_input'  => 1,
        'constant_output' => 0,
        'offset_check'    => 0,
        'offset_adj'      => 0,
        'gain_check'      => 0,
        'gain_adj'        => 1,
        'email'           => 0,
        'trap'            => 0,
        'retain'          => 0,
        'calibration'     => 0,
        'cali_set'        => 0,
        'threshold_low'   => '',
        'threshold_high'  => '',
        'threshold_start' => '00:00',
        'threshold_end'   => '00:00',
        'cali_min'        => 0,
        'cali_max'        => 0,
        'mapping_protocol'=> 1,
        'mapping_device'  => '0.0.0.0',
        'schedule_values' => null,
        'schedule_fallback'=> 0,
    ];
}

// Put SQL info in variables
$name               = htmlspecialchars($row['name'] ?? '');
$note               = htmlspecialchars($row['note'] ?? '');
$source             = $row['source'] ?? 0;
$selected_input     = $row['selected_input'] ?? 1;
$constant_output    = $row['constant_output'] ?? 0;
$offset_check       = $row['offset_check'] ?? 0;
$offset_adj         = $row['offset_adj'] ?? 0;
$gain_check         = $row['gain_check'] ?? 0;
$gain_adj           = $row['gain_adj'] ?? 1;
$email              = $row['email'] ?? 0;
$trap               = $row['trap'] ?? 0;
$retain             = $row['retain'] ?? 0;
$calibration        = $row['calibration'] ?? 0;
$cali_set           = $row['cali_set'] ?? 0;
$threshold_low      = $row['threshold_low'] ?? '';
$threshold_high     = $row['threshold_high'] ?? '';
$threshold_start    = $row['threshold_start'] ?? '00:00';
$threshold_end      = $row['threshold_end'] ?? '00:00';
$cali_min           = $row['cali_min'] ?? 0;
$cali_max           = $row['cali_max'] ?? 0;
$mapping_protocol   = $row['mapping_protocol'] ?? 1;
$mapping_device     = $row['mapping_device'] ?? '0.0.0.0';
$schedule_fallback  = $row['schedule_fallback'] ?? 0;
$schedule_values    = $row['schedule_values'] ?? null;

// Map mapping_protocol to string for select
$mapping_protocol_str = '';
if ($mapping_protocol == 1) {
    $mapping_protocol_str = 'tcp';
} else if ($mapping_protocol == 2) {
    $mapping_protocol_str = 'mqtt';
} else if ($mapping_protocol == 3) {
    $mapping_protocol_str = 'dds';
} else if ($mapping_protocol == 4) {
    $mapping_protocol_str = 'opcua';
} else {
    $mapping_protocol_str = 'tcp'; // default
}

// Checkbox states
$checked_adjust_offset = ($offset_check == 1) ? 'checked="checked"' : '';
$checked_adjust_gain   = ($gain_check == 1) ? 'checked="checked"' : '';
$checked_email         = ($email == 1) ? 'checked="checked"' : '';
$checked_trap          = ($trap == 1) ? 'checked="checked"' : '';
$checked_retain        = ($retain == 1) ? 'checked="checked"' : '';
$checked_cali          = ($calibration == 1) ? 'checked="checked"' : '';
$checked_cali_set      = ($cali_set == 1) ? 'checked="checked"' : '';

// Source radio checked states – now using new values 0..9
$checked_source = array_fill(0, 10, '');
$checked_source[$source] = 'checked="checked"';
list($checked_src0, $checked_src1, $checked_src2, $checked_src3, 
     $checked_src4, $checked_src5, $checked_src6, $checked_src7, 
     $checked_src8, $checked_src9) = $checked_source;

// Device type (global, used for labels and validation)
$device_sql = "SELECT device_type FROM device;";
$device_result = mysqli_query($con, $device_sql);
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'] ?? 0;

if ($device_type == 0) {
    $alert_message = "when current exceeds warning threshold (e.g., > 20mA or < 4mA)";
    $min_value_text = "Measured hexadecimal value for 4mA output signal";
    $max_value_text = "Measured hexadecimal value for 20mA output signal";
    $button_record_low = "Record 4mA Value";
    $button_record_high = "Record 20mA Value";
    $comment            = "4mA and 20mA";
    $unit = 'mA';
    $min_output = 0;
    $max_output = 20;
} elseif ($device_type == 1) {
    $alert_message = "when voltage exceeds warning threshold (e.g., > 10V or < 5V)";
    $min_value_text = "Measured hexadecimal value for 0VDC output signal";
    $max_value_text = "Measured hexadecimal value for 10VDC output signal";
    $button_record_low = "Record 0VDC Value";
    $button_record_high = "Record 10VDC Value";
    $comment            = "0VDC and 10VDC";
    $unit = 'Voltage';
    $min_output = 0;
    $max_output = 10;
} else {
    $alert_message = "when output exceeds warning threshold";
    $min_value_text = "Min value";
    $max_value_text = "Max value";
    $unit = '';
    $min_output = 0;
    $max_output = 100;
}

// Format hex values for display
$cali_min_hex = '0x' . strtoupper(dechex((int)$cali_min));
$cali_max_hex = '0x' . strtoupper(dechex((int)$cali_max));

// For time inputs, format as H:i
$threshold_start_formatted = date('H:i', strtotime($threshold_start));
$threshold_end_formatted = date('H:i', strtotime($threshold_end));

// ------------------------------------------------------------------
// Trap settings for this analog output (trap_analog_output.id = analog_output.id)
// ------------------------------------------------------------------
$trap_stmt = $con->prepare("SELECT * FROM trap_analog_output WHERE id = ?");
$trap_stmt->bind_param("i", $analog_id);
$trap_stmt->execute();
$trap_result = $trap_stmt->get_result();
$trap_row = $trap_result->fetch_assoc();

if (!$trap_row) {
    $trap_row = [
        'enable'           => 0,
        'version'          => 0,
        'enterprise_oid'   => '',
        'specific_trap_num'=> '',
        'agent_address'    => '',
        'trap_oid'         => '',
        'source_ip'        => '',
        'generic_trap_t'   => 0,
    ];
}
$version        = $trap_row['version'] ?? 0;
$enterprise_oid = $trap_row['enterprise_oid'] ?? '';
$specific       = $trap_row['specific_trap_num'] ?? '';
$agent_address  = $trap_row['agent_address'] ?? '';
$trap_oid       = $trap_row['trap_oid'] ?? '';
$source_ip      = $trap_row['source_ip'] ?? '';
$generic_trap_t = $trap_row['generic_trap_t'] ?? 0;

$trap_stmt->close();
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>Analog Output <?= $channel_display ?> Configuration</title>
    <style>
    .small-font * {
        font-size: 12px !important;
    }
    .control-message {
        font-size: 0.8rem;
        color: #0c5460;
        background-color: #d1ecf1;
        border-left: 4px solid #17a2b8;
        padding: 0.5rem;
        margin-top: 0.25rem;
        margin-bottom: 0.5rem;
        border-radius: 0.25rem;
        display: none;
    }
    .protocol-message {
        font-size: 0.8rem;
        color: #155724;
        background-color: #d4edda;
        border-left: 4px solid #28a745;
        padding: 0.5rem;
        margin-top: 0.5rem;
        margin-bottom: 0.5rem;
        border-radius: 0.25rem;
    }
    .sub-config {
        margin-left: 1.5rem;
        margin-top: 0.5rem;
        margin-bottom: 0.5rem;
    }
    .small-help {
        font-size: 0.75rem;
        color: #6c757d;
        margin-top: 0.25rem;
    }
    .info-message {
        font-size: 0.85rem;
        color: #856404;
        background-color: #fff3cd;
        border-left: 4px solid #ffc107;
        padding: 0.75rem;
        margin-bottom: 1rem;
        border-radius: 0.25rem;
    }
    /* Schedule styles */
    .scheduled-values-container {
        border: 1px solid #e2e8f0;
        border-radius: 6px;
        padding: 10px;
        background: white;
        margin-top: 4px;
        min-height: 60px;
        max-width: 500px;
    }
    .schedule-item {
        display: flex;
        gap: 8px;
        align-items: center;
        margin-bottom: 8px;
        padding: 6px 8px;
        background: #f8fafc;
        border-radius: 4px;
        border: 1px solid #eef2f6;
        flex-wrap: wrap;
    }
    .schedule-item:last-child {
        margin-bottom: 0;
    }
    .schedule-time-container {
        display: flex;
        gap: 8px;
        align-items: center;
    }
    .schedule-item input[type="time"] {
        width: 120px;
        padding: 4px 8px;
        border: 1px solid #dce3ec;
        border-radius: 4px;
    }
    .schedule-item input[type="number"] {
        width: 100px;
        padding: 4px 8px;
        border: 1px solid #dce3ec;
        border-radius: 4px;
    }
    .schedule-item select {
        width: 100px;
        padding: 4px 8px;
        border: 1px solid #dce3ec;
        border-radius: 4px;
    }
    .schedule-minute-select {
        width: 80px !important;
    }
    .schedule-item .btn-xs {
        padding: 2px 8px;
        font-size: 10px;
        border-radius: 3px;
    }
    #scheduleSubConfig .form-group.row {
        margin-bottom: 10px;
    }
    #scheduleSubConfig .form-group.row:last-of-type {
        margin-bottom: 0;
    }
    @media (max-width: 768px) {
        .scheduled-values-container {
            max-width: 100%;
        }
        .schedule-item {
            flex-direction: column;
            align-items: stretch;
        }
        .schedule-item input[type="time"],
        .schedule-item input[type="number"],
        .schedule-item select {
            width: 100%;
        }
        .schedule-time-container {
            flex-direction: column;
            width: 100%;
        }
        .schedule-minute-select {
            width: 100% !important;
        }
    }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            
            <h2 class="mb-4">Analog Output <?= $channel_display ?> Configuration
                <a href="manual.php?page=configuration.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_input" class="error_message">
                <p>
                    <?php 
                        $error_message_input = $_SESSION['error_message'] ?? '';
                        echo $error_message_input;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_input" class="success_message">
                <p>
                    <?php 
                        $success_message_input = $_SESSION['success_message'] ?? '';
                        echo $success_message_input;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            
            <!-- Main Form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-analog-output.php" method="post">
                        
                        <!-- Hidden fields to pass channel info -->
                        <input type="hidden" name="channel_display" value="<?= $channel_display ?>">
                        <input type="hidden" name="analog_id" value="<?= $analog_id ?>">
                        <input type="hidden" id="device_type" value="<?= $device_type ?>">
                        <input type="hidden" id="min_output" value="<?= $min_output ?>">
                        <input type="hidden" id="max_output" value="<?= $max_output ?>">
                        
                        <!-- Name and Description -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="name" name="name" maxlength="78" value="<?= $name ?>">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Description:</label>
                            <div class="col-sm-10">
                                <textarea maxlength="280" class="form-control" id="description" name="description" rows="3"><?= $note ?></textarea>
                            </div>
                        </div>
                        <hr>
                        
                        <!-- Source Selection -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Source:</label>
                            </div>
                            <div class="col-sm-10">
                                <!-- 0: Constant Output -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_0" class="form-check-input source-radio" type="radio" name="source_radio" value="0" <?= $checked_src0 ?>>
                                    <label class="form-check-label">Constant Output:</label>
                                    <div class="input-group input-group-sm" style="display:inline-flex; width:auto; margin-left:10px;">
                                        <input id="constant_output" name="constant_output" type="number" step="0.01" min="<?= $min_output ?>" max="<?= $max_output ?>" class="form-control" style="width:80px;" value="<?= htmlspecialchars($constant_output) ?>">
                                        <span class="input-group-text"><?= $unit ?></span>
                                    </div>
                                    <div id="msg_source_0" class="control-message" style="max-width:600px;">🔢 Output fixed to the entered constant value.</div>
                                </div>
                                
                                <!-- 1: Mapping to the Analog Input -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_1" class="form-check-input source-radio" type="radio" name="source_radio" value="1" <?= $checked_src1 ?>>
                                    <label class="form-check-label">Mapping to the Analog Input</label>
                                    <div id="msg_source_1" class="control-message" style="max-width:600px;">🔗 Output mirrors the value of a selected analog input. Configure mapping protocol below.</div>
                                </div>
                                
                                <!-- Sub‑configuration for Source 1: Mapping to the Analog Input -->
                                <div id="mappingSubConfig" class="sub-config" style="display: <?= ($source == 1) ? 'block' : 'none' ?>;">
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Protocol:</label>
                                        <div class="col-sm-10">
                                            <select id="mapping_protocol_select" name="mapping_protocol" class="form-control default_select">
                                                <option value="tcp" <?= ($mapping_protocol_str == 'tcp') ? 'selected' : '' ?>>TCP/TLS (Secure)</option>
                                                <option value="mqtt" <?= ($mapping_protocol_str == 'mqtt') ? 'selected' : '' ?>>MQTT</option>
                                                <option value="dds" <?= ($mapping_protocol_str == 'dds') ? 'selected' : '' ?>>DDS (Data Distribution Service)</option>
                                                <option value="opcua" <?= ($mapping_protocol_str == 'opcua') ? 'selected' : '' ?>>OPC UA</option>
                                            </select>
                                        </div>
                                    </div>
                                    
                                    <div class="form-group row">
                                        <div class="col-sm-2"></div>
                                        <div class="col-sm-10">
                                            <div id="msg_protocol_tcp" class="protocol-message" style="display: <?= ($mapping_protocol_str == 'tcp') ? 'block' : 'none' ?>; max-width: 400px;">
                                                🔌 TCP/TLS Protocol selected. <a href="tunnel-system-pairing.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_mqtt" class="protocol-message" style="display: <?= ($mapping_protocol_str == 'mqtt') ? 'block' : 'none' ?>; max-width: 400px;">
                                                📡 MQTT Protocol selected. <a href="mqtt-sub.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_dds" class="protocol-message" style="display: <?= ($mapping_protocol_str == 'dds') ? 'block' : 'none' ?>; max-width: 400px;">
                                                🚀 DDS (Data Distribution Service) selected. <a href="dds-config.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_opcua" class="protocol-message" style="display: <?= ($mapping_protocol_str == 'opcua') ? 'block' : 'none' ?>; max-width: 400px;">
                                                🚀 OPC UA selected. <a href="opcua-configuration.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                        </div>
                                    </div>    
                                    
                                    <!-- Mapping extra fields: IP and port -->
                                    <div id="mapping_extra_fields">
                                        <div class="form-group row" id="input_device_field_container">
                                            <label class="col-sm-2 col-form-label" id="input_device_label">Input Device IP Address:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" id="input_device_value" name="input_device_ip" value="<?= htmlspecialchars($mapping_device) ?>">
                                                <div class="small-help" id="input_device_help">Enter the IP address of the target input device. Leave blank or set to 0.0.0.0 to match any device.</div>
                                            </div>
                                        </div>
                                        <div class="form-group row" id="map_input_port_row">
                                            <label class="col-sm-2 col-form-label">Map to Analog Input:</label>
                                            <div class="col-sm-10">
                                                <select name="selected_input_advanced" class="form-control default_select">
                                                    <?php
                                                    for ($i = 1; $i <= 4; $i++) {
                                                        $selected = ($selected_input == $i) ? 'selected' : '';
                                                        echo "<option value=\"$i\" $selected>Analog Input $i</option>";
                                                    }
                                                    ?>
                                                </select>
                                                <div class="small-help">Each analog output maps to exactly one analog input (1:1)</div>
                                            </div>
                                        </div>
                                    </div>
                                    
                                    <div id="retain_container">
                                        <div class="form-group row">
                                            <div class="col-sm-2"></div>
                                            <div class="col-sm-10">
                                                <div class="form-check">
                                                    <input class="form-check-input" type="checkbox" id="retainStateAdvanced" name="retain" <?= $checked_retain ?>>
                                                    <label class="form-check-label">Retain Last Value if Input Lost</label>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                    <hr>
                                </div>
                                
                                <!-- 2: Conditional Logic Control -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_2" class="form-check-input source-radio" type="radio" name="source_radio" value="2" <?= $checked_src2 ?>>
                                    <label class="form-check-label">Conditional Logic Engine</label>
                                    <div id="msg_source_2" class="control-message" style="max-width:600px;">🧠 Output determined by configurable logic rules using received data variables. <a href="conditional-logic-engine-config.php" target="_blank">Click here for Configuration →</a></div>
                                </div>
                                
                                <!-- 3: REST API -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_3" class="form-check-input source-radio" type="radio" name="source_radio" value="3" <?= $checked_src3 ?>>
                                    <label class="form-check-label">REST API</label>
                                    <div id="msg_source_3" class="control-message" style="max-width:600px;">🌐 Output controlled via REST API. <a href="web.php" target="_blank">Click here for Configuration →</a></div>
                                </div>
                                
                                <!-- 4: Modbus TCP -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_4" class="form-check-input source-radio" type="radio" name="source_radio" value="4" <?= $checked_src4 ?>>
                                    <label class="form-check-label">Modbus TCP</label>
                                    <div id="msg_source_4" class="control-message" style="max-width:600px;">📟 Output controlled via Modbus TCP. <a href="modbus-tcp.php" target="_blank">Click here for Configuration →</a></div>
                                </div>
                                
                                <!-- 5: DNP TCP -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_5" class="form-check-input source-radio" type="radio" name="source_radio" value="5" <?= $checked_src5 ?>>
                                    <label class="form-check-label">DNP TCP</label>
                                    <div id="msg_source_5" class="control-message" style="max-width:600px;">⚡ Output controlled via DNPv3 protocol. <a href="dnp.php" target="_blank">Click here for Configuration →</a></div>
                                </div>
                                
                                <!-- 6: SNMP Set -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_6" class="form-check-input source-radio" type="radio" name="source_radio" value="6" <?= $checked_src6 ?>>
                                    <label class="form-check-label">SNMP Set</label>
                                    <div id="msg_source_6" class="control-message" style="max-width:600px;">📡 Output set via SNMP SET commands. <a href="snmp-port.php" target="_blank">Click here for Configuration →</a></div>
                                </div>
                                
                                <!-- 7: SNMP Trap Receiver -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_7" class="form-check-input source-radio" type="radio" name="source_radio" value="7" <?= $checked_src7 ?>>
                                    <label class="form-check-label">SNMP Trap Receiver</label>
                                    <div id="msg_source_7" class="control-message" style="max-width:600px;">
                                        📨 Output value determined by incoming SNMP traps. Configure trap conditions below.
                                        <div class="info-message mt-2">
                                            <strong>📡 SNMP Trap Configuration:</strong> Configure how incoming traps set the analog output value.<br>
                                            <small>• Specify the trap parameters to match.</small><br>
                                            <small>• The output value will be derived from the trap data (if a numeric value is present).</small>
                                        </div>
                                    </div>
                                </div>
                                
                                <!-- Sub‑configuration for Source 7: SNMP Trap Receiver -->
                                <div id="trapReceiverSubConfig" class="sub-config" style="display: <?= ($source == 7) ? 'block' : 'none' ?>;">
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">SNMP Version:</label>
                                        <div class="col-sm-10">
                                            <select class="form-control default_select" id="snmp_version_select" name="snmp_version_select">
                                                <option value="0" <?= $version == 0 ? 'selected' : '' ?>>SNMPv1</option>
                                                <option value="1" <?= $version == 1 ? 'selected' : '' ?>>SNMPv2c/SNMPv3</option>
                                            </select>
                                        </div>
                                    </div>
                                    
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Source IP:</label>
                                        <div class="col-sm-10">
                                            <input type="text" class="form-control" name="source_ip" placeholder="Enter source IP address" value="<?= htmlspecialchars($source_ip) ?>">
                                        </div>
                                    </div>
                                    
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                        <div class="col-sm-10">
                                            <select class="form-control default_select" name="trap_type_select">
                                                <option value="0" <?= $generic_trap_t == 0 ? 'selected' : '' ?>>Cold Start</option>
                                                <option value="1" <?= $generic_trap_t == 1 ? 'selected' : '' ?>>Warm Start</option>
                                                <option value="2" <?= $generic_trap_t == 2 ? 'selected' : '' ?>>Link Down</option>
                                                <option value="3" <?= $generic_trap_t == 3 ? 'selected' : '' ?>>Link Up</option>
                                                <option value="4" <?= $generic_trap_t == 4 ? 'selected' : '' ?>>Authentication Failure</option>
                                                <option value="5" <?= $generic_trap_t == 5 ? 'selected' : '' ?>>EGP Neighbor Loss</option>
                                                <option value="6" <?= $generic_trap_t == 6 ? 'selected' : '' ?>>Enterprise Specific</option>
                                            </select>
                                        </div>
                                    </div>
                                    
                                    <div id= "snmpv1" style="display: <?= ($version == 0) ? 'block' : 'none' ?>;"> 
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Specific:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="specific" placeholder="Enter Specific Value" value="<?= htmlspecialchars($specific) ?>">
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Enterprise OID:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="enterprise_oid_v1" placeholder="Enter Enterprise OID" value="<?= htmlspecialchars($enterprise_oid) ?>">
                                            </div>
                                        </div>
                                    
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Agent Address:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="agent_address" placeholder="Enter Agent Address" value="<?= htmlspecialchars($agent_address) ?>">
                                            </div>
                                        </div>
                                    </div>
                                    
                                    <div id= "snmpv2" style="display: <?= ($version == 1) ? 'block' : 'none' ?>;"> 
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Special OID:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="enterprise_oid_v2" placeholder="Enter Special OID" value="<?= htmlspecialchars($enterprise_oid) ?>">
                                            </div>
                                        </div>
                                    </div>
                                    
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Variable Binding OID:</label>
                                        <div class="col-sm-10">
                                            <input type="text" class="form-control" name="trap_oid" placeholder="Enter Variable Binding OID" value="<?= htmlspecialchars($trap_oid) ?>">
                                        </div>
                                    </div>
                                    <hr>
                                </div>
                                
                                <!-- 8: Calibration(Set) -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_8" class="form-check-input source-radio" type="radio" name="source_radio" value="8" <?= $checked_src8 ?>>
                                    <label class="form-check-label">Calibration(Set)</label>
                                    <div id="msg_source_8" class="control-message" style="max-width:600px;">⚙️ Output value is set via calibration process. (See Calibration section below.)</div>
                                </div>

                                <!-- 9: Schedule Output -->
                                <div class="form-check mb-2">
                                    <input id="source_radio_9" class="form-check-input source-radio" type="radio" name="source_radio" value="9" <?= $checked_src9 ?>>
                                    <label class="form-check-label">Schedule Output</label>
                                    <div id="msg_source_9" class="control-message" style="max-width:600px;">⏰ Output follows a time-based schedule. Configure schedule below.</div>
                                </div>

                                <!-- Sub‑configuration for Source 9: Schedule Output -->
                                <div id="scheduleSubConfig" class="sub-config" style="display: <?= ($source == 9) ? 'block' : 'none' ?>;">
                                    <!-- Fallback Value Row -->
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Fallback Value:</label>
                                        <div class="col-sm-10">
                                            <div class="input-group" style="max-width: 200px;">
                                                <input type="number" step="0.01" min="<?= $min_output ?>" max="<?= $max_output ?>" class="form-control schedule-fallback-input" id="schedule_fallback" name="schedule_fallback" value="<?= htmlspecialchars($schedule_fallback) ?>">
                                                <div class="input-group-append">
                                                    <span class="input-group-text"><?= $unit ?></span>
                                                </div>
                                            </div>
                                            <div class="small-help">Value to use when no schedule matches the current time. Range: <?= $min_output ?> - <?= $max_output ?> <?= $unit ?></div>
                                        </div>
                                    </div>
                                    
                                    <!-- Scheduled Values Row -->
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Scheduled Values:</label>
                                        <div class="col-sm-10">
                                            <div id="scheduleValuesContainer" class="scheduled-values-container">
                                                <?php
                                                // Parse existing schedule values
                                                $schedule_values_array = json_decode($schedule_values ?? '[]', true);
                                                if (empty($schedule_values_array)) {
                                                    echo '<div class="text-muted text-center py-2">No scheduled values defined.</div>';
                                                } else {
                                                    foreach ($schedule_values_array as $item) {
                                                        $time = $item['time'] ?? '08:00';
                                                        $value = $item['value'] ?? 0;
                                                        $days = $item['days'] ?? 'daily';
                                                        ?>
                                                        <div class="schedule-item">
                                                            <div class="schedule-time-container">
                                                                <input type="time" value="<?= htmlspecialchars($time) ?>" class="form-control form-control-sm schedule-time" style="<?= $days == 'hourly' ? 'display:none;' : 'display:inline-block;' ?>">
                                                                <div style="<?= $days == 'hourly' ? 'display:flex;' : 'display:none;' ?> align-items:center; gap:6px;">
                                                                    <span style="font-size:12px; color:#495057;">Minute:</span>
                                                                    <select class="form-control form-control-sm schedule-minute-select" style="width:80px;">
                                                                        <?php 
                                                                        // Extract minute from time (e.g., "00:15" -> 15)
                                                                        $minute = 0;
                                                                        if (strpos($time, ':') !== false) {
                                                                            $parts = explode(':', $time);
                                                                            $minute = (int)$parts[1];
                                                                        }
                                                                        for ($m = 0; $m < 60; $m++): 
                                                                        ?>
                                                                            <option value="<?= $m ?>" <?= $m == $minute ? 'selected' : '' ?>>
                                                                                <?= sprintf('%02d', $m) ?>
                                                                            </option>
                                                                        <?php endfor; ?>
                                                                    </select>
                                                                    <span style="font-size:12px; color:#6c757d;">Value:</span>
                                                                </div>
                                                            </div>
                                                            <input type="number" value="<?= htmlspecialchars($value) ?>" class="form-control form-control-sm schedule-value" placeholder="Value" step="0.01" min="<?= $min_output ?>" max="<?= $max_output ?>">
                                                            <select class="form-control form-control-sm schedule-days">
                                                                <option value="daily" <?= $days == 'daily' ? 'selected' : '' ?>>Daily</option>
                                                                <option value="weekdays" <?= $days == 'weekdays' ? 'selected' : '' ?>>Weekdays</option>
                                                                <option value="weekends" <?= $days == 'weekends' ? 'selected' : '' ?>>Weekends</option>
                                                                <option value="hourly" <?= $days == 'hourly' ? 'selected' : '' ?>>Repeat Hourly</option>
                                                            </select>
                                                            <button type="button" class="btn btn-danger btn-xs remove-schedule-item">
                                                                <i class="fas fa-trash"></i>
                                                            </button>
                                                        </div>
                                                        <?php
                                                    }
                                                }
                                                ?>
                                            </div>
                                            <button type="button" class="btn btn-sm btn-secondary mt-2" id="addScheduleItemBtn">
                                                <i class="fas fa-plus"></i> Add Schedule
                                            </button>
                                            <span id="scheduleCounter" class="ml-2 text-muted small">0 / 30 schedules used. 30 remaining.</span>
                                            <div class="small-help mt-1">
                                                <i class="fas fa-info-circle"></i> 
                                                Define specific times and their corresponding output values. Values must be between <strong><?= $min_output ?> - <?= $max_output ?> <?= $unit ?></strong>.<br>
                                                <strong>Daily/Weekdays/Weekends:</strong> Schedule at specific times (e.g., 08:30).<br>
                                                <strong>Repeat Hourly:</strong> Schedule repeats every hour at the specified minute (e.g., :15 means 8:15, 9:15, 10:15, etc.).<br>
                                                Maximum <strong>30</strong> schedules per output.
                                            </div>
                                        </div>
                                    </div>
                                    <hr>
                                </div>
                                
                                <!-- End of source selection column -->
                            </div>
                        </div>
                        <hr>
                        
                        <!-- Adjustment Settings -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Adjustment:</label>
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check mb-2">
                                    <input id="adjust_offset_checkbox" class="form-check-input" type="checkbox" name="offset_check" <?= $checked_adjust_offset ?>>
                                    <label class="form-check-label" style="display: inline-flex; align-items: center; gap: 8px;">
                                        Offset Adjustment:
                                        <div class="input-group input-group-sm" style="width: auto;">
                                            <input id="adjust_offset_text" name="adjust_offset" type="number" step="0.01" min="<?= -$max_output ?>" max="<?= $max_output ?>" class="form-control" style="width: 80px;" value="<?= htmlspecialchars($offset_adj) ?>">
                                            <span class="input-group-text"><?= $unit ?></span>
                                        </div>
                                    </label>
                                </div>
                                <div class="form-check mb-2">
                                    <input id="adjust_gain_checkbox" class="form-check-input" type="checkbox" name="gain_check" <?= $checked_adjust_gain ?>>
                                    <label class="form-check-label" style="display: inline-flex; align-items: center; gap: 8px;">
                                        Gain Adjustment:
                                        <input id="adjust_gain_text" name="adjust_gain" type="number" step="0.01" min="0" class="form-control form-control-sm" style="width: 80px;" value="<?= htmlspecialchars($gain_adj) ?>">
                                    </label>
                                </div>
                            </div>
                        </div>
                        <hr>
                        
                        <!-- Calibration Section -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Calibration:</label>
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="calibration" name="calibration" <?= $checked_cali ?>>
                                    <label class="form-check-label">Enable Calibration</label>
                                </div>
                            </div>
                        </div> 

                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="cali_set" name="cali_set" <?= $checked_cali_set ?>>
                                    <label class="form-check-label">Set Calibration</label>
                                </div>
                            </div>
                        </div>                          

                        <div id="calibration-section" style="display: <?= $cali_set ? 'block' : 'none' ?>;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 alert alert-warning alert-dismissible" style="max-width: 800px;">
Enter a hexadecimal or decimal value, then click the Refresh Output button. Once the device generates the desired analog output (e.g., <?= $comment ?>), click corresponding record button to record the value as a calibration point.
When you are done setting calibration, uncheck Set Calibration and check Calibration to enable the calibrated output.
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center" style="gap: 8px;">
                                    <label class="mb-0 mr-2 small-font">Enter Calibration Value (e.g., 0x1234 or 4660):</label>
                                    <input type="text" id="inputNumber" class="form-control" style="width: 150px;" placeholder="Enter hex/decimal value">
                                    <button id="outputToChipBtn" type="button" class="btn btn-sm btn-outline-success">Refresh Output</button>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center" style="gap: 8px;">
                                    <button id="recordLowBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_low">
                                        <?= $button_record_low ?>
                                    </button>
                                    <button id="recordHighBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_high">
                                        <?= $button_record_high ?>
                                    </button>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <label class="mb-0 small-font"><?= $min_value_text ?></label>
                                    <input type="text" class="form-control" id="minvalue" value="<?= $cali_min_hex ?>" style="width: 100px;" readonly>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <label class="mb-0 small-font"><?= $max_value_text ?></label>
                                    <input type="text" class="form-control" id="maxvalue" value="<?= $cali_max_hex ?>" style="width: 100px;" readonly>
                                </div>
                            </div>
                        </div>   
                        <hr>
                        
                        <!-- Alert Settings -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Alerts:</label>
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="email" name="email" <?= $checked_email ?>>
                                    <label class="form-check-label">Send Email Alerts <?= $alert_message ?></label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="trap" name="trap" <?= $checked_trap ?>>
                                    <label class="form-check-label">Send Traps Alerts <?= $alert_message ?></label>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Threshold Settings -->
                        <div id="threshold-section" style="display: <?= ($email || $trap) ? 'block' : 'none' ?>;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 style="font-size: 14px;">Warning Threshold Settings</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">Low Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" min="<?= $min_output ?>" max="<?= $max_output ?>" class="form-control" id="threshold_low" name="threshold_low" value="<?= htmlspecialchars($threshold_low) ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?= $unit ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">High Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" min="<?= $min_output ?>" max="<?= $max_output ?>" class="form-control" id="threshold_high" name="threshold_high" value="<?= htmlspecialchars($threshold_high) ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?= $unit ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 style="font-size: 14px;">Warning Threshold Time Frame</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">Start Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_start" name="threshold_start" value="<?= $threshold_start_formatted ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">End Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_end" name="threshold_end" value="<?= $threshold_end_formatted ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                        </div> 
                        <hr>
                        
                        <!-- Submit Button -->
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                    </form>
                </div>
            </div>
            <!-- end form -->
        </div>
    </div>

<?php 
$stmt->close();
$con->close(); 
?>

<?php require '_assets/includes/foot-include.php'; ?>

<script>
    // ------------------------------------------------------------------
    // Pass the channel number to JavaScript
    // ------------------------------------------------------------------
    var channelDisplay = <?= $channel_display ?>;
    var analogId = <?= $analog_id ?>;
    var deviceType = parseInt(document.getElementById('device_type').value);
    var minOutput = parseFloat(document.getElementById('min_output').value);
    var maxOutput = parseFloat(document.getElementById('max_output').value);

    document.addEventListener("DOMContentLoaded", function() {
        // ------------------------------------------------------------------
        // Source Radio Button Toggle
        // ------------------------------------------------------------------
        const sourceRadios = document.querySelectorAll('.source-radio');
        const constantInput = document.getElementById('constant_output');
        const trapReceiverSub = document.getElementById('trapReceiverSubConfig');
        const mappingSub = document.getElementById('mappingSubConfig');
        const scheduleSub = document.getElementById('scheduleSubConfig');
        const snmpVersionSelect = document.getElementById('snmp_version_select');
        const snmpv1 = document.getElementById('snmpv1');
        const snmpv2 = document.getElementById('snmpv2');
        const trapTypeSelect = document.querySelector('select[name="trap_type_select"]');
        const protocolSelect = document.getElementById('mapping_protocol_select');
        const msgProtocolTcp = document.getElementById('msg_protocol_tcp');
        const msgProtocolMqtt = document.getElementById('msg_protocol_mqtt');
        const msgProtocolDds = document.getElementById('msg_protocol_dds');
        const msgProtocolOpcua = document.getElementById('msg_protocol_opcua');
        const inputDeviceLabel = document.getElementById('input_device_label');
        const inputDeviceHelp = document.getElementById('input_device_help');
        const inputDeviceValue = document.getElementById('input_device_value');
        const extraFields = document.getElementById('mapping_extra_fields');
        const retainContainer = document.getElementById('retain_container');
        
        function updateSourceVisibility() {
            let selectedSource = null;
            sourceRadios.forEach(radio => {
                if (radio.checked) selectedSource = parseInt(radio.value);
            });
            
            // Show/hide sub-configs
            if (trapReceiverSub) {
                trapReceiverSub.style.display = (selectedSource === 7) ? 'block' : 'none';
            }
            if (mappingSub) {
                mappingSub.style.display = (selectedSource === 1) ? 'block' : 'none';
            }
            if (scheduleSub) {
                scheduleSub.style.display = (selectedSource === 9) ? 'block' : 'none';
            }
            
            // Enable/disable constant input when source=0
            if (constantInput) {
                constantInput.disabled = (selectedSource !== 0);
            }
            
            // Show/hide control messages
            const msgDivs = document.querySelectorAll('.control-message');
            msgDivs.forEach(div => {
                const id = div.id;
                if (id && id.startsWith('msg_source_')) {
                    const sourceNum = parseInt(id.replace('msg_source_', ''));
                    div.style.display = (selectedSource === sourceNum) ? 'block' : 'none';
                }
            });
            
            // For source 7, trigger SNMP version visibility
            if (selectedSource === 7) {
                showSelectedSNMPVersion();
                updateSpecificVisibility();
            }
            // For source 1, update protocol messages and fields
            if (selectedSource === 1) {
                updateProtocolVisibility();
            }
        }
        
        // Add event listeners to source radios
        sourceRadios.forEach(radio => {
            radio.addEventListener('change', updateSourceVisibility);
        });
        
        // Initial call
        updateSourceVisibility();
        
        // ------------------------------------------------------------------
        // SNMP Version and Specific visibility
        // ------------------------------------------------------------------
        function updateSpecificVisibility() {
            if (!snmpv1 || !trapTypeSelect) return;
            const specificInput = document.querySelector('input[name="specific"]');
            const specificRow = specificInput ? specificInput.closest('.form-group.row') : null;
            if (specificRow) {
                const selectedTrapType = trapTypeSelect.value;
                specificRow.style.display = (selectedTrapType === '6') ? 'flex' : 'none';
            }
        }
        
        function showSelectedSNMPVersion() {
            if (!snmpv1 || !snmpv2 || !snmpVersionSelect || !trapTypeSelect) return;
            const selectedVersion = snmpVersionSelect.value;
            const selectedTrapType = trapTypeSelect.value;
            
            snmpv1.style.display = 'none';
            snmpv2.style.display = 'none';
            
            if (selectedVersion === '0') {
                snmpv1.style.display = 'block';
                updateSpecificVisibility();
            } else {
                if (selectedTrapType === '6') {
                    snmpv2.style.display = 'block';
                }
                const specificInput = document.querySelector('input[name="specific"]');
                const specificRow = specificInput ? specificInput.closest('.form-group.row') : null;
                if (specificRow) specificRow.style.display = 'none';
            }
        }
        
        if (snmpVersionSelect) {
            snmpVersionSelect.addEventListener('change', function() {
                let selectedSource = null;
                sourceRadios.forEach(radio => {
                    if (radio.checked) selectedSource = parseInt(radio.value);
                });
                if (selectedSource === 7) {
                    showSelectedSNMPVersion();
                }
            });
        }
        if (trapTypeSelect) {
            trapTypeSelect.addEventListener('change', function() {
                let selectedSource = null;
                sourceRadios.forEach(radio => {
                    if (radio.checked) selectedSource = parseInt(radio.value);
                });
                if (selectedSource === 7) {
                    showSelectedSNMPVersion();
                    updateSpecificVisibility();
                }
            });
        }
        
        // ------------------------------------------------------------------
        // Mapping Protocol Visibility
        // ------------------------------------------------------------------
        function updateProtocolVisibility() {
            if (!protocolSelect) return;
            const selected = protocolSelect.value;
            [msgProtocolTcp, msgProtocolMqtt, msgProtocolDds, msgProtocolOpcua].forEach(el => {
                if (el) el.style.display = 'none';
            });
            if (selected === 'tcp' && msgProtocolTcp) msgProtocolTcp.style.display = 'block';
            else if (selected === 'mqtt' && msgProtocolMqtt) msgProtocolMqtt.style.display = 'block';
            else if (selected === 'dds' && msgProtocolDds) msgProtocolDds.style.display = 'block';
            else if (selected === 'opcua' && msgProtocolOpcua) msgProtocolOpcua.style.display = 'block';
            
            if (inputDeviceLabel && inputDeviceHelp && inputDeviceValue) {
                if (selected === 'dds') {
                    inputDeviceLabel.textContent = 'Input Participant Name:';
                    inputDeviceHelp.textContent = 'Enter the DDS participant name of the target input device. Leave blank to match any device.';
                    inputDeviceValue.placeholder = 'Enter participant name (e.g., InputParticipant1)';
                } else {
                    inputDeviceLabel.textContent = 'Input Device IP Address:';
                    inputDeviceHelp.textContent = 'Enter the IP address of the target input device. Leave blank or set to 0.0.0.0 to match any device.';
                    inputDeviceValue.placeholder = '';
                }
            }
            
            if (extraFields && retainContainer) {
                if (selected === 'opcua') {
                    extraFields.style.display = 'none';
                    retainContainer.style.display = 'block';
                } else {
                    extraFields.style.display = 'block';
                    retainContainer.style.display = 'block';
                }
            }
        }
        
        if (protocolSelect) {
            protocolSelect.addEventListener('change', function() {
                let selectedSource = null;
                sourceRadios.forEach(radio => {
                    if (radio.checked) selectedSource = parseInt(radio.value);
                });
                if (selectedSource === 1) {
                    updateProtocolVisibility();
                }
            });
        }
        
        // ------------------------------------------------------------------
        // Offset/Gain Checkbox Toggle
        // ------------------------------------------------------------------
        const offsetCheckbox = document.getElementById('adjust_offset_checkbox');
        const offsetText = document.getElementById('adjust_offset_text');
        const gainCheckbox = document.getElementById('adjust_gain_checkbox');
        const gainText = document.getElementById('adjust_gain_text');
        
        function toggleInputs() {
            if (offsetText) offsetText.disabled = !offsetCheckbox.checked;
            if (gainText) gainText.disabled = !gainCheckbox.checked;
        }
        
        if (offsetCheckbox) offsetCheckbox.addEventListener('change', toggleInputs);
        if (gainCheckbox) gainCheckbox.addEventListener('change', toggleInputs);
        toggleInputs();
        
        // ------------------------------------------------------------------
        // Threshold Section Toggle
        // ------------------------------------------------------------------
        function toggleThresholdSection() {
            const email = document.getElementById('email');
            const trap = document.getElementById('trap');
            const thresholdSection = document.getElementById('threshold-section');
            const calibration = document.getElementById('calibration');
            const caliSet = document.getElementById('cali_set');
            const calibrationSection = document.getElementById('calibration-section');
            
            if (email && trap && thresholdSection) {
                thresholdSection.style.display = (email.checked || trap.checked) ? 'block' : 'none';
            }
            
            if (calibration && calibrationSection) {
                const show = calibration.checked || (caliSet && caliSet.checked);
                calibrationSection.style.display = show ? 'block' : 'none';
            }
        }
        
        const emailCheckbox = document.getElementById('email');
        const trapCheckbox = document.getElementById('trap');
        const calibrationCheckbox = document.getElementById('calibration');
        const caliSetCheckbox = document.getElementById('cali_set');
        
        if (emailCheckbox) emailCheckbox.addEventListener('change', toggleThresholdSection);
        if (trapCheckbox) trapCheckbox.addEventListener('change', toggleThresholdSection);
        if (calibrationCheckbox) calibrationCheckbox.addEventListener('change', toggleThresholdSection);
        if (caliSetCheckbox) caliSetCheckbox.addEventListener('change', toggleThresholdSection);
        
        toggleThresholdSection();
        
        // ------------------------------------------------------------------
        // Calibration: Refresh Output
        // ------------------------------------------------------------------
        const outputToChipBtn = document.getElementById('outputToChipBtn');
        if (outputToChipBtn) {
            outputToChipBtn.addEventListener('click', function() {
                const calibrationValue = document.getElementById('inputNumber').value.trim();
                if (!calibrationValue) {
                    alert('Please enter a calibration value.');
                    return;
                }
                
                fetch("refresh_cali_2_dac.php", {
                    method: "POST",
                    headers: { "Content-Type": "application/x-www-form-urlencoded" },
                    body: `id=${analogId}&value=${encodeURIComponent(calibrationValue)}`
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        alert(data.message || 'Calibration value saved successfully!');
                    } else {
                        alert('Error: ' + (data.error || 'Unknown error'));
                    }
                })
                .catch(error => alert('Network error: ' + error));
            });
        }
        
        // ------------------------------------------------------------------
        // Record Calibration Values
        // ------------------------------------------------------------------
        function handleThresholdRecording(button) {
            const thresholdType = button.getAttribute("data-threshold");
            const rawValue = document.getElementById("inputNumber").value.trim();
            let normalizedHex = '';

            if (rawValue.toLowerCase().startsWith('0x')) {
                normalizedHex = '0x' + rawValue.slice(2).toUpperCase();
            } else if (/^\d+$/.test(rawValue)) {
                normalizedHex = '0x' + parseInt(rawValue, 10).toString(16).toUpperCase();
            } else {
                alert("Invalid input: please enter a decimal number or hex number starting with '0x'");
                return;
            }

            const formData = new FormData();
            formData.append('inputNumber', normalizedHex);
            formData.append('threshold_type', thresholdType);
            formData.append('id', analogId);

            fetch("record_calibration.php", {
                method: "POST",
                body: formData
            })
            .then(response => response.text())
            .then(() => {
                if (thresholdType === 'threshold_low') {
                    document.getElementById("minvalue").value = normalizedHex;
                } else {
                    document.getElementById("maxvalue").value = normalizedHex;
                }
            })
            .catch(error => console.error('Error:', error));
        }

        const recordLowBtn = document.getElementById("recordLowBtn");
        const recordHighBtn = document.getElementById("recordHighBtn");
        
        if (recordLowBtn) {
            recordLowBtn.addEventListener("click", function() {
                handleThresholdRecording(this);
            });
        }
        
        if (recordHighBtn) {
            recordHighBtn.addEventListener("click", function() {
                handleThresholdRecording(this);
            });
        }
        
        // ------------------------------------------------------------------
        // Calibration Set Checkbox
        // ------------------------------------------------------------------
        if (caliSetCheckbox) {
            caliSetCheckbox.addEventListener("change", function() {
                const caliSetValue = this.checked ? 1 : 0;

                fetch("update_cali_set.php", {
                    method: "POST",
                    headers: {
                        "Content-Type": "application/x-www-form-urlencoded"
                    },
                    body: `id=${analogId}&cali_set=${caliSetValue}`
                })
                .then(response => response.json())
                .then(data => {
                    if (!data.success) {
                        alert("Error updating calibration setting: " + (data.error || "Unknown error"));
                    }
                })
                .catch(err => {
                    alert("Network error: " + err);
                });
            });
        }

        // ------------------------------------------------------------------
        // Schedule Management with Value Validation
        // ------------------------------------------------------------------
        const MAX_SCHEDULES = 30;

        function validateScheduleValue(value) {
            const numValue = parseFloat(value);
            if (isNaN(numValue)) return false;
            return numValue >= minOutput && numValue <= maxOutput;
        }

        function updateScheduleCounter() {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return;
            
            const items = container.querySelectorAll('.schedule-item');
            const count = items.length;
            const remaining = MAX_SCHEDULES - count;
            const counter = document.getElementById('scheduleCounter');
            const addBtn = document.getElementById('addScheduleItemBtn');
            
            if (counter) {
                if (remaining <= 0) {
                    counter.innerHTML = ` <i class="fas fa-exclamation-triangle"></i> Maximum ${MAX_SCHEDULES} schedules reached.`;
                    counter.style.color = '#dc2626';
                } else {
                    counter.innerHTML = ` ${count} / ${MAX_SCHEDULES} schedules used. ${remaining} remaining.`;
                    counter.style.color = '#6c7e94';
                }
            }
            
            if (addBtn) {
                addBtn.disabled = (remaining <= 0);
                addBtn.title = remaining <= 0 ? `Maximum ${MAX_SCHEDULES} schedules reached` : `Add schedule (${remaining} remaining)`;
            }
        }

        function addScheduleItem(time, value, days) {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return;
            
            const items = container.querySelectorAll('.schedule-item');
            
            if (items.length >= MAX_SCHEDULES) {
                alert(`Maximum ${MAX_SCHEDULES} schedules allowed.`);
                return;
            }
            
            if (value !== undefined && !validateScheduleValue(value)) {
                alert(`Value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                return;
            }
            
            const emptyMsg = container.querySelector('.text-muted.text-center');
            if (emptyMsg) emptyMsg.remove();
            
            // Generate minute options for select (0-59)
            let minuteOptions = '';
            for (let m = 0; m < 60; m++) {
                const minuteStr = String(m).padStart(2, '0');
                const selected = m === (parseInt(time.split(':')[1]) || 0) ? 'selected' : '';
                minuteOptions += `<option value="${m}" ${selected}>${minuteStr}</option>`;
            }
            
            const div = document.createElement('div');
            div.className = 'schedule-item';
            div.innerHTML = `
                <div class="schedule-time-container">
                    <input type="time" value="${time || '08:00'}" class="form-control form-control-sm schedule-time" style="${days === 'hourly' ? 'display:none;' : 'display:inline-block;'}">
                    <div style="${days === 'hourly' ? 'display:flex;' : 'display:none;'} align-items:center; gap:6px;">
                        <span style="font-size:12px; color:#495057;">Minute:</span>
                        <select class="form-control form-control-sm schedule-minute-select" style="width:80px;">
                            ${minuteOptions}
                        </select>
                        <span style="font-size:12px; color:#6c757d;">Value:</span>
                    </div>
                </div>
                <input type="number" value="${value || 0}" class="form-control form-control-sm schedule-value" placeholder="Value" step="0.01" min="${minOutput}" max="${maxOutput}">
                <select class="form-control form-control-sm schedule-days">
                    <option value="daily" ${days === 'daily' ? 'selected' : ''}>Daily</option>
                    <option value="weekdays" ${days === 'weekdays' ? 'selected' : ''}>Weekdays</option>
                    <option value="weekends" ${days === 'weekends' ? 'selected' : ''}>Weekends</option>
                    <option value="hourly" ${days === 'hourly' ? 'selected' : ''}>Repeat Hourly</option>
                </select>
                <button type="button" class="btn btn-danger btn-xs remove-schedule-item">
                    <i class="fas fa-trash"></i>
                </button>
            `;
            container.appendChild(div);
            
            // Add event listener for days dropdown change
            const daysSelect = div.querySelector('.schedule-days');
            const timeInput = div.querySelector('.schedule-time');
            const minuteContainer = div.querySelector('.schedule-time-container > div');
            const minuteSelect = div.querySelector('.schedule-minute-select');
            
            daysSelect.addEventListener('change', function() {
                if (this.value === 'hourly') {
                    timeInput.style.display = 'none';
                    minuteContainer.style.display = 'flex';
                    // Set default minute if not set
                    if (!minuteSelect.value) {
                        minuteSelect.value = 0;
                    }
                } else {
                    timeInput.style.display = 'inline-block';
                    minuteContainer.style.display = 'none';
                    // Set default time if not set
                    if (!timeInput.value) {
                        timeInput.value = '08:00';
                    }
                }
            });
            
            // Remove button
            div.querySelector('.remove-schedule-item').addEventListener('click', function() {
                div.remove();
                updateScheduleCounter();
            });
            
            // Value validation
            const valueInput = div.querySelector('.schedule-value');
            valueInput.addEventListener('change', function() {
                if (!validateScheduleValue(this.value)) {
                    alert(`Value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                    this.value = Math.min(Math.max(parseFloat(this.value) || 0, minOutput), maxOutput);
                }
            });
            
            updateScheduleCounter();
        }

        // Add schedule item button
        document.getElementById('addScheduleItemBtn')?.addEventListener('click', function() {
            addScheduleItem('08:00', 0, 'daily');
        });

        // Remove schedule items (existing ones)
        document.querySelectorAll('.remove-schedule-item').forEach(btn => {
            btn.addEventListener('click', function() {
                this.closest('.schedule-item').remove();
                updateScheduleCounter();
            });
        });

        // Add validation to existing schedule values
        document.querySelectorAll('.schedule-value').forEach(input => {
            input.addEventListener('change', function() {
                if (!validateScheduleValue(this.value)) {
                    alert(`Value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                    this.value = Math.min(Math.max(parseFloat(this.value) || 0, minOutput), maxOutput);
                }
            });
        });

        // Add toggle for existing schedule items with hourly selected
        document.querySelectorAll('.schedule-item').forEach(item => {
            const daysSelect = item.querySelector('.schedule-days');
            const timeInput = item.querySelector('.schedule-time');
            const minuteContainer = item.querySelector('.schedule-time-container > div');
            const minuteSelect = item.querySelector('.schedule-minute-select');
            
            if (daysSelect && timeInput && minuteContainer) {
                // Initial state
                if (daysSelect.value === 'hourly') {
                    timeInput.style.display = 'none';
                    minuteContainer.style.display = 'flex';
                } else {
                    timeInput.style.display = 'inline-block';
                    minuteContainer.style.display = 'none';
                }
                
                // Handle changes
                daysSelect.addEventListener('change', function() {
                    if (this.value === 'hourly') {
                        timeInput.style.display = 'none';
                        minuteContainer.style.display = 'flex';
                        if (!minuteSelect.value) {
                            minuteSelect.value = 0;
                        }
                    } else {
                        timeInput.style.display = 'inline-block';
                        minuteContainer.style.display = 'none';
                        if (!timeInput.value) {
                            timeInput.value = '08:00';
                        }
                    }
                });
            }
        });

        // Validate fallback value
        const fallbackInput = document.getElementById('schedule_fallback');
        if (fallbackInput) {
            fallbackInput.addEventListener('change', function() {
                if (!validateScheduleValue(this.value)) {
                    alert(`Fallback value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                    this.value = Math.min(Math.max(parseFloat(this.value) || 0, minOutput), maxOutput);
                }
            });
        }

        // Initialize counter
        updateScheduleCounter();

        // Collect schedule data for form submission
        function collectScheduleData() {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return [];
            
            const items = container.querySelectorAll('.schedule-item');
            const schedules = [];
            
            items.forEach(item => {
                const daysSelect = item.querySelector('.schedule-days');
                const days = daysSelect.value;
                const value = parseFloat(item.querySelector('.schedule-value').value) || 0;
                let time;
                
                if (days === 'hourly') {
                    // Get minute from select
                    const minuteSelect = item.querySelector('.schedule-minute-select');
                    const minute = minuteSelect ? minuteSelect.value : '0';
                    time = '00:' + String(minute).padStart(2, '0');
                } else {
                    // Get time from input
                    const timeInput = item.querySelector('.schedule-time');
                    time = timeInput ? timeInput.value : '08:00';
                }
                
                schedules.push({ time, value, days });
            });
            
            return schedules;
        }

        // Add hidden input for schedule values before form submission
        const form = document.querySelector('form');
        if (form) {
            form.addEventListener('submit', function(e) {
                const container = document.getElementById('scheduleValuesContainer');
                
                // Validate all schedule values before submission
                const items = container.querySelectorAll('.schedule-item');
                let valid = true;
                
                items.forEach(item => {
                    const valueInput = item.querySelector('.schedule-value');
                    if (valueInput && !validateScheduleValue(valueInput.value)) {
                        valid = false;
                        alert(`Schedule value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                        valueInput.focus();
                    }
                });
                
                // Validate fallback
                const fallback = document.getElementById('schedule_fallback');
                if (fallback && !validateScheduleValue(fallback.value)) {
                    valid = false;
                    alert(`Fallback value must be between ${minOutput} and ${maxOutput} ${deviceType == 0 ? 'mA' : 'V'}`);
                    fallback.focus();
                }
                
                if (!valid) {
                    e.preventDefault();
                    return;
                }
                
                const schedules = collectScheduleData();
                const hiddenInput = document.createElement('input');
                hiddenInput.type = 'hidden';
                hiddenInput.name = 'schedule_values';
                hiddenInput.value = JSON.stringify(schedules);
                this.appendChild(hiddenInput);
            });
        }
    });
</script>