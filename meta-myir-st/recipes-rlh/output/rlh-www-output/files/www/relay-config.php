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

// Get channel number from URL parameter (1-12 for display)
$channel_display = isset($_GET['ch']) ? (int)$_GET['ch'] : 1;
if ($channel_display < 1 || $channel_display > 12) {
    $channel_display = 1; // Default to channel 1 if invalid
}

// Convert display channel (1-12) to database ID (0-11 for output table)
$output_id = $channel_display - 1;
// trap_alarm tables use 1-12 directly
$trap_id = $channel_display;

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values from output table using output_id (0-11)
$stmt = $con->prepare("SELECT * FROM output WHERE id = ?");
$stmt->bind_param("i", $output_id);
$stmt->execute();
$result = $stmt->get_result();
$row = $result->fetch_assoc();

// put sql info in variables
$email = $row['email'] ?? 0;
$trap = $row['trap'] ?? 0;
$control = $row['control'] ?? 0;
$name = $row['name'] ?? '';
$note = $row['note'] ?? '';
$retain = $row['retain'] ?? 0;
$status = $row['status'] ?? 0;
$selected_input = $row['selected_input'] ?? 0;

// Get mapping protocol from output table (1=TCP/TLS, 2=MQTT, 3=DDS, 4=OPCUA)
$mapping_protocol = $row['mapping_protocol'] ?? 1;
// Convert to string for select option comparison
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

// Get input device IP from mapping_device column
$input_device_ip = $row['mapping_device'] ?? '192.168.1.100';

// Schedule control values
$schedule_fallback = $row['schedule_fallback'] ?? 0;
$schedule_values   = $row['schedule_values'] ?? null;

// Parse schedule values for display
$schedule_values_array = json_decode($schedule_values ?? '[]', true);
if (!is_array($schedule_values_array)) {
    $schedule_values_array = [];
}

$checked1 = ($email == 1) ? 'checked="checked"' : '';
$checked2 = ($trap == 1) ? 'checked="checked"' : '';

// Set checked states for control radio buttons (0-9)
$checked = ['', '', '', '', '', '', '', '', '', ''];
$checked[$control] = 'checked="checked"';
list($checked0, $checked1_val, $checked2_val, $checked3_val, $checked4_val, $checked5_val, $checked6_val, $checked7_val, $checked8_val, $checked9_val) = $checked;
$checked4 = ($retain == 1) ? 'checked="checked"' : '';

// Get trap alarm ON values using trap_id (1-12)
$stmt2 = $con->prepare("SELECT * FROM trap_alarm_on WHERE id = ?");
$stmt2->bind_param("i", $trap_id);
$stmt2->execute();
$result2 = $stmt2->get_result();
$row2 = $result2->fetch_assoc();

$enable_on            = $row2['enable'] ?? 0;
$version_on           = $row2['version'] ?? 0;
$enterprise_oid_on    = $row2['enterprise_oid'] ?? '';
$agent_address_on     = $row2['agent_address'] ?? '';
$generic_trap_t_on    = $row2['generic_trap_t'] ?? 0;
$specific_on          = $row2['specific_trap_num'] ?? '';
$trap_oid_on          = $row2['trap_oid'] ?? '';
$trap_value_on        = $row2['trapvalue'] ?? '';
$source_ip_on         = $row2['source_ip'] ?? ''; 

$checked7 = ($enable_on == 1) ? 'checked="checked"' : '';

// Get trap alarm OFF values using trap_id (1-12)
$stmt3 = $con->prepare("SELECT * FROM trap_alarm_off WHERE id = ?");
$stmt3->bind_param("i", $trap_id);
$stmt3->execute();
$result3 = $stmt3->get_result();
$row3 = $result3->fetch_assoc();

$enable_off            = $row3['enable'] ?? 0;
$version_off           = $row3['version'] ?? 0;
$enterprise_oid_off    = $row3['enterprise_oid'] ?? '';
$agent_address_off     = $row3['agent_address'] ?? '';
$generic_trap_t_off    = $row3['generic_trap_t'] ?? 0;
$specific_off          = $row3['specific_trap_num'] ?? '';
$trap_oid_off          = $row3['trap_oid'] ?? '';
$trap_value_off        = $row3['trapvalue'] ?? '';
$source_ip_off         = $row3['source_ip'] ?? '';

$checked8 = ($enable_off == 1) ? 'checked="checked"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>Relay <?= $channel_display ?> Configuration</title>
    <style>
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

        /* ================================
           Schedule styles
           ================================ */
        .scheduled-values-container {
            border: 1px solid #e2e8f0;
            border-radius: 6px;
            padding: 10px;
            background: white;
            margin-top: 4px;
            min-height: 60px;

            /* shrink-wrap to content, stack rows vertically */
            display: inline-flex;
            flex-direction: column;
            align-items: flex-start;
            width: fit-content;
            max-width: 100%;
            overflow-x: auto;
        }
        .schedule-item {
            display: flex;
            flex-direction: row;
            flex-wrap: nowrap;
            align-items: center;
            gap: 8px;
            margin-bottom: 8px;
            padding: 6px 8px;
            background: #f8fafc;
            border-radius: 4px;
            border: 1px solid #eef2f6;
            white-space: nowrap;
            width: fit-content;
            max-width: 100%;
        }
        .schedule-item:last-of-type {
            margin-bottom: 0;
        }
        .schedule-time-container {
            display: flex;
            flex-direction: row;
            flex-wrap: nowrap;
            gap: 8px;
            align-items: center;
        }
        .schedule-item input[type="time"] {
            width: 120px;
            padding: 4px 8px;
            border: 1px solid #dce3ec;
            border-radius: 4px;
            flex-shrink: 0;
        }
        .schedule-item select {
            padding: 4px 8px;
            border: 1px solid #dce3ec;
            border-radius: 4px;
            flex-shrink: 0;
        }

        /* Narrow the "Daily / Weekdays / Weekends / Repeat Hourly" dropdown */
        .schedule-days {
            width: 130px !important;
            min-width: 130px;
            flex-shrink: 0;
        }

        /* Keep the "OFF (0) / ON (1)" state dropdown compact */
        .schedule-value {
            width: 100px !important;
            min-width: 100px;
            flex-shrink: 0;
        }

        /* Minute dropdown inside hourly rows */
        .schedule-minute-select {
            width: 70px !important;
            min-width: 70px;
        }

        /* Make the delete button always visible and never shrink */
        .schedule-item .remove-schedule-item {
            flex-shrink: 0;
            flex-grow: 0;
            width: 32px;
            min-width: 32px;
            height: 28px;
            padding: 0;
            display: inline-flex;
            align-items: center;
            justify-content: center;
            visibility: visible !important;
            opacity: 1 !important;
        }
        .schedule-item .remove-schedule-item i {
            font-size: 12px;
        }

        #addScheduleItemBtn {
            align-self: flex-start;
            white-space: nowrap;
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
                overflow-x: auto;
            }
            .schedule-item {
                flex-direction: row;
                flex-wrap: nowrap;
            }
        }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            
            <h2 class="mb-4">Relay <?= $channel_display ?> Configuration
            <!-- Help link to manual -->
                <a href="manual.php?page=configuration.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_relay" class="error_message">
                <p>
                    <?php 
                        $error_message_relay = $_SESSION['error_message_relay'] ?? '';
                        echo htmlspecialchars($error_message_relay);
                        unset($_SESSION['error_message_relay']);
                    ?>
                </p>
            </div>
            <div id="success_message_relay" class="success_message">
                <p>
                    <?php 
                        $success_message_relay = $_SESSION['success_message_relay'] ?? '';
                        echo htmlspecialchars($success_message_relay);
                        unset($_SESSION['success_message_relay']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-output.php" method="post">
                        
                        <!-- Hidden fields to pass both IDs -->
                        <input type="hidden" name="channel_display" value="<?= $channel_display ?>">
                        <input type="hidden" name="output_id" value="<?= $output_id ?>">
                        <input type="hidden" name="trap_id" value="<?= $trap_id ?>">
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="relay_name" name="relay_name" maxlength="50" value="<?= htmlspecialchars($name) ?>">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Description:</label>
                            <div class="col-sm-10">
                                <textarea class="form-control" id="relay_description" name="relay_description" rows="3" maxlength="200"><?= htmlspecialchars($note) ?></textarea>
                            </div>
                        </div>
                        
                        <hr>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"><label class="col-form-label">Notifications & Alerts</label></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-relay" type="checkbox" id="relay_email" name="relay_email" <?= $checked1 ?>>
                                    <label class="form-check-label">Send Email Alerts on State Change</label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-relay" type="checkbox" id="relay_trap" name="relay_trap" <?= $checked2 ?>>
                                    <label class="form-check-label">Send SNMP Traps on State Change</label>
                                </div>
                            </div>
                        </div>
                        <hr>
                        
                        <!-- Relay Control Section -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"><label class="col-form-label">Relay control:</label></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio0" class="form-check-relay" type="radio" name="control_radio" value="0" <?= $checked0 ?>>
                                    <label class="form-check-label">Turn off the relay.</label>
                                    <div id="msg_control_0" class="control-message" style="max-width: 600px;">🔴 Relay will be forced OFF regardless of other conditions.</div>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio1" class="form-check-relay" type="radio" name="control_radio" value="1" <?= $checked1_val ?>>
                                    <label class="form-check-label">Turn on the relay.</label>
                                    <div id="msg_control_1" class="control-message" style="max-width: 600px;">🟢 Relay will be forced ON regardless of other conditions.</div>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio2" class="form-check-relay" type="radio" name="control_radio" value="2" <?= $checked2_val ?>>
                                    <label class="form-check-label">REST API</label>
                                    <div id="msg_control_2" class="control-message" style="max-width: 600px;">🌐 Relay controlled via REST API. Endpoints: GET /relays/<?= $channel_display ?>, PUT /relays/<?= $channel_display ?> with Bearer token authentication. <a href="web.php" target="_blank">Click here for REST API Configuration →</a></div>
                                </div>
                            </div>
                        </div> 

                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio3" class="form-check-relay" type="radio" name="control_radio" value="3" <?= $checked3_val ?>>
                                    <label class="form-check-label">Modbus TCP</label>
                                    <div id="msg_control_3" class="control-message" style="max-width: 600px;">📟 Relay controlled via Modbus TCP protocol. <a href="modbus-tcp.php" target="_blank">Click here for Modbus TCP Configuration →</a></div>
                                </div>
                            </div>
                        </div>

                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio4" class="form-check-relay" type="radio" name="control_radio" value="4" <?= $checked4_val ?>>
                                    <label class="form-check-label">SNMP Set</label>
                                    <div id="msg_control_4" class="control-message" style="max-width: 600px;">📡 Relay controlled via SNMP SET commands. <a href="snmp-port.php" target="_blank">Click here for SNMP Configuration →</a></div>
                                </div>
                            </div>
                        </div>  

                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio5" class="form-check-relay" type="radio" name="control_radio" value="5" <?= $checked5_val ?>>
                                    <label class="form-check-label">DNPv3 TCP</label>
                                    <div id="msg_control_5" class="control-message" style="max-width: 600px;">⚡ Relay controlled via DNPv3 protocol. <a href="dnp.php" target="_blank">Click here for DNPv3 Configuration →</a></div>
                                </div>
                            </div>
                        </div>                        
                                
                        <!-- Trap Receiver Option with its sub-config -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio6" class="form-check-relay" type="radio" name="control_radio" value="6" <?= $checked6_val ?>>
                                    <label class="form-check-label">Trap Receiver</label>
                                    <div id="msg_control_6" class="control-message" style="max-width: 600px;">
                                        <div>📨 Relay controlled by incoming SNMP traps. Configure trap conditions below.</div>
                                        <!-- Info message -->
                                        <div class="info-message mt-2">
                                            <strong>📡 SNMP Trap Configuration:</strong> Configure when to turn the relay ON or OFF based on incoming SNMP traps.<br>
                                            <small>• Trap ON conditions: When the specified trap is received, the relay will turn ON.</small><br>
                                            <small>• Trap OFF conditions: When the specified trap is received, the relay will turn OFF.</small><br>
                                            <small>• Leave fields blank to match any trap of the selected type.</small>
                                        </div>
                                    </div>
                                </div>
                                
                                <!-- Trap Alarm Sections - Sub-part of Trap Receiver -->
                                <div id="trapAlarmContainer" class="sub-config" style="display: none;">
                                    <hr>
                                    <!-- Trap Alarm On Section -->
                                    <div class="form-group row mb-0">
                                        <div class="col-sm-2"><label class="col-form-label">Trap On Conditions:</label></div>
                                        <div class="col-sm-10">
                                            <div class="form-check">
                                                <input class="form-check-relay" type="checkbox" id="enable_trap_trigge_on" name="enable_trap_trigge_on" <?= $checked7 ?>>
                                                <label class="form-check-label">Enable SNMP Trap to Turn On the Relay</label>
                                            </div>
                                            <div class="small-help">When enabled, the relay will turn ON when the specified trap is received</div>
                                        </div>
                                    </div>
                                    
                                    <div id="snmp_trap_alarm_on" style="display: none;">
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label"> SNMP Version:</label>
                                            <div class="col-sm-10">
                                                <select class="form-control default_select" id="snmp_version_select_on" name="snmp_version_select_on">
                                                    <option value="0" <?php echo $version_on == 0 ? 'selected' : ''; ?>>SNMPv1</option>
                                                    <option value="1" <?php echo $version_on == 1 ? 'selected' : ''; ?>>SNMPv2c/SNMPv3</option>
                                                </select>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Source IP:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="source_ip_on" placeholder="Enter source ip address" value="<?php echo htmlspecialchars($source_ip_on); ?>">
                                                <div class="small-help">Leave empty to accept traps from any IP address</div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                            <div class="col-sm-10">
                                                <select class="form-control default_select" name="trap_type_select_on">
                                                    <option value="0"<?php echo $generic_trap_t_on == 0 ? 'selected' : ''; ?>>Cold Start</option>
                                                    <option value="1"<?php echo $generic_trap_t_on == 1 ? 'selected' : ''; ?>>Warm Start</option>
                                                    <option value="2"<?php echo $generic_trap_t_on == 2 ? 'selected' : ''; ?>>Link Down</option>
                                                    <option value="3"<?php echo $generic_trap_t_on == 3 ? 'selected' : ''; ?>>Link Up</option>
                                                    <option value="4"<?php echo $generic_trap_t_on == 4 ? 'selected' : ''; ?>>Authentication Failure</option>
                                                    <option value="5"<?php echo $generic_trap_t_on == 5 ? 'selected' : ''; ?>>EGP Neighbor Loss</option>
                                                    <option value="6"<?php echo $generic_trap_t_on == 6 ? 'selected' : ''; ?>>Enterprise Specific</option>
                                                </select>
                                            </div>
                                        </div>
                                        
                                        <div id="snmpv1_on" style="display: none;">  
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Specific:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="specific_on" placeholder="Enter Specific Value" value="<?php echo htmlspecialchars($specific_on); ?>">
                                                    <div class="small-help">Required for Enterprise Specific traps (0-2147483647)</div>
                                                </div>
                                            </div>
                                            
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Enterprise OID:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="enterprise_oid_v1_on" placeholder="Enter Enterprise OID" value="<?php echo htmlspecialchars($enterprise_oid_on); ?>">
                                                    <div class="small-help">Enterprise OID (e.g., .1.3.6.1.4.1.xxxx)</div>
                                                </div>
                                            </div>
                                            
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Agent Address:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="agent_address_on" placeholder="Enter Agent Address" value="<?php echo htmlspecialchars($agent_address_on); ?>">
                                                    <div class="small-help">Agent IP address or hostname</div>
                                                </div>
                                            </div>
                                        </div>
                                        
                                        <div id="snmpv2_on" style="display: none;"> 
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Special OID:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="enterprise_oid_v2_on" placeholder="Enter Special OID" value="<?php echo htmlspecialchars($enterprise_oid_on); ?>">
                                                    <div class="small-help">SNMPv2 trap OID (e.g., .1.3.6.1.6.3.1.1.5.1)</div>
                                                </div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Trap OID:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="trap_oid_on" placeholder="Enter Trap OID (optional)" value="<?php echo htmlspecialchars($trap_oid_on); ?>">
                                                <div class="small-help">Optional: Specific OID to match within the trap</div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Trap Value:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="trap_value_on" rows="2" maxlength="100" placeholder="Enter trap values or varbinds (optional)" value="<?php echo htmlspecialchars($trap_value_on); ?>">
                                                <div class="small-help">Optional: Expected value(s) to match (comma-separated for multiple)</div>
                                            </div>
                                        </div>
                                    </div>
                                    
                                    <hr>
                                    
                                    <!-- Trap Alarm Off Section -->
                                    <div class="form-group row mb-0">
                                        <div class="col-sm-2"><label class="col-form-label">Trap Off Conditions:</label></div>
                                        <div class="col-sm-10">
                                            <div class="form-check">
                                                <input class="form-check-relay" type="checkbox" id="enable_trap_trigge_off" name="enable_trap_trigge_off" <?= $checked8 ?>>
                                                <label class="form-check-label">Enable SNMP Trap to Turn Off the Relay</label>
                                            </div>
                                            <div class="small-help">When enabled, the relay will turn OFF when the specified trap is received</div>
                                        </div>
                                    </div>
                                    
                                    <div id="snmp_trap_alarm_off" style="display: none;">
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label"> SNMP Version:</label>
                                            <div class="col-sm-10">
                                                <select class="form-control default_select" id="snmp_version_select_off" name="snmp_version_select_off">
                                                    <option value="0" <?php echo $version_off == 0 ? 'selected' : ''; ?>>SNMPv1</option>
                                                    <option value="1" <?php echo $version_off == 1 ? 'selected' : ''; ?>>SNMPv2c/SNMPv3</option>
                                                </select>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Source IP:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="source_ip_off" placeholder="Enter source ip address" value="<?php echo htmlspecialchars($source_ip_off); ?>">
                                                <div class="small-help">Leave empty to accept traps from any IP address</div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                            <div class="col-sm-10">
                                                <select class="form-control default_select" name="trap_type_select_off">
                                                    <option value="0"<?php echo $generic_trap_t_off == 0 ? 'selected' : ''; ?>>Cold Start</option>
                                                    <option value="1"<?php echo $generic_trap_t_off == 1 ? 'selected' : ''; ?>>Warm Start</option>
                                                    <option value="2"<?php echo $generic_trap_t_off == 2 ? 'selected' : ''; ?>>Link Down</option>
                                                    <option value="3"<?php echo $generic_trap_t_off == 3 ? 'selected' : ''; ?>>Link Up</option>
                                                    <option value="4"<?php echo $generic_trap_t_off == 4 ? 'selected' : ''; ?>>Authentication Failure</option>
                                                    <option value="5"<?php echo $generic_trap_t_off == 5 ? 'selected' : ''; ?>>EGP Neighbor Loss</option>
                                                    <option value="6"<?php echo $generic_trap_t_off == 6 ? 'selected' : ''; ?>>Enterprise Specific</option>
                                                </select>
                                            </div>
                                        </div>
                                        
                                        <div id="snmpv1_off" style="display: none;">   
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Specific:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="specific_off" placeholder="Enter Specific Value" value="<?php echo htmlspecialchars($specific_off); ?>">
                                                    <div class="small-help">Required for Enterprise Specific traps (0-2147483647)</div>
                                                </div>
                                            </div>                            
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Enterprise OID:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="enterprise_oid_v1_off" placeholder="Enter Enterprise OID" value="<?php echo htmlspecialchars($enterprise_oid_off); ?>">
                                                    <div class="small-help">Enterprise OID (e.g., .1.3.6.1.4.1.xxxx)</div>
                                                </div>
                                            </div>
                                            
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Agent Address:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="agent_address_off" placeholder="Enter Agent Address" value="<?php echo htmlspecialchars($agent_address_off); ?>">
                                                    <div class="small-help">Agent IP address or hostname</div>
                                                </div>
                                            </div>
                                        </div>
                                        
                                        <div id="snmpv2_off" style="display: none;"> 
                                            <div class="form-group row">
                                                <label class="col-sm-2 col-form-label">Special OID:</label>
                                                <div class="col-sm-10">
                                                    <input type="text" class="form-control" name="enterprise_oid_v2_off" placeholder="Enter Special OID" value="<?php echo htmlspecialchars($enterprise_oid_off); ?>">
                                                    <div class="small-help">SNMPv2 trap OID (e.g., .1.3.6.1.6.3.1.1.5.1)</div>
                                                </div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Trap OID:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="trap_oid_off" placeholder="Enter Trap OID (optional)" value="<?php echo htmlspecialchars($trap_oid_off); ?>">
                                                <div class="small-help">Optional: Specific OID to match within the trap</div>
                                            </div>
                                        </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Trap Value:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="trap_value_off" rows="2" maxlength="100" placeholder="Enter trap values or varbinds (optional)" value="<?php echo htmlspecialchars($trap_value_off); ?>">
                                                <div class="small-help">Optional: Expected value(s) to match (comma-separated for multiple)</div>
                                            </div>
                                        </div>
                                    </div>
                                    <hr>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Mapping to Input Option with its sub-config -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio7" class="form-check-relay" type="radio" name="control_radio" value="7" <?= $checked7_val ?>>
                                    <label class="form-check-label">Mapping to the Input.</label>
                                    <div id="msg_control_7" class="control-message" style="max-width: 400px;">🔗 Relay follows input device state. Configure mapping protocol below.</div>
                                </div>
                                                                <!-- Mapping Protocol Config - Sub-part of Mapping to Input -->
                                <div id="mappingProtocolConfig" class="sub-config" style="display: none;">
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
                                            <!-- Protocol-specific messages -->
                                            <div id="msg_protocol_tcp" class="protocol-message" style="display: none; max-width: 400px;">
                                                🔌 TCP/TLS Protocol selected. <a href="tunnel-system-pairing.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_mqtt" class="protocol-message" style="display: none; max-width: 400px;">
                                                📡 MQTT Protocol selected. <a href="mqtt-sub.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_dds" class="protocol-message" style="display: none; max-width: 400px;">
                                                🚀 DDS (Data Distribution Service) selected. <a href="dds-config.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                            <div id="msg_protocol_opcua" class="protocol-message" style="display: none; max-width: 400px;">
                                                🚀 OPC UA selected. <a href="opcua-configuration.php" target="_blank">Click here for Configuration →</a>
                                            </div>
                                        </div>
                                    </div>    
                                    
                                    <!-- Mapping extra fields: IP and port -->
                                    <div id="mapping_extra_fields">
                                        <div class="form-group row" id="input_device_field_container">
                                            <label class="col-sm-2 col-form-label" id="input_device_label">Input Device IP Address:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" id="input_device_value" name="input_device_ip" value="<?= htmlspecialchars($input_device_ip) ?>">
                                                <div class="small-help" id="input_device_help">Enter the IP address of the target input device. Leave blank or set to 0.0.0.0 to match any device.</div>
                                            </div>
                                        </div>
                                        <div class="form-group row" id="map_input_port_row">
                                            <label class="col-sm-2 col-form-label">Map to Input Channel:</label>
                                            <div class="col-sm-10">
                                                <select name="selected_input_advanced" class="form-control default_select">
                                                    <?php
                                                    for ($i = 0; $i <= 11; $i++) {
                                                        $display_num = $i + 1;
                                                        $selected = ($selected_input == $i) ? 'selected' : '';
                                                        echo "<option value=\"$i\" $selected>Input $display_num</option>";
                                                    }
                                                    ?>
                                                </select>
                                                <div class="small-help">Each relay port maps to exactly one IP device input port (1:1)</div>
                                            </div>
                                        </div>
                                    </div>
                                    <!-- Mapping extra fields: IP and port -->
                                    
                                    <!-- Retain checkbox – separate container -->
                                    <div id="retain_container">
                                        <div class="form-group row">
                                            <div class="col-sm-2"></div>
                                            <div class="col-sm-10">
                                                <div class="form-check">
                                                    <input class="form-check-input" type="checkbox" id="retainStateAdvanced" name="relay_retain_advanced" <?= $checked4 ?>>
                                                    <label class="form-check-label">Retain Relay State on Disconnect</label>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                    
                                    
                                    <!-- retain checkbox – separate container -->
                                    
                                    <hr>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Conditional Logic Engine (Method 8) -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio8" class="form-check-relay" type="radio" name="control_radio" value="8" <?= $checked8_val ?>>
                                    <label class="form-check-label">Conditional Logic Engine
                                        <a href="manual.php?page=cle.html" class="btn btn-sm btn-outline-info ml-2">
                                            <i class="fas fa-question-circle"></i> Help
                                        </a>
                                    </label>
                                    <div id="msg_control_8" class="control-message" style="max-width: 600px;">
                                        🔗 Relay state determined by configurable logic rules using received MQTT/DDS/OPC-UA data variables. 
                                        <a href="conditional-logic-engine-config.php" target="_blank">Click here for Conditional Logic Engine Configuration →</a>
                                    </div>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Schedule Control (Method 9) -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input id="control_radio9" class="form-check-relay" type="radio" name="control_radio" value="9" <?= $checked9_val ?>>
                                    <label class="form-check-label">Schedule Control</label>
                                    <div id="msg_control_9" class="control-message" style="max-width: 600px;">
                                        ⏰ Relay follows a time-based schedule. Configure schedule below.
                                    </div>
                                </div>

                                <!-- Sub‑configuration for Schedule Control -->
                                <div id="scheduleSubConfig" class="sub-config" style="display: <?= ($control == 9) ? 'block' : 'none' ?>;">

                                    <!-- Fallback State Row -->
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Fallback State:</label>
                                        <div class="col-sm-10">
                                            <select class="form-control default_select" id="schedule_fallback" name="schedule_fallback" style="max-width: 200px;">
                                                <option value="0" <?= ($schedule_fallback == 0) ? 'selected' : '' ?>>OFF (0)</option>
                                                <option value="1" <?= ($schedule_fallback == 1) ? 'selected' : '' ?>>ON (1)</option>
                                            </select>
                                            <div class="small-help">Relay state to use when no schedule matches the current time. Only 0 (OFF) or 1 (ON).</div>
                                        </div>
                                    </div>

                                    <!-- Scheduled Values Row -->
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Scheduled Values:</label>
                                        <div class="col-sm-10">
                                            <div id="scheduleValuesContainer" class="scheduled-values-container">
                                                <?php
                                                if (empty($schedule_values_array)) {
                                                    echo '<div class="text-muted text-center py-2">No scheduled values defined.</div>';
                                                } else {
                                                    foreach ($schedule_values_array as $item) {
                                                        $time  = $item['time'] ?? '08:00';
                                                        $value = isset($item['value']) ? (int)$item['value'] : 0;
                                                        $days  = $item['days'] ?? 'daily';

                                                        // Extract minute for hourly mode
                                                        $minute = 0;
                                                        if (strpos($time, ':') !== false) {
                                                            $parts  = explode(':', $time);
                                                            $minute = (int)$parts[1];
                                                        }
                                                        ?>
                                                        <div class="schedule-item">
                                                            <div class="schedule-time-container">
                                                                <input type="time" value="<?= htmlspecialchars($time) ?>" class="form-control form-control-sm schedule-time" style="<?= $days == 'hourly' ? 'display:none;' : 'display:inline-block;' ?>">
                                                                <div style="<?= $days == 'hourly' ? 'display:inline-flex;' : 'display:none;' ?> align-items:center; gap:6px;">
                                                                    <span style="font-size:12px; color:#495057;">Minute:</span>
                                                                    <select class="form-control form-control-sm schedule-minute-select">
                                                                        <?php for ($m = 0; $m < 60; $m++): ?>
                                                                            <option value="<?= $m ?>" <?= $m == $minute ? 'selected' : '' ?>>
                                                                                <?= sprintf('%02d', $m) ?>
                                                                            </option>
                                                                        <?php endfor; ?>
                                                                    </select>
                                                                    <span style="font-size:12px; color:#6c757d;">State:</span>
                                                                </div>
                                                            </div>
                                                            <select class="form-control form-control-sm schedule-value">
                                                                <option value="0" <?= $value == 0 ? 'selected' : '' ?>>OFF (0)</option>
                                                                <option value="1" <?= $value == 1 ? 'selected' : '' ?>>ON (1)</option>
                                                            </select>
                                                            <select class="form-control form-control-sm schedule-days">
                                                                <option value="daily"    <?= $days == 'daily'    ? 'selected' : '' ?>>Daily</option>
                                                                <option value="weekdays" <?= $days == 'weekdays' ? 'selected' : '' ?>>Weekdays</option>
                                                                <option value="weekends" <?= $days == 'weekends' ? 'selected' : '' ?>>Weekends</option>
                                                                <option value="hourly"   <?= $days == 'hourly'   ? 'selected' : '' ?>>Repeat Hourly</option>
                                                            </select>
                                                            <button type="button" class="btn btn-danger btn-xs remove-schedule-item">
                                                                <i class="fas fa-trash"></i>
                                                            </button>
                                                        </div>
                                                        <?php
                                                    }
                                                }
                                                ?>

                                                <!-- Add Schedule button INSIDE the container -->
                                                <button type="button" class="btn btn-sm btn-secondary mt-2" id="addScheduleItemBtn">
                                                    <i class="fas fa-plus"></i> Add Schedule
                                                </button>
                                            </div>

                                            <!-- Counter + help stay OUTSIDE so they don't affect container width -->
                                            <span id="scheduleCounter" class="ml-2 text-muted small">0 / 30 schedules used. 30 remaining.</span>
                                            <div class="small-help mt-1">
                                                <i class="fas fa-info-circle"></i>
                                                Define specific times and their corresponding relay state (ON/OFF).<br>
                                                <strong>Daily/Weekdays/Weekends:</strong> Schedule at specific times (e.g., 08:30).<br>
                                                <strong>Repeat Hourly:</strong> Schedule repeats every hour at the specified minute (e.g., :15 means 8:15, 9:15, 10:15, etc.).<br>
                                                Maximum <strong>30</strong> schedules per relay.
                                            </div>
                                        </div>
                                    </div>
                                    <hr>
                                </div>
                            </div>
                        </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                        
                    </form>
                </div>
            </div>
            <!-- end form -->
        </div>
    </div>
    
    <!-- Include the shared JavaScript file -->
    <script src="_assets/includes/relay-config.js"></script>
    
    <!-- JavaScript for dynamic sections -->
    <script>
        // Get all control radio buttons
        const controlRadio0 = document.getElementById('control_radio0');
        const controlRadio1 = document.getElementById('control_radio1');
        const controlRadio2 = document.getElementById('control_radio2');
        const controlRadio3 = document.getElementById('control_radio3');
        const controlRadio4 = document.getElementById('control_radio4');
        const controlRadio5 = document.getElementById('control_radio5');
        const controlRadio6 = document.getElementById('control_radio6');
        const controlRadio7 = document.getElementById('control_radio7');
        const controlRadio8 = document.getElementById('control_radio8');
        const controlRadio9 = document.getElementById('control_radio9');
        
        const mappingConfig = document.getElementById('mappingProtocolConfig');
        const trapAlarmContainer = document.getElementById('trapAlarmContainer');
        const scheduleSub = document.getElementById('scheduleSubConfig');
        
        // Get all control message divs
        const msgControl0 = document.getElementById('msg_control_0');
        const msgControl1 = document.getElementById('msg_control_1');
        const msgControl2 = document.getElementById('msg_control_2');
        const msgControl3 = document.getElementById('msg_control_3');
        const msgControl4 = document.getElementById('msg_control_4');
        const msgControl5 = document.getElementById('msg_control_5');
        const msgControl6 = document.getElementById('msg_control_6');
        const msgControl7 = document.getElementById('msg_control_7');
        const msgControl8 = document.getElementById('msg_control_8');
        const msgControl9 = document.getElementById('msg_control_9');
        
        // Protocol message elements
        const protocolSelect = document.getElementById('mapping_protocol_select');
        const msgProtocolTcp = document.getElementById('msg_protocol_tcp');
        const msgProtocolMqtt = document.getElementById('msg_protocol_mqtt');
        const msgProtocolDds = document.getElementById('msg_protocol_dds');
        const msgProtocolOpcua = document.getElementById('msg_protocol_opcua');
        
        // Input device field elements for dynamic label change
        const inputDeviceLabel = document.getElementById('input_device_label');
        const inputDeviceHelp = document.getElementById('input_device_help');
        const inputDeviceValue = document.getElementById('input_device_value');
        const inputDeviceContainer = document.getElementById('input_device_field_container');
        const extraFieldsWrapper = document.getElementById('mapping_extra_fields');
        
        const allMessages = [msgControl0, msgControl1, msgControl2, msgControl3, msgControl4, msgControl5, msgControl6, msgControl7, msgControl8, msgControl9];
        
        function hideAllMessages() {
            allMessages.forEach(msg => {
                if (msg) msg.style.display = 'none';
            });
        }
        
        function showMessageForSelected() {
            hideAllMessages();
            
            if (controlRadio0 && controlRadio0.checked && msgControl0) {
                msgControl0.style.display = 'block';
            } else if (controlRadio1 && controlRadio1.checked && msgControl1) {
                msgControl1.style.display = 'block';
            } else if (controlRadio2 && controlRadio2.checked && msgControl2) {
                msgControl2.style.display = 'block';
            } else if (controlRadio3 && controlRadio3.checked && msgControl3) {
                msgControl3.style.display = 'block';
            } else if (controlRadio4 && controlRadio4.checked && msgControl4) {
                msgControl4.style.display = 'block';
            } else if (controlRadio5 && controlRadio5.checked && msgControl5) {
                msgControl5.style.display = 'block';
            } else if (controlRadio6 && controlRadio6.checked && msgControl6) {
                msgControl6.style.display = 'block';
            } else if (controlRadio7 && controlRadio7.checked && msgControl7) {
                msgControl7.style.display = 'block';
            } else if (controlRadio8 && controlRadio8.checked && msgControl8) {
                msgControl8.style.display = 'block';
            } else if (controlRadio9 && controlRadio9.checked && msgControl9) {
                msgControl9.style.display = 'block';
            }
        }
        
        function hideAllProtocolMessages() {
            if (msgProtocolTcp) msgProtocolTcp.style.display = 'none';
            if (msgProtocolMqtt) msgProtocolMqtt.style.display = 'none';
            if (msgProtocolDds) msgProtocolDds.style.display = 'none';
            if (msgProtocolOpcua) msgProtocolOpcua.style.display = 'none';
        }
        
        function updateInputDeviceField() {
            if (protocolSelect && inputDeviceLabel && inputDeviceHelp && inputDeviceValue) {
                const selectedValue = protocolSelect.value;
                const extraFields = document.getElementById('mapping_extra_fields');
                const retainContainer = document.getElementById('retain_container');
                const inputDeviceRow = document.getElementById('input_device_field_container');
                const mapPortRow = document.getElementById('map_input_port_row');
                
                if (selectedValue === 'opcua') {
                    // Hide IP/port fields, show retain checkbox
                    if (extraFields) extraFields.style.display = 'none';
                    if (retainContainer) retainContainer.style.display = 'block';
                } else {
                    // Show IP/port fields, hide retain checkbox
                    if (extraFields) extraFields.style.display = 'block';
                    if (retainContainer) retainContainer.style.display = 'block';
                    
                    // Update labels for DDS vs others
                    if (selectedValue === 'dds') {
                        inputDeviceLabel.textContent = 'Input Participant Name:';
                        inputDeviceHelp.textContent = 'Enter the DDS participant name of the target input device. Leave blank to match any device.';
                        inputDeviceValue.placeholder = 'Enter participant name (e.g., InputParticipant1)';
                    } else {
                        inputDeviceLabel.textContent = 'Input Device IP Address:';
                        inputDeviceHelp.textContent = 'Enter the IP address of the target input device. Leave blank or set to 0.0.0.0 to match any device.';
                        inputDeviceValue.placeholder = '';
                    }
                }
            }
        }
        
        function showProtocolMessage() {
            hideAllProtocolMessages();
            
            if (protocolSelect) {
                const selectedValue = protocolSelect.value;
                if (selectedValue === 'tcp' && msgProtocolTcp) {
                    msgProtocolTcp.style.display = 'block';
                } else if (selectedValue === 'mqtt' && msgProtocolMqtt) {
                    msgProtocolMqtt.style.display = 'block';
                } else if (selectedValue === 'dds' && msgProtocolDds) {
                    msgProtocolDds.style.display = 'block';
                } else if (selectedValue === 'opcua' && msgProtocolOpcua) {
                    msgProtocolOpcua.style.display = 'block';
                }
                updateInputDeviceField();
            }
        }
        
        function updateVisibility() {
            // Check which radio is selected
            if (controlRadio7 && controlRadio7.checked) {
                // Mapping to the Input selected - show mapping config, hide trap alarms
                mappingConfig.style.display = 'block';
                trapAlarmContainer.style.display = 'none';
                if (scheduleSub) scheduleSub.style.display = 'none';
                // Show protocol message based on selection
                showProtocolMessage();
            } else if (controlRadio6 && controlRadio6.checked) {
                // Trap Receiver selected - show trap alarms, hide mapping config
                mappingConfig.style.display = 'none';
                trapAlarmContainer.style.display = 'block';
                if (scheduleSub) scheduleSub.style.display = 'none';
            } else if (controlRadio9 && controlRadio9.checked) {
                // Schedule Control selected
                mappingConfig.style.display = 'none';
                trapAlarmContainer.style.display = 'none';
                if (scheduleSub) scheduleSub.style.display = 'block';
            } else {
                // Any other selection (including method 8) - hide both
                mappingConfig.style.display = 'none';
                trapAlarmContainer.style.display = 'none';
                if (scheduleSub) scheduleSub.style.display = 'none';
            }
            
            // Show the appropriate help message
            showMessageForSelected();
        }
        
        // Add event listeners to all radio buttons (including method 8 and 9)
        const allRadios = [controlRadio0, controlRadio1, controlRadio2, controlRadio3, controlRadio4, controlRadio5, controlRadio6, controlRadio7, controlRadio8, controlRadio9];
        allRadios.forEach(radio => {
            if (radio) {
                radio.addEventListener('change', updateVisibility);
            }
        });
        
        // Add event listener to protocol select dropdown
        if (protocolSelect) {
            protocolSelect.addEventListener('change', showProtocolMessage);
        }
        
        // Initialize visibility on page load
        updateVisibility();
        
        // SNMP Trap On section visibility
        const enableTrapOnCheckbox = document.getElementById('enable_trap_trigge_on');
        const snmpTrapOnDiv = document.getElementById('snmp_trap_alarm_on');
        
        function updateTrapOnVisibility() {
            if (enableTrapOnCheckbox && enableTrapOnCheckbox.checked) {
                snmpTrapOnDiv.style.display = 'block';
            } else {
                snmpTrapOnDiv.style.display = 'none';
            }
        }
        
        if (enableTrapOnCheckbox) {
            enableTrapOnCheckbox.addEventListener('change', updateTrapOnVisibility);
            updateTrapOnVisibility();
        }
        
        // SNMP Trap Off section visibility
        const enableTrapOffCheckbox = document.getElementById('enable_trap_trigge_off');
        const snmpTrapOffDiv = document.getElementById('snmp_trap_alarm_off');
        
        function updateTrapOffVisibility() {
            if (enableTrapOffCheckbox && enableTrapOffCheckbox.checked) {
                snmpTrapOffDiv.style.display = 'block';
            } else {
                snmpTrapOffDiv.style.display = 'none';
            }
        }
        
        if (enableTrapOffCheckbox) {
            enableTrapOffCheckbox.addEventListener('change', updateTrapOffVisibility);
            updateTrapOffVisibility();
        }
        
        // SNMP Version select for ON section
        const snmpVersionOn = document.getElementById('snmp_version_select_on');
        const snmpv1On = document.getElementById('snmpv1_on');
        const snmpv2On = document.getElementById('snmpv2_on');
        
        function updateSnmpOnVersion() {
            if (snmpVersionOn && snmpv1On && snmpv2On) {
                if (snmpVersionOn.value === '0') {
                    snmpv1On.style.display = 'block';
                    snmpv2On.style.display = 'none';
                } else {
                    snmpv1On.style.display = 'none';
                    snmpv2On.style.display = 'block';
                }
            }
        }
        
        if (snmpVersionOn) {
            snmpVersionOn.addEventListener('change', updateSnmpOnVersion);
            updateSnmpOnVersion();
        }
        
        // SNMP Version select for OFF section
        const snmpVersionOff = document.getElementById('snmp_version_select_off');
        const snmpv1Off = document.getElementById('snmpv1_off');
        const snmpv2Off = document.getElementById('snmpv2_off');
        
        function updateSnmpOffVersion() {
            if (snmpVersionOff && snmpv1Off && snmpv2Off) {
                if (snmpVersionOff.value === '0') {
                    snmpv1Off.style.display = 'block';
                    snmpv2Off.style.display = 'none';
                } else {
                    snmpv1Off.style.display = 'none';
                    snmpv2Off.style.display = 'block';
                }
            }
        }
        
        if (snmpVersionOff) {
            snmpVersionOff.addEventListener('change', updateSnmpOffVersion);
            updateSnmpOffVersion();
        }
        
        // ------------------------------------------------------------------
        // Schedule Management (Relay: values are 0 = OFF, 1 = ON)
        // ------------------------------------------------------------------
        const MAX_SCHEDULES = 30;

        function validateScheduleValue(value) {
            return value === 0 || value === 1 || value === '0' || value === '1';
        }

        function updateScheduleCounter() {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return;

            const count     = container.querySelectorAll('.schedule-item').length;
            const remaining = MAX_SCHEDULES - count;
            const counter   = document.getElementById('scheduleCounter');
            const addBtn    = document.getElementById('addScheduleItemBtn');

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
                addBtn.title    = remaining <= 0 ? `Maximum ${MAX_SCHEDULES} schedules reached` : `Add schedule (${remaining} remaining)`;
            }
        }

        function addScheduleItem(time, value, days) {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return;

            if (container.querySelectorAll('.schedule-item').length >= MAX_SCHEDULES) {
                alert(`Maximum ${MAX_SCHEDULES} schedules allowed.`);
                return;
            }

            const emptyMsg = container.querySelector('.text-muted.text-center');
            if (emptyMsg) emptyMsg.remove();

            // Minute options
            let minuteOptions = '';
            const selectedMinute = parseInt((time || '08:00').split(':')[1]) || 0;
            for (let m = 0; m < 60; m++) {
                const mm = String(m).padStart(2, '0');
                minuteOptions += `<option value="${m}" ${m === selectedMinute ? 'selected' : ''}>${mm}</option>`;
            }

            const div = document.createElement('div');
            div.className = 'schedule-item';
            div.innerHTML = `
                <div class="schedule-time-container">
                    <input type="time" value="${time || '08:00'}" class="form-control form-control-sm schedule-time" style="${days === 'hourly' ? 'display:none;' : 'display:inline-block;'}">
                    <div style="${days === 'hourly' ? 'display:inline-flex;' : 'display:none;'} align-items:center; gap:6px;">
                        <span style="font-size:12px; color:#495057;">Minute:</span>
                        <select class="form-control form-control-sm schedule-minute-select">
                            ${minuteOptions}
                        </select>
                        <span style="font-size:12px; color:#6c757d;">State:</span>
                    </div>
                </div>
                <select class="form-control form-control-sm schedule-value">
                    <option value="0" ${value == 0 ? 'selected' : ''}>OFF (0)</option>
                    <option value="1" ${value == 1 ? 'selected' : ''}>ON (1)</option>
                </select>
                <select class="form-control form-control-sm schedule-days">
                    <option value="daily"    ${days === 'daily'    ? 'selected' : ''}>Daily</option>
                    <option value="weekdays" ${days === 'weekdays' ? 'selected' : ''}>Weekdays</option>
                    <option value="weekends" ${days === 'weekends' ? 'selected' : ''}>Weekends</option>
                    <option value="hourly"   ${days === 'hourly'   ? 'selected' : ''}>Repeat Hourly</option>
                </select>
                <button type="button" class="btn btn-danger btn-xs remove-schedule-item">
                    <i class="fas fa-trash"></i>
                </button>
            `;

            // Insert BEFORE the "Add Schedule" button so it always stays at the bottom
            const addBtn = document.getElementById('addScheduleItemBtn');
            if (addBtn && addBtn.parentNode === container) {
                container.insertBefore(div, addBtn);
            } else {
                container.appendChild(div);
            }

            // Toggle hourly/time UI
            const daysSelect     = div.querySelector('.schedule-days');
            const timeInput      = div.querySelector('.schedule-time');
            const minuteContainer= div.querySelector('.schedule-time-container > div');
            const minuteSelect   = div.querySelector('.schedule-minute-select');

            daysSelect.addEventListener('change', function () {
                if (this.value === 'hourly') {
                    timeInput.style.display       = 'none';
                    minuteContainer.style.display = 'inline-flex';
                    if (!minuteSelect.value) minuteSelect.value = 0;
                } else {
                    timeInput.style.display       = 'inline-block';
                    minuteContainer.style.display = 'none';
                    if (!timeInput.value) timeInput.value = '08:00';
                }
            });

            div.querySelector('.remove-schedule-item').addEventListener('click', function () {
                div.remove();
                updateScheduleCounter();
            });

            updateScheduleCounter();
        }

        // Add button
        document.getElementById('addScheduleItemBtn')?.addEventListener('click', function () {
            addScheduleItem('08:00', 0, 'daily');
        });

        // Remove existing items
        document.querySelectorAll('.remove-schedule-item').forEach(btn => {
            btn.addEventListener('click', function () {
                this.closest('.schedule-item').remove();
                updateScheduleCounter();
            });
        });

        // Toggle existing hourly items
        document.querySelectorAll('.schedule-item').forEach(item => {
            const daysSelect      = item.querySelector('.schedule-days');
            const timeInput       = item.querySelector('.schedule-time');
            const minuteContainer = item.querySelector('.schedule-time-container > div');
            const minuteSelect    = item.querySelector('.schedule-minute-select');

            if (daysSelect && timeInput && minuteContainer) {
                if (daysSelect.value === 'hourly') {
                    timeInput.style.display       = 'none';
                    minuteContainer.style.display = 'inline-flex';
                } else {
                    timeInput.style.display       = 'inline-block';
                    minuteContainer.style.display = 'none';
                }

                daysSelect.addEventListener('change', function () {
                    if (this.value === 'hourly') {
                        timeInput.style.display       = 'none';
                        minuteContainer.style.display = 'inline-flex';
                        if (!minuteSelect.value) minuteSelect.value = 0;
                    } else {
                        timeInput.style.display       = 'inline-block';
                        minuteContainer.style.display = 'none';
                        if (!timeInput.value) timeInput.value = '08:00';
                    }
                });
            }
        });

        updateScheduleCounter();

        // Collect schedule data into a hidden input on submit
        function collectScheduleData() {
            const container = document.getElementById('scheduleValuesContainer');
            if (!container) return [];

            const schedules = [];
            container.querySelectorAll('.schedule-item').forEach(item => {
                const days  = item.querySelector('.schedule-days').value;
                const value = parseInt(item.querySelector('.schedule-value').value, 10) || 0;
                let time;

                if (days === 'hourly') {
                    const minuteSelect = item.querySelector('.schedule-minute-select');
                    const minute       = minuteSelect ? minuteSelect.value : '0';
                    time = '00:' + String(minute).padStart(2, '0');
                } else {
                    const timeInput = item.querySelector('.schedule-time');
                    time = timeInput ? timeInput.value : '08:00';
                }

                schedules.push({ time, value, days });
            });
            return schedules;
        }

        const relayForm = document.querySelector('form');
        if (relayForm) {
            relayForm.addEventListener('submit', function (e) {
                // Validate all schedule values (must be 0 or 1)
                const container = document.getElementById('scheduleValuesContainer');
                if (container) {
                    const items = container.querySelectorAll('.schedule-item');
                    let valid = true;

                    items.forEach(item => {
                        const v = parseInt(item.querySelector('.schedule-value').value, 10);
                        if (v !== 0 && v !== 1) {
                            valid = false;
                            alert('Schedule state must be either 0 (OFF) or 1 (ON).');
                            item.querySelector('.schedule-value').focus();
                        }
                    });

                    // Validate fallback
                    const fallback = document.getElementById('schedule_fallback');
                    if (fallback) {
                        const fv = parseInt(fallback.value, 10);
                        if (fv !== 0 && fv !== 1) {
                            valid = false;
                            alert('Fallback state must be either 0 (OFF) or 1 (ON).');
                            fallback.focus();
                        }
                    }

                    if (!valid) {
                        e.preventDefault();
                        return;
                    }

                    const schedules = collectScheduleData();
                    const hiddenInput = document.createElement('input');
                    hiddenInput.type  = 'hidden';
                    hiddenInput.name  = 'schedule_values';
                    hiddenInput.value = JSON.stringify(schedules);
                    this.appendChild(hiddenInput);
                }
            });
        }
    </script>
    
<?php 
$stmt->close();
$stmt2->close();
$stmt3->close();
$con->close(); 
?>

<?php require '_assets/includes/foot-include.php'; ?>