<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),  // true if HTTPS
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

if ($_SESSION['id'] == 2) { // user is the guest and can only view the overview page
	header('Location: overview.php');
	exit();
}

// Database connection
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fetch analog_output data
$sql = "SELECT * FROM analog_output WHERE id = 4;";
$result = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($result);

// Initialize variables with proper sanitization
$name               = htmlspecialchars($row['name'] ?? '');
$note               = htmlspecialchars($row['note'] ?? '');
$source             = $row['source'] ?? 0;
$map_input          = $row['map_input'] ?? 1;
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
$threshold_start    = $row['threshold_start'] ?? '';
$threshold_end      = $row['threshold_end'] ?? '';
$cali_min           = isset($row['cali_min']) ? '0x' . strtoupper(dechex((int)$row['cali_min'])) : '';
$cali_max           = isset($row['cali_max']) ? '0x' . strtoupper(dechex((int)$row['cali_max'])) : '';

// Checkbox states
$checked_map           = ($source == 0) ? 'checked="checked"' : '';
$checked_constant      = ($source == 1) ? 'checked="checked"' : '';
$checked_others        = ($source == 2) ? 'checked="checked"' : '';
$checked_adjust_offset = ($offset_check == 1) ? 'checked="checked"' : '';
$checked_adjust_gain   = ($gain_check == 1) ? 'checked="checked"' : '';
$checked_email         = ($email == 1) ? 'checked="checked"' : '';
$checked_trap          = ($trap == 1) ? 'checked="checked"' : '';
$checked_retain        = ($retain == 1) ? 'checked="checked"' : '';
$checked_cali          = ($calibration == 1) ? 'checked="checked"' : '';
$checked_cali_set      = ($cali_set == 1) ? 'checked="checked"' : '';

// Device type specific settings
$device_result = mysqli_query($con, "SELECT device_type FROM device LIMIT 1;");
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'] ?? 0;

// Trap settings
$trap_result = mysqli_query($con, "SELECT * FROM trap_analog_output WHERE id = 4;");
$trap_row = mysqli_fetch_assoc($trap_result);
$trap_receiver  = $trap_row['enable'] ?? 0;
$version        = $trap_row['version'] ?? '';
$enterprise_oid = $trap_row['enterprise_oid'] ?? '';
$agent_address  = $trap_row['agent_address'] ?? '';
$trap_oid       = $trap_row['trap_oid'] ?? '';
$source_ip      = $trap_row['source_ip'] ?? '';
$generic_trap_t = $trap_row['generic_trap_t'] ?? '';
$specific       = $trap_row['specific_trap_num'];

$checked_trap_receiver = ($trap_receiver == 1) ? 'checked="checked"' : '';

// Context-specific labels
if ($device_type == 0) {
    $alert_message      = "when current exceeds warning threshold (e.g., > 20mA or < 4mA)";
    $min_value_text     = "Measured hexadecimal value for 4mA output signal";
    $max_value_text     = "Measured hexadecimal value for 20mA output signal";
    $button_record_low  = "Record 4mA Value";
    $button_record_high = "Record 20mA Value";
    $comment            = "4mA and 20mA";
    $unit               = "mA";
} elseif ($device_type == 1) {
    $alert_message      = "when voltage exceeds warning threshold (e.g., > 10V or < 5V)";
    $min_value_text     = "Measured hexadecimal value for 0VDC output signal";
    $max_value_text     = "Measured hexadecimal value for 10VDC output signal";
    $button_record_low  = "Record 0VDC Value";
    $button_record_high = "Record 10VDC Value";
    $comment            = "0VDC and 10VDC";
    $unit               = "Voltage";
} else {
    $alert_message      = "when output exceeds warning threshold";
    $min_value_text     = "Min value";
    $max_value_text     = "Max value";
    $unit               = "";
}

$real_value_text = "Live output signal measurement (hexadecimal value)";
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>Analog Output 4</title>
    <style>
    .small-font * {
        font-size: 12px !important;
    }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Analog Output 4 Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=configuration.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <!-- Error and Success Messages -->
            <div id="error_message" class="error_message">
                <p><?php echo $_SESSION['error_message'] ?? ''; ?></p>
            </div>
            <div id="success_message" class="success_message">
                <p><?php 
                    echo $_SESSION['success_message'] ?? '';
                    unset($_SESSION['success_message']);
                ?></p>
            </div>
            
            <!-- Main Form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-analog-output-4.php" method="post">
                        <!-- Name and Description -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="name" name="name" maxlength="78" value="<?php echo $name; ?>">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Description:</label>
                            <div class="col-sm-10">
                                <textarea maxlength="280" class="form-control" id="description" name="description" rows="3"><?php echo $note; ?></textarea>
                            </div>
                        </div>
                        <hr>
                        
                        <!-- Source Selection -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Source:</label>
                            </div>
                            <div class="col-sm-10">
                                <!-- Map Input Option -->
                                <div class="form-check mb-2">
                                    <div class="d-flex align-items-center" style="column-gap: 10px;">
                                        <input id="control_radio_map" class="form-check-input mt-0" type="radio" name="source_radio" value="0" <?php echo $checked_map; ?>>
                                        <label class="form-check-label mb-0">Mapping to the Analog Input:</label>
                                        <select id="input_select_radio" name="map_input" class="form-control form-control-sm" style="width: auto; min-width: 150px;">
                                            <?php for ($i = 1; $i <= 4; $i++): ?>
                                                <option value="<?php echo $i; ?>" <?php echo $map_input == $i ? 'selected' : ''; ?>>Analog Input <?php echo $i; ?></option>
                                            <?php endfor; ?>
                                        </select>
                                    </div>
                                </div>
                        
                                <!-- Constant Output Option -->
                                <div class="form-check mb-2">
                                    <div class="d-flex align-items-center" style="column-gap: 10px;">
                                        <input id="control_radio_fix" class="form-check-input mt-0" type="radio" name="source_radio" value="1" <?php echo $checked_constant; ?>>
                                        <label class="form-check-label mb-0">Constant Output:</label>
                                        <div class="input-group input-group-sm" style="width: auto;">
                                            <input id="constant_output" name="constant_output" type="number" step="0.01" min="0" class="form-control" style="width: 80px;" value="<?php echo htmlspecialchars($constant_output); ?>">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
                                        </div>
                                    </div>
                                </div>
                                
                                <!-- Others Output Option -->
                                <div class="form-check mb-2">
                                    <div class="d-flex align-items-center" style="column-gap: 10px;">
                                        <input id="control_radio_fix" class="form-check-input mt-0" type="radio" name="source_radio" value="2" <?php echo $checked_others; ?>>
                                        <label class="form-check-label mb-0">Others: HTTP(s) API/MQTT/Modbus/Trap Receiver/DNP/Calibration(Set)</label>
                                    </div>
                                </div>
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
                                    <input id="adjust_offset_checkbox" class="form-check-input" type="checkbox" name="offset_check" <?php echo $checked_adjust_offset; ?>>
                                    <label class="form-check-label" style="display: inline-flex; align-items: center; gap: 8px;">
                                        Offset Adjustment:
                                        <div class="input-group input-group-sm" style="width: auto;">
                                            <input id="adjust_offset_text" name="adjust_offset" type="number" step="0.01" class="form-control" style="width: 80px;" value="<?php echo htmlspecialchars($offset_adj); ?>">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
                                        </div>
                                    </label>
                                </div>
                                <div class="form-check mb-2">
                                    <input id="adjust_gain_checkbox" class="form-check-input" type="checkbox" name="gain_check" <?php echo $checked_adjust_gain; ?>>
                                    <label class="form-check-label" style="display: inline-flex; align-items: center; gap: 8px;">
                                        Gain Adjustment:
                                        <input id="adjust_gain_text" name="adjust_gain" type="number" step="0.01" min="0" class="form-control form-control-sm" style="width: 80px;" value="<?php echo htmlspecialchars($gain_adj); ?>">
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
                                    <input class="form-check-input" type="checkbox" name="calibration" <?php echo $checked_cali; ?>>
                                    <label class="form-check-label">Enable Calibration</label>
                                </div>
                            </div>
                        </div> 

                        <!-- Calibration Section -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="calibration" name="cali_set" <?php echo $checked_cali_set; ?>>
                                    <label class="form-check-label">Set Calibration</label>
                                </div>
                            </div>
                        </div>                               

                        <div id="calibration-section" style="display: <?php echo $cali_set ? 'block' : 'none'; ?>;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 alert alert-warning alert-dismissible" style="max-width: 800px;">
Enter a hexadecimal or decimal value, then click the Refresh Output button. Once the device generates the desired analog output (e.g., <?php echo $comment ?>), click corresponding record button to record the value as a calibration point.
When you are done setting calibration, uncheck Set Calibration and check Calibration to enable the calibrated output.
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div>
                            </div>
                            
                            <!-- Calibration Value Input -->
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center" style="gap: 8px;">
                                    <label class="mb-0 mr-2 small-font">Enter Calibration Value (e.g., 0x1234 or 4660):</label>
                                    <input type="text" id="inputNumber" class="form-control" style="width: 150px;" placeholder="Enter hex/decimal value">
                                    <button id="outputToChipBtn" type="button" class="btn btn-sm btn-outline-success">Refresh Output</button>
                                </div>
                            </div>
                            
                            <!-- Calibration Buttons -->
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center" style="gap: 8px;">
                                    <button id="recordLowBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_low">
                                        <?php echo $button_record_low; ?>
                                    </button>
                                    <button id="recordHighBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_high">
                                        <?php echo $button_record_high; ?>
                                    </button>
                                </div>
                            </div>
                            
                            <!-- Min/Max Values -->
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <label class="mb-0 small-font"><?php echo $min_value_text; ?></label>
                                    <input type="text" class="form-control" id="minvalue" value="<?php echo $cali_min; ?>" style="width: 100px;" readonly>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <label class="mb-0 small-font"><?php echo $max_value_text; ?></label>
                                    <input type="text" class="form-control" id="maxvalue" value="<?php echo $cali_max; ?>" style="width: 100px;" readonly>
                                </div>
                            </div>
                        </div>   
                        <hr>
                        
                        <!-- Retain Settings -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2">
                                <label class="col-form-label">Retain:</label>
                            </div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="retain" name="retain" <?php echo $checked_retain; ?>>
                                    <label class="form-check-label">Keep Last Value if Analog Input Lost</label>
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
                                    <input class="form-check-input" type="checkbox" id="email" name="email" <?php echo $checked_email; ?>>
                                    <label class="form-check-label">Send Email Alerts <?php echo $alert_message; ?></label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="trap" name="trap" <?php echo $checked_trap; ?>>
                                    <label class="form-check-label">Send Traps Alerts <?php echo $alert_message; ?></label>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Threshold Settings -->
                        <div id="threshold-section" style="display: <?php echo ($email || $trap) ? 'block' : 'none'; ?>;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 class="small-font">Warning Threshold Settings</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 small-font">Low Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" class="form-control" id="threshold_low" name="threshold_low" value="<?php echo htmlspecialchars($threshold_low); ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 small-font">High Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" class="form-control" id="threshold_high" name="threshold_high" value="<?php echo htmlspecialchars($threshold_high); ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 class="small-font">Warning Threshold Time Frame</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">Start Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_start" name="threshold_start" value="<?php echo htmlspecialchars(date('H:i', strtotime($row['threshold_start']))); ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">End Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_end" name="threshold_end" value="<?php echo htmlspecialchars(date('H:i', strtotime($row['threshold_end']))); ?>">
                                </div>
                            </div>
                        </div> 
                        <hr>
                        
                        <!-- Trap Receiver Settings -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"><label class="col-form-label">Trap Receiver:</label></div>
                            
                            <div class="col-sm-10">
                                <div class="form-check mb-2">
                                    <input class="form-check-input" type="checkbox" id="trap_receiver" name="trap_receiver" <?php echo $checked_trap_receiver; ?>>
                                    <label class="form-check-label">Enable Trap Receiver</label>
                                </div>    
                            
                                <!-- SNMP Trap Receiver Fields -->
                                <div id="snmp_trap_receiver" style="display: <?php echo $trap_receiver ? 'block' : 'none'; ?>;">
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">SNMP Version:</label>
                                        <div class="col-sm-10">
                                            <select class="form-control default_select" id="snmp_version_select" name="snmp_version_select">
                                                <option value="0" <?php echo $version == 0 ? 'selected' : ''; ?>>SNMPv1</option>
                                                <option value="1" <?php echo $version == 1 ? 'selected' : ''; ?>>SNMPv2c/SNMPv3</option>
                                            </select>
                                        </div>
                                    </div>
                                
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Source IP:</label>
                                        <div class="col-sm-10">
                                            <input type="text" class="form-control" name="source_ip" placeholder="Enter source IP address" value="<?php echo htmlspecialchars($source_ip); ?>">
                                        </div>
                                    </div>
                                
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                        <div class="col-sm-10">
                                            <select class="form-control default_select" name="trap_type_select">
                                                <option value="0" <?php echo $generic_trap_t == 0 ? 'selected' : ''; ?>>Cold Start</option>
                                                <option value="1" <?php echo $generic_trap_t == 1 ? 'selected' : ''; ?>>Warm Start</option>
                                                <option value="2" <?php echo $generic_trap_t == 2 ? 'selected' : ''; ?>>Link Down</option>
                                                <option value="3" <?php echo $generic_trap_t == 3 ? 'selected' : ''; ?>>Link Up</option>
                                                <option value="4" <?php echo $generic_trap_t == 4 ? 'selected' : ''; ?>>Authentication Failure</option>
                                                <option value="5" <?php echo $generic_trap_t == 5 ? 'selected' : ''; ?>>EGP Neighbor Loss</option>
                                                <option value="6" <?php echo $generic_trap_t == 6 ? 'selected' : ''; ?>>Enterprise Specific</option>
                                            </select>
                                        </div>
                                    </div>
                                
                                    <div id= "snmpv1" style="display: none;"> 
                                        <div class="form-group row">
		                                    <label class="col-sm-2 col-form-label">Specific:</label>
		                                    <div class="col-sm-10">
		                                        <input type="text" class="form-control" name="specific" placeholder="Enter Specific Value" value="<?php echo $specific; ?>">
		                                    </div>
		                                </div>
                                        
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Enterprise OID:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="enterprise_oid_v1" placeholder="Enter Enterprise OID" value="<?php echo htmlspecialchars($enterprise_oid); ?>">
                                            </div>
                                        </div>
                                
                                        <div class="form-group row">
                                            <label class="col-sm-2 col-form-label">Agent Address:</label>
                                            <div class="col-sm-10">
                                                <input type="text" class="form-control" name="agent_address" placeholder="Enter Agent Address" value="<?php echo htmlspecialchars($agent_address); ?>">
                                            </div>
                                        </div>
                                    </div>
                                    
                                    <div id= "snmpv2" style="display: none;"> 
                                        <div class="form-group row">
		                                    <label class="col-sm-2 col-form-label">Special OID:</label>
		                                    <div class="col-sm-10">
		                                        <input type="text" class="form-control" name="enterprise_oid_v2" placeholder="Enter Special OID" value="<?php echo $enterprise_oid; ?>">
		                                    </div>
		                                </div>
                                    </div>  <!-- end of snmpv2_on -->
                                
                                    <!-- SNMPv2c/SNMPv3 -->
                                    <div class="form-group row">
                                        <label class="col-sm-2 col-form-label">Variable Binding OID:</label>
                                        <div class="col-sm-10">
                                            <input type="text" class="form-control" name="trap_oid" placeholder="Enter Variable Binding OID" value="<?php echo htmlspecialchars($trap_oid); ?>">
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>

                        <!-- Submit Button -->
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                    </form>
                </div>
            </div>
        </div>
    </div>

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>

<script>
// Shared JavaScript for analog output configuration pages
function initializeAnalogOutputConfig() {
    // Source Radio Button Toggle
    const radioMap = document.getElementById('control_radio_map');
    const radioFix = document.getElementById('control_radio_fix');
    const inputSelect = document.getElementById('input_select_radio');
    const constantInput = document.getElementById('constant_output');
    
    function updateInputs() {
        if (inputSelect && constantInput) {
            inputSelect.disabled = !radioMap.checked;
            constantInput.disabled = !radioFix.checked;
        }
    }
    
    if (radioMap) radioMap.addEventListener('change', updateInputs);
    if (radioFix) radioFix.addEventListener('change', updateInputs);
    updateInputs();
    
    // Offset/Gain Checkbox Toggle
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
    
    // Threshold Section Toggle
    function toggleThresholdSection() {
        const email = document.getElementById('email');
        const trap = document.getElementById('trap');
        const thresholdSection = document.getElementById('threshold-section');
        const calibration = document.getElementById('calibration');
        const calibrationSection = document.getElementById('calibration-section');
        
        if (email && trap && thresholdSection) {
            thresholdSection.style.display = (email.checked || trap.checked) ? 'block' : 'none';
        }
        
        if (calibration && calibrationSection) {
            calibrationSection.style.display = calibration.checked ? 'block' : 'none';
        }
    }
    
    const emailCheckbox = document.getElementById('email');
    const trapCheckbox = document.getElementById('trap');
    const calibrationCheckbox = document.getElementById('calibration');
    
    if (emailCheckbox) emailCheckbox.addEventListener('change', toggleThresholdSection);
    if (trapCheckbox) trapCheckbox.addEventListener('change', toggleThresholdSection);
    if (calibrationCheckbox) calibrationCheckbox.addEventListener('change', toggleThresholdSection);
    
    toggleThresholdSection();
    
    // SNMP Trap Receiver Toggle
    const enableTrapReceiver = document.getElementById('trap_receiver');
    const snmpTrapReceiver = document.getElementById('snmp_trap_receiver');
    const snmpVersionSelect = document.getElementById('snmp_version_select');
    const snmpv1 = document.getElementById('snmpv1');
    const snmpv2 = document.getElementById('snmpv2');
    const trapTypeSelect = document.querySelector('select[name="trap_type_select"]');
    
    function toggleSNMPTrapReceiver() {
        if (snmpTrapReceiver && enableTrapReceiver) {
            snmpTrapReceiver.style.display = enableTrapReceiver.checked ? 'block' : 'none';
            showSelectedSNMPVersion();
        }
    }
    
    function updateSpecificVisibility() {
        if (!snmpv1 || !trapTypeSelect) return;
        
        const specificInput = document.querySelector('input[name="specific"]');
        const specificRow = specificInput ? specificInput.closest('.form-group.row') : null;
        
        if (specificRow) {
            const selectedTrapType = trapTypeSelect.value;
            if (selectedTrapType === '6') {
                specificRow.style.display = 'flex';
            } else {
                specificRow.style.display = 'none';
            }
        }
    }
    
    function showSelectedSNMPVersion() {
        if (!snmpv1 || !snmpv2 || !snmpVersionSelect || !trapTypeSelect) return;
        
        const selectedVersion = snmpVersionSelect.value;
        const selectedTrapType = trapTypeSelect.value;
        
        // Hide both sections first
        snmpv1.style.display = 'none';
        snmpv2.style.display = 'none';
        
        if (selectedVersion === '0') {
            // SNMPv1 - show snmpv1 section
            snmpv1.style.display = 'block';
            // For SNMPv1, show specific field only when trap type is Enterprise Specific (6)
            updateSpecificVisibility();
            
            // CRITICAL FIX: Always hide snmpv2 section for SNMPv1, regardless of trap type
            snmpv2.style.display = 'none';
        } else {
            // SNMPv2c/v3 - show snmpv2 section only when trap type is Enterprise Specific (6)
            if (selectedTrapType === '6') {
                snmpv2.style.display = 'block';
            }
            // For SNMPv2, hide the snmpv1 section
            snmpv1.style.display = 'none';
        }
    }
    
    if (enableTrapReceiver) enableTrapReceiver.addEventListener('change', toggleSNMPTrapReceiver);
    if (snmpVersionSelect) snmpVersionSelect.addEventListener('change', showSelectedSNMPVersion);
    if (trapTypeSelect) {
        trapTypeSelect.addEventListener('change', showSelectedSNMPVersion);
        trapTypeSelect.addEventListener('change', updateSpecificVisibility);
    }
    
    toggleSNMPTrapReceiver();
    
    // Calibration Value Submission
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
                body: `id=1&value=${encodeURIComponent(calibrationValue)}`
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
    
    // Record Calibration Values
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
        formData.append('id', 4);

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
    
    // Calibration Set Checkbox
    const caliSetCheckbox = document.getElementById("calibration");
    if (caliSetCheckbox) {
        caliSetCheckbox.addEventListener("change", function() {
            const caliSetValue = this.checked ? 1 : 0;

            fetch("update_cali_set.php", {
                method: "POST",
                headers: {
                    "Content-Type": "application/x-www-form-urlencoded"
                },
                body: `id=4&cali_set=${caliSetValue}`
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
}

// Initialize when DOM is loaded
document.addEventListener('DOMContentLoaded', initializeAnalogOutputConfig);
</script>