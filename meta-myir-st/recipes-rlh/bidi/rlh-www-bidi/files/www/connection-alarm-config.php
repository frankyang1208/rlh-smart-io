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

if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current configuration
$query = "SELECT * FROM system_alarm_config WHERE id = 1";
$result = mysqli_query($con, $query);
$config = mysqli_fetch_assoc($result);

if (!$config) {
    // Insert default if not exists
    mysqli_query($con, "INSERT INTO system_alarm_config (id, enable_alarm, monitor_tcp, monitor_mqtt, monitor_dds, monitor_opcua) VALUES (1, 0, 1, 1, 1, 1)");
    $config = ['enable_alarm' => 0, 'monitor_tcp' => 1, 'monitor_mqtt' => 1, 'monitor_dds' => 1, 'monitor_opcua' => 1, 
                'email_notifications' => 0, 'snmp_trap_notifications' => 0, 'alarm_cooldown_minutes' => 5];
}

// Get current alarm status
$status_query = "SELECT * FROM system_alarm_status WHERE id = 1";
$status_result = mysqli_query($con, $status_query);
$status = mysqli_fetch_assoc($status_result);

$enable_alarm = $config['enable_alarm'] ?? 0;
$monitor_tcp = $config['monitor_tcp'] ?? 1;
$monitor_mqtt = $config['monitor_mqtt'] ?? 1;
$monitor_dds = $config['monitor_dds'] ?? 1;
$monitor_opcua = $config['monitor_opcua'] ?? 1;
$email_notifications = $config['email_notifications'] ?? 0;
// $snmp_notifications = $config['snmp_trap_notifications'] ?? 0;
// $alarm_cooldown = $config['alarm_cooldown_minutes'] ?? 5;

$alarm_active = $status['alarm_active'] ?? 0;
$triggered_protocols = $status['triggered_protocols'] ?? '';
$last_trigger = $status['last_trigger_time'] ?? 'Never';

$checked_alarm = $enable_alarm ? 'checked="checked"' : '';
$checked_tcp = $monitor_tcp ? 'checked="checked"' : '';
$checked_mqtt = $monitor_mqtt ? 'checked="checked"' : '';
$checked_dds = $monitor_dds ? 'checked="checked"' : '';
$checked_opcua = $monitor_opcua ? 'checked="checked"' : '';
$checked_email = $email_notifications ? 'checked="checked"' : '';
// $checked_snmp = $snmp_notifications ? 'checked="checked"' : '';

require '_assets/includes/head-include.php'; 
?>

<title>Connection Alarm Configuration</title>
<style>
    .status-badge {
        display: inline-block;
        padding: 0.5rem 1rem;
        border-radius: 0.25rem;
        font-weight: bold;
    }
    .status-active {
        background-color: #dc3545;
        color: white;
    }
    .status-inactive {
        background-color: #28a745;
        color: white;
    }
    .status-disabled-badge {
        background-color: #e9ecef;
        color: #495057;
        border: 1px solid #dee2e6;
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
    .small-help {
        font-size: 0.75rem;
        color: #6c757d;
        margin-top: 0.25rem;
    }
    /* Compact Status Styles */
    .compact-status {
        border-radius: 6px;
        background-color: #f8f9fa;
        transition: all 0.2s ease;
        height: 100%;
    }
    .compact-status i {
        margin-right: 4px;
    }
    .status-connected {
        background-color: #d4edda;
        border: 1px solid #c3e6cb;
    }
    .status-disconnected {
        background-color: #f8d7da;
        border: 1px solid #f5c6cb;
    }
    .status-error {
        background-color: #fff3cd;
        border: 1px solid #ffeeba;
    }
    .status-disabled {
        background-color: #e9ecef;
        border: 1px solid #dee2e6;
        opacity: 0.65;
    }
    /* Compact Bit Visualization */
    #tcp_bits, #mqtt_bits, #dds_bits {
        display: flex;
        flex-wrap: wrap;
        gap: 4px;
        margin-top: 8px;
    }
    .bit {
        display: inline-flex;
        align-items: center;
        justify-content: center;
        min-width: 28px;
        height: 28px;
        border-radius: 4px;
        font-size: 11px;
        font-weight: bold;
        padding: 0 6px;
    }
    .bit-connected {
        background-color: #28a745;
        color: white;
    }
    .bit-disconnected {
        background-color: #dc3545;
        color: white;
    }
    .bit-not-configured {
        background-color: #e9ecef;
        color: #adb5bd;
        border: 1px dashed #dee2e6;
    }
    .bit-disabled {
        background-color: #f8f9fa;
        color: #ced4da;
        border: 1px solid #dee2e6;
        opacity: 0.5;
    }
    .channel-section {
        margin-bottom: 12px;
    }
    .channel-section-title {
        font-size: 0.75rem;
        font-weight: 600;
        color: #6c757d;
        margin-bottom: 6px;
        text-transform: uppercase;
        letter-spacing: 0.5px;
    }
    .channel-section-title.disabled {
        color: #adb5bd;
    }
    .channel-bits {
        display: flex;
        flex-wrap: wrap;
        gap: 4px;
    }
    .monitor-badge {
        font-size: 0.7rem;
        padding: 2px 6px;
        border-radius: 3px;
        margin-left: 8px;
    }
    .badge-monitored {
        background-color: #17a2b8;
        color: white;
    }
    .badge-not-monitored {
        background-color: #6c757d;
        color: white;
    }
    .disabled-text {
        color: #adb5bd;
    }
</style>
</head>
<body class="bg-light">

<?php require '_assets/includes/topnav-include.php'; ?>

<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    
    <div class="content p-4">
        <h2 class="mb-4">Connection Alarm Configuration
        <!-- Help link to manual -->
            <a href="manual.php?page=connection-alarm.html" class="btn btn-sm btn-outline-info ml-2">
                <i class="fas fa-question-circle"></i> Help
            </a>
        </h2>
        
        <!-- Current Alarm Status Card -->
        <div class="card mb-4">
            <div class="card-header bg-white font-weight-bold">
                Current Alarm Status
            </div>
            
            <div class="card-body">
                <div class="row">
                    <div class="col-md-6">
                        <?php if (!$enable_alarm): ?>
                            <div id="alarmStatusBadge" class="status-badge status-disabled-badge">
                                <i class="fas fa-bell-slash"></i> Alarm Disabled
                            </div>
                        <?php else: ?>
                            <div id="alarmStatusBadge" class="status-badge status-inactive">
                                <i class="fas fa-check-circle"></i> Loading...
                            </div>
                        <?php endif; ?>
                    </div>
                    <div class="col-md-6">
                        <div id="alarmDetails">
                            <?php if (!$enable_alarm): ?>
                                <div class="small text-muted">
                                    Enable <em>Connection Failure Alarm</em> below to activate monitoring.
                                </div>
                            <?php else: ?>
                                <div class="small text-muted">Loading alarm status...</div>
                            <?php endif; ?>
                        </div>
                    </div>
                </div>
            </div>
        </div>
        
        <!-- Success/Error Messages -->
        <div id="error_message_relay" class="error_message">
            <p>
                <?php 
                    $error_message = $_SESSION['error_message'] ?? '';
                    echo $error_message;
                    unset($_SESSION['error_message']);
                ?>
            </p>
        </div>
        <div id="success_message_relay" class="success_message">
            <p>
                <?php 
                    $success_message = $_SESSION['success_message'] ?? '';
                    echo $success_message;
                    unset($_SESSION['success_message']);
                ?>
            </p>
        </div>
        
        <!-- Configuration Form -->
        <div class="card mb-4">
            <div class="card-body">
                <form action="_assets/admin/admin-connection-alarm.php" method="post">
                    
                    <!-- Master Enable -->
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_alarm" 
                                       name="enable_alarm" <?php echo $checked_alarm; ?>>
                                <label class="form-check-label">
                                    Enable Connection Failure Alarm
                                </label>
                                <div class="small-help">
                                    When enabled, the physical alarm will activate if any monitored protocol loses connection
                                </div>
                            </div>
                        </div>
                    </div>
                    
                    <hr>
                    
                    <!-- Protocols to Monitor -->
                    <div class="form-group row mb-0">
                        <div class="col-sm-2">
                            <label class="col-form-label">Monitor Protocols:</label>
                        </div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input monitor-checkbox" type="checkbox" id="monitor_tcp" 
                                       name="monitor_tcp" <?php echo $checked_tcp; ?> data-protocol="tcp">
                                <label class="form-check-label">
                                    TCP/TLS Tunnel
                                </label>
                                <div class="small-help">Monitor connection to paired input device</div>
                            </div>
                        </div>
                    </div>
                    
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input monitor-checkbox" type="checkbox" id="monitor_mqtt" 
                                       name="monitor_mqtt" <?php echo $checked_mqtt; ?> data-protocol="mqtt">
                                <label class="form-check-label">
                                    MQTT Communication
                                </label>
                                <div class="small-help">Monitor MQTT connection</div>
                            </div>
                        </div>
                    </div>
                    
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input monitor-checkbox" type="checkbox" id="monitor_dds" 
                                       name="monitor_dds" <?php echo $checked_dds; ?> data-protocol="dds">
                                <label class="form-check-label">
                                    DDS Communication
                                </label>
                                <div class="small-help">Monitor DDS participant communication</div>
                            </div>
                        </div>
                    </div>
                    
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input monitor-checkbox" type="checkbox" id="monitor_opcua" 
                                       name="monitor_opcua" <?php echo $checked_opcua; ?> data-protocol="opcua">
                                <label class="form-check-label">
                                    OPC UA Communication
                                </label>
                                <div class="small-help">Monitor OPCUA Client & Server communication</div>
                            </div>
                        </div>
                    </div>
                    
                    <hr>
                    
                    <!-- Notification Settings -->
                    <div class="form-group row mb-0">
                        <div class="col-sm-2">
                            <label class="col-form-label">Notifications:</label>
                        </div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="email_notifications" 
                                       name="email_notifications" <?php echo $checked_email; ?>>
                                <label class="form-check-label">
                                    Send Email Alerts
                                </label>
                            </div>
                        </div>
                    </div>
                    <!--
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="snmp_notifications" 
                                       name="snmp_notifications" <?php echo $checked_snmp; ?>>
                                <label class="form-check-label">
                                    Send SNMP Traps
                                </label>
                            </div>
                        </div>
                    </div>
                    -->
                    <hr>
                    
                    <!-- Advanced Settings -->
                    <!---
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Alarm Cooldown:</label>
                        <div class="col-sm-10">
                            <div class="input-group">
                                <input type="number" class="form-control" name="alarm_cooldown" 
                                       value="<?php echo $alarm_cooldown; ?>" min="1" max="60">
                                <div class="input-group-append">
                                    <span class="input-group-text">minutes</span>
                                </div>
                            </div>
                            <div class="small-help">Minimum time between alarm triggers (prevents notification flooding)</div>
                        </div>
                    </div>
                    -->
                    <!-- Info Message -->
                    <div class="info-message">
                        <i class="fas fa-info-circle"></i>
                        <strong>How It Works:</strong>
                        <ul class="mt-2 mb-0">
                            <li>The physical alarm activates when ANY monitored protocol loses connection</li>
                            <li>The alarm automatically clears when ALL monitored connections are restored</li>
                            <li>Email notifications are sent only when the alarm state changes</li>
                            <!--
                            <li>Cooldown period prevents repeated notifications during flapping connections</li>
                            -->
                        </ul>
                    </div>
                    
                    <div class="card-footer bg-white">
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">
                            Save
                        </button>
                    </div>
                </form>
            </div>
        </div>
        
        <!-- Protocol Connection Status with Bitmask per Protocol - Enhanced Version showing Outputs & Inputs -->
        <div class="card">
            <div class="card-header bg-white font-weight-bold py-2">
                <i class="fas fa-microchip"></i> Protocol Connection Status
                <span class="small text-muted float-right" id="updateTimestamp">Waiting...</span>
            </div>
            <div class="card-body p-3">
                <div class="row">
                    <!-- TCP Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-2" id="tcp_status" data-protocol="tcp">
                            <div class="d-flex align-items-center justify-content-between mb-2">
                                <strong>
                                    <i class="fas fa-network-wired"></i> TCP/TLS
                                    <span id="tcp_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="tcp_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="tcp_details" class="small text-muted">Loading...</div>
                            
                            <!-- Output Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="tcp_output_title">
                                    <i class="fas fa-arrow-up"></i> Outputs
                                </div>
                                <div id="tcp_output_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                            
                            <!-- Input Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="tcp_input_title">
                                    <i class="fas fa-arrow-down"></i> Inputs
                                </div>
                                <div id="tcp_input_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                        </div>
                    </div>
                    
                    <!-- MQTT Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-2" id="mqtt_status" data-protocol="mqtt">
                            <div class="d-flex align-items-center justify-content-between mb-2">
                                <strong>
                                    <i class="fas fa-share-alt"></i> MQTT
                                    <span id="mqtt_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="mqtt_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="mqtt_details" class="small text-muted">Loading...</div>
                            
                            <!-- Output Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="mqtt_output_title">
                                    <i class="fas fa-arrow-up"></i> Outputs
                                </div>
                                <div id="mqtt_output_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                            
                            <!-- Input Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="mqtt_input_title">
                                    <i class="fas fa-arrow-down"></i> Inputs
                                </div>
                                <div id="mqtt_input_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                        </div>
                    </div>
                    
                    <!-- DDS Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-2" id="dds_status" data-protocol="dds">
                            <div class="d-flex align-items-center justify-content-between mb-2">
                                <strong>
                                    <i class="fas fa-share-alt"></i> DDS
                                    <span id="dds_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="dds_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="dds_details" class="small text-muted">Loading...</div>
                            
                            <!-- Output Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="dds_output_title">
                                    <i class="fas fa-arrow-up"></i> Outputs
                                </div>
                                <div id="dds_output_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                            
                            <!-- Input Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="dds_input_title">
                                    <i class="fas fa-arrow-down"></i> Inputs
                                </div>
                                <div id="dds_input_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                        </div>
                    </div>
                    
                    <!-- OPCUA Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-2" id="opcua_status" data-protocol="opcua">
                            <div class="d-flex align-items-center justify-content-between mb-2">
                                <strong>
                                    <i class="fas fa-share-alt"></i> OPCUA
                                    <span id="opcua_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="opcua_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="opcua_details" class="small text-muted">Loading...</div>
                            
                            <!-- Output Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="opcua_output_title">
                                    <i class="fas fa-arrow-up"></i> Outputs
                                </div>
                                <div id="opcua_output_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                            
                            <!-- Input Channels -->
                            <div class="channel-section mt-2">
                                <div class="channel-section-title" id="opcua_input_title">
                                    <i class="fas fa-arrow-down"></i> Inputs
                                </div>
                                <div id="opcua_input_bits" class="channel-bits">
                                    <div class="text-muted small">Loading...</div>
                                </div>
                            </div>
                        </div>
                    </div>
                    
                </div>
            </div>
        </div>
        
    </div>
</div>

<script>
// Monitor settings from PHP
const monitorSettings = {
    tcp: <?php echo $monitor_tcp ? 'true' : 'false'; ?>,
    mqtt: <?php echo $monitor_mqtt ? 'true' : 'false'; ?>,
    dds: <?php echo $monitor_dds ? 'true' : 'false'; ?>,
    opcua: <?php echo $monitor_opcua ? 'true' : 'false'; ?>
};

// Master alarm enable state from PHP
const alarmEnabled = <?php echo $enable_alarm ? 'true' : 'false'; ?>;

let lastUpdateTime = null;
let pollingInterval = null;

function updateBitmaskSection(containerId, configuredChannels, bitmask, isOutput, isMonitored) {
    const container = document.getElementById(containerId);
    if (!container) return;
    
    // "Not configured" wins — nothing to monitor regardless of the toggle
    if (!configuredChannels || configuredChannels.length === 0) {
        container.innerHTML = '<span class="text-muted small">Not configured</span>';
        return;
    }

    // If not monitored, show disabled state
     // Configured but monitoring is off → greyed bits
    if (!isMonitored) {
        let html = '';
        const sortedChannels = [...configuredChannels].sort((a, b) => a - b);
        for (const channel of sortedChannels) {
            html += `<div class="bit bit-disabled">CH${channel}</div>`;
        }
        container.innerHTML = html;
        return;
    }
    
    if (!configuredChannels || configuredChannels.length === 0) {
        container.innerHTML = '<span class="text-muted small">Not configured</span>';
        return;
    }
    
    let html = '';
    const sortedChannels = [...configuredChannels].sort((a, b) => a - b);
    
    for (const channel of sortedChannels) {
        const channelId = channel - 1;
        let isConnected = false;
        
        if (isOutput) {
            // Output bits are in positions 0-3
            isConnected = (bitmask >> channelId) & 1;
        } else {
            // Input bits are in positions 4-7
            isConnected = (bitmask >> (channelId + 4)) & 1;
        }
        
        const statusClass = isConnected ? 'bit-connected' : 'bit-disconnected';
        html += `<div class="bit ${statusClass}">CH${channel}</div>`;
    }
    
    container.innerHTML = html;
}

// Function to update UI based on monitor checkbox state immediately
function updateProtocolMonitorUI(protocol, isMonitored) {
    // Update badge immediately
    const monitorBadge = document.getElementById(`${protocol}_monitor_badge`);
    if (monitorBadge) {
        if (isMonitored) {
            monitorBadge.className = 'monitor-badge badge-monitored';
            monitorBadge.textContent = 'Monitored';
        } else {
            monitorBadge.className = 'monitor-badge badge-not-monitored';
            monitorBadge.textContent = 'Not Monitored';
        }
    }
    
    // Update titles style
    const outputTitle = document.getElementById(`${protocol}_output_title`);
    const inputTitle = document.getElementById(`${protocol}_input_title`);
    if (outputTitle) {
        if (!isMonitored) outputTitle.classList.add('disabled-text');
        else outputTitle.classList.remove('disabled-text');
    }
    if (inputTitle) {
        if (!isMonitored) inputTitle.classList.add('disabled-text');
        else inputTitle.classList.remove('disabled-text');
    }
    
    // Update the protocol display immediately
    const statusDiv = document.getElementById(`${protocol}_status`);
    const indicatorDiv = document.getElementById(`${protocol}_indicator`);
    const detailsDiv = document.getElementById(`${protocol}_details`);
    
    if (!isMonitored) {
        if (statusDiv) {
            statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error');
            statusDiv.classList.add('status-disabled');
        }
        if (indicatorDiv) indicatorDiv.innerHTML = ``;
        if (detailsDiv) detailsDiv.innerHTML = `<span class="text-muted">Monitoring disabled</span>`;
        
        // Show disabled channel boxes
        updateBitmaskSection(`${protocol}_output_bits`, [], 0, true, false);
        updateBitmaskSection(`${protocol}_input_bits`, [], 0, false, false);
    } else {
        if (statusDiv) {
            statusDiv.classList.remove('status-disabled');
        }
        // Fetch current status to restore the display
        fetchProtocolStatus();
    }
}

function updateProtocolWithMonitoring(protocol, protocolData) {
    const isMonitored = monitorSettings[protocol];
    const statusDiv = document.getElementById(`${protocol}_status`);
    const indicatorDiv = document.getElementById(`${protocol}_indicator`);
    const detailsDiv = document.getElementById(`${protocol}_details`);
    
    if (!statusDiv || !indicatorDiv || !detailsDiv) return;
    
    // If not monitored, show disabled UI and return
    if (!isMonitored) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-muted">Monitoring disabled</span>`;
        
        // Show disabled state for all sections
        updateBitmaskSection(`${protocol}_output_bits`, [], 0, true, false);
        updateBitmaskSection(`${protocol}_input_bits`, [], 0, false, false);
        return;
    }
    
    // Check if we have valid data
    if (!protocolData || protocolData === null) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-disabled');
        statusDiv.classList.add('status-error');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-warning">Waiting for data...</span>`;
        
        // Clear the bit sections
        updateBitmaskSection(`${protocol}_output_bits`, [], 0, true, isMonitored);
        updateBitmaskSection(`${protocol}_input_bits`, [], 0, false, isMonitored);
        return;
    }
    
    // Extract data safely
    const bitmask = protocolData.bitmask !== undefined ? protocolData.bitmask : 0;
    
    // Get output channels - handle if outputs object exists
    let outputChannels = [];
    if (protocolData.outputs && protocolData.outputs.configured_channels) {
        outputChannels = protocolData.outputs.configured_channels;
    } else if (protocolData.configured_channels) {
        outputChannels = protocolData.configured_channels;
    }
    
    // Get input channels
    let inputChannels = [];
    if (protocolData.inputs && protocolData.inputs.configured_channels) {
        inputChannels = protocolData.inputs.configured_channels;
    }
    
    const totalConfigured = outputChannels.length + inputChannels.length;
    let connectedCount = 0;
    
    // Count connected inputs (bits 4-7)
    for (const channel of inputChannels) {
        const channelId = channel - 1;
        if ((bitmask >> (channelId + 4)) & 1) {
            connectedCount++;
        }
    }
    
    
    // Count connected outputs (bits 0- 3)
    for (const channel of outputChannels) {
        const channelId = channel - 1;
        if ((bitmask >> channelId) & 1) {
            connectedCount++;
        }
    }
    
    // Remove existing classes
    statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
    
    // Determine status message
    if (totalConfigured === 0) {
        statusDiv.classList.add('status-error');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-warning">No channels configured for ${protocol.toUpperCase()}</span>`;
    } else if (connectedCount === totalConfigured) {
        statusDiv.classList.add('status-connected');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-success">✓ All connected (${connectedCount}/${totalConfigured})</span>`;
    } else if (connectedCount > 0) {
        statusDiv.classList.add('status-disconnected');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-warning">⚠ Partial connection (${connectedCount}/${totalConfigured})</span>`;
    } else {
        statusDiv.classList.add('status-disconnected');
        indicatorDiv.innerHTML = ``;
        detailsDiv.innerHTML = `<span class="text-danger">✗ No connections (0/${totalConfigured})</span>`;
    }
    
    // Update output and input bit sections
    updateBitmaskSection(`${protocol}_output_bits`, outputChannels, bitmask, true, isMonitored);
    updateBitmaskSection(`${protocol}_input_bits`, inputChannels, bitmask, false, isMonitored);
}

function updateAlarmStatus(alarm) {
    const badgeDiv = document.getElementById('alarmStatusBadge');
    const detailsDiv = document.getElementById('alarmDetails');
    
    if (!badgeDiv || !detailsDiv) return;
    
    // 1) Master alarm disabled — highest priority.
    if (!alarmEnabled) {
        badgeDiv.className = 'status-badge status-disabled-badge';
        badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
        detailsDiv.innerHTML =
            '<div class="small text-muted">Enable <em>Connection Failure Alarm</em> below to activate monitoring.</div>';
        return;
    }
    
    // 2) Alarm enabled, but no protocol is being monitored.
    const anyProtocolMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua;
    if (!anyProtocolMonitored) {
        badgeDiv.className = 'status-badge status-inactive';
        badgeDiv.innerHTML = '<i class="fas fa-check-circle"></i> No Alarm';
        detailsDiv.innerHTML = '<div class="small text-muted">No protocols are being monitored</div>';
        return;
    }
    
    // 3) Alarm enabled and at least one protocol monitored — show real state.
    if (alarm && alarm.active) {
        badgeDiv.className = 'status-badge status-active';
        badgeDiv.innerHTML = '<i class="fas fa-exclamation-triangle"></i> ALARM ACTIVE';
        let triggeredText = '';
        if (alarm.triggered_protocols) {
            const protocols = alarm.triggered_protocols.split(',');
            triggeredText = `<div class="small mt-1">Triggered by: ${protocols.join(', ')}</div>`;
        }
        detailsDiv.innerHTML = triggeredText;
    } else {
        badgeDiv.className = 'status-badge status-inactive';
        badgeDiv.innerHTML = '<i class="fas fa-check-circle"></i> No Alarm';
        detailsDiv.innerHTML = '';
    }
}

function showNoProtocolsMonitored() {
    const badgeDiv = document.getElementById('alarmStatusBadge');
    const detailsDiv = document.getElementById('alarmDetails');
    
    if (badgeDiv) {
        if (!alarmEnabled) {
            badgeDiv.className = 'status-badge status-disabled-badge';
            badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
        } else {
            badgeDiv.className = 'status-badge status-inactive';
            badgeDiv.innerHTML = '<i class="fas fa-check-circle"></i> No Alarm';
        }
    }
    
    if (detailsDiv) {
        if (!alarmEnabled) {
            detailsDiv.innerHTML =
                '<div class="small text-muted">Enable <em>Connection Failure Alarm</em> above to activate monitoring.</div>';
        } else {
            detailsDiv.innerHTML = '<div class="small text-muted">No protocols are being monitored</div>';
        }
    }
    
    // Update timestamp
    const timestampElem = document.getElementById('updateTimestamp');
    if (timestampElem) {
        timestampElem.innerHTML = '<i class="fas fa-ban"></i> No protocols monitored';
    }
    
    // Clear any polling intervals if no protocols monitored
    if (pollingInterval) {
        clearInterval(pollingInterval);
        pollingInterval = null;
    }
}

function fetchProtocolStatus() {
    // Check if any protocol is being monitored
    const anyProtocolMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua;
    
    // If no protocols monitored, don't even fetch
    if (!anyProtocolMonitored) {
        showNoProtocolsMonitored();
        return;
    }
    
    fetch('_assets/admin/get-protocol-status.php')
        .then(response => {
            if (!response.ok) {
                throw new Error(`HTTP error! status: ${response.status}`);
            }
            return response.json();
        })
        .then(data => {
            console.log('Status received:', data);
            
            // Store last update time
            if (data.last_update) {
                const updateDate = new Date(data.last_update);
                lastUpdateTime = updateDate.toLocaleTimeString();
                const timestampElem = document.getElementById('updateTimestamp');
                if (timestampElem) {
                    timestampElem.innerHTML = `<i class="fas fa-clock"></i> ${lastUpdateTime}`;
                }
            }
            
            // Update alarm status
            if (data.alarm) {
                updateAlarmStatus(data.alarm);
            }
            
            // Update protocol statuses based on monitor settings
            updateProtocolWithMonitoring('tcp', data.protocols ? data.protocols.tcp : null);
            updateProtocolWithMonitoring('mqtt', data.protocols ? data.protocols.mqtt : null);
            updateProtocolWithMonitoring('dds', data.protocols ? data.protocols.dds : null);
            updateProtocolWithMonitoring('opcua', data.protocols ? data.protocols.opcua : null);
        })
        .catch(error => {
            console.error('Error fetching status:', error);
            showError();
        });
}

function showError() {
    const protocols = ['tcp', 'mqtt', 'dds', 'opcua'];
    protocols.forEach(protocol => {
        const isMonitored = monitorSettings[protocol];
        const indicatorDiv = document.getElementById(`${protocol}_indicator`);
        const detailsDiv = document.getElementById(`${protocol}_details`);
        const statusDiv = document.getElementById(`${protocol}_status`);
        
        if (indicatorDiv && detailsDiv && statusDiv) {
            if (!isMonitored) {
                // Don't show error for unmonitored protocols
                statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error');
                statusDiv.classList.add('status-disabled');
                indicatorDiv.innerHTML = ``;
                detailsDiv.innerHTML = `<span class="text-muted">Monitoring disabled</span>`;
            } else {
                statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-disabled');
                statusDiv.classList.add('status-error');
                indicatorDiv.innerHTML = ``;
                detailsDiv.innerHTML = `<span class="text-warning">Error</span><br><small>Retrying...</small>`;
            }
        }
        
        // Show disabled or error in bit sections
        const outputBits = document.getElementById(`${protocol}_output_bits`);
        const inputBits = document.getElementById(`${protocol}_input_bits`);
        if (outputBits) {
            if (!isMonitored) {
                outputBits.innerHTML = '<span class="text-muted small">Monitoring disabled</span>';
            } else {
                outputBits.innerHTML = '<div class="text-muted small">Connection error</div>';
            }
        }
        if (inputBits) {
            if (!isMonitored) {
                inputBits.innerHTML = '<span class="text-muted small">Monitoring disabled</span>';
            } else {
                inputBits.innerHTML = '<div class="text-muted small">Connection error</div>';
            }
        }
    });
    
    const timestampElem = document.getElementById('updateTimestamp');
    if (timestampElem) {
        const hasMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds;
        if (hasMonitored) {
            timestampElem.innerHTML = '<i class="fas fa-exclamation-triangle"></i> Error';
        } else {
            timestampElem.innerHTML = '<i class="fas fa-ban"></i> No protocols monitored';
        }
    }
}

// Add event listeners to monitor checkboxes to update display dynamically
document.querySelectorAll('.monitor-checkbox').forEach(checkbox => {
    checkbox.addEventListener('change', function() {
        const protocol = this.dataset.protocol;
        if (protocol) {
            const isMonitored = this.checked;
            monitorSettings[protocol] = isMonitored;
            
            // Immediately update the UI including the badge
            updateProtocolMonitorUI(protocol, isMonitored);
            
            // Check if we need to start/stop polling
            const anyProtocolMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds;
            
            if (anyProtocolMonitored) {
                // If polling is not active, start it
                if (!pollingInterval) {
                    fetchProtocolStatus();
                    pollingInterval = setInterval(fetchProtocolStatus, 5000);
                } else {
                    // Just fetch the latest status
                    fetchProtocolStatus();
                }
            } else {
                // No protocols monitored, stop polling and show appropriate message
                if (pollingInterval) {
                    clearInterval(pollingInterval);
                    pollingInterval = null;
                }
                showNoProtocolsMonitored();
            }
            
            // Also update alarm status based on new monitoring settings
            updateAlarmStatus({ active: false });
        }
    });
});

// Initialize badge states on page load
function initializeBadges() {
    updateProtocolMonitorUI('tcp', monitorSettings.tcp);
    updateProtocolMonitorUI('mqtt', monitorSettings.mqtt);
    updateProtocolMonitorUI('dds', monitorSettings.dds);
    updateProtocolMonitorUI('opcua', monitorSettings.opcua);
}

// Start polling only if at least one protocol is monitored
if (monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua) {
    initializeBadges();
    fetchProtocolStatus();
    pollingInterval = setInterval(fetchProtocolStatus, 5000);
} else {
    // Show "No protocols monitored" state
    showNoProtocolsMonitored();
}
</script>

<?php 
$con->close(); 
require '_assets/includes/foot-include.php'; 
?>