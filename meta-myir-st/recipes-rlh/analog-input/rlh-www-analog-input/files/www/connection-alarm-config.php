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
    // Insert default if not exists – include monitor_opcua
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

$alarm_active = $status['alarm_active'] ?? 0;
$triggered_protocols = $status['triggered_protocols'] ?? '';
$last_trigger = $status['last_trigger_time'] ?? 'Never';

$checked_alarm = $enable_alarm ? 'checked="checked"' : '';
$checked_tcp = $monitor_tcp ? 'checked="checked"' : '';
$checked_mqtt = $monitor_mqtt ? 'checked="checked"' : '';
$checked_dds = $monitor_dds ? 'checked="checked"' : '';
$checked_opcua = $monitor_opcua ? 'checked="checked"' : '';
$checked_email = $email_notifications ? 'checked="checked"' : '';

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
    .overall-status {
        font-size: 1.1rem;
        margin-top: 10px;
        padding: 8px;
        border-radius: 4px;
        text-align: center;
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
                                    Enable <em>Connection Failure Alarm</em> above to activate monitoring.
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
                                <div class="small-help">Monitor all INPUT connections via TCP/TLS</div>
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
                                <div class="small-help">Monitor all INPUT connections via MQTT</div>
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
                                <div class="small-help">Monitor all INPUT connections via DDS</div>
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
                                <div class="small-help">Monitor OPC UA client connections</div>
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
                    
                    <hr>
                    
                    <!-- Info Message -->
                    <div class="info-message">
                        <i class="fas fa-info-circle"></i>
                        <strong>How It Works:</strong>
                        <ul class="mt-2 mb-0">
                            <li>All INPUT channels share the same protocol connection status</li>
                            <li>The physical alarm activates when ANY monitored protocol is disconnected</li>
                            <li>The alarm automatically clears when ALL monitored protocols are connected</li>
                            <li>Email notifications are sent only when the alarm state changes</li>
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
        
        <!-- Protocol Connection Status - Simple View for Inputs -->
        <div class="card">
            <div class="card-header bg-white font-weight-bold py-2">
                <i class="fas fa-microchip"></i> Protocol Connection Status (All INPUT Channels)
                <span class="small text-muted float-right" id="updateTimestamp">Waiting...</span>
            </div>
            <div class="card-body p-3">
                <div class="row">
                    <!-- TCP Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-3" id="tcp_status" data-protocol="tcp">
                            <div class="d-flex align-items-center justify-content-between mb-3">
                                <strong>
                                    <i class="fas fa-network-wired"></i> TCP/TLS INPUT
                                    <span id="tcp_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="tcp_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="tcp_details" class="text-center">Loading...</div>
                        </div>
                    </div>
                    
                    <!-- MQTT Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-3" id="mqtt_status" data-protocol="mqtt">
                            <div class="d-flex align-items-center justify-content-between mb-3">
                                <strong>
                                    <i class="fas fa-share-alt"></i> MQTT INPUT
                                    <span id="mqtt_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="mqtt_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="mqtt_details" class="text-center">Loading...</div>
                        </div>
                    </div>
                    
                    <!-- DDS Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-3" id="dds_status" data-protocol="dds">
                            <div class="d-flex align-items-center justify-content-between mb-3">
                                <strong>
                                    <i class="fas fa-share-alt"></i> DDS INPUT
                                    <span id="dds_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="dds_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="dds_details" class="text-center">Loading...</div>
                        </div>
                    </div>
                    
                    <!-- OPC UA Status -->
                    <div class="col-md-3">
                        <div class="compact-status p-3" id="opcua_status" data-protocol="opcua">
                            <div class="d-flex align-items-center justify-content-between mb-3">
                                <strong>
                                    <i class="fas fa-cogs"></i> OPC UA INPUT
                                    <span id="opcua_monitor_badge" class="monitor-badge badge-monitored">Monitored</span>
                                </strong>
                                <div id="opcua_indicator">
                                    <div class="spinner-border spinner-border-sm text-primary" role="status" style="width: 0.875rem; height: 0.875rem;">
                                        <span class="sr-only">Loading...</span>
                                    </div>
                                </div>
                            </div>
                            <div id="opcua_details" class="text-center">Loading...</div>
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

function updateAlarmStatus(overallBitmask) {
    const badgeDiv = document.getElementById('alarmStatusBadge');
    const detailsDiv = document.getElementById('alarmDetails');
    
    if (!badgeDiv || !detailsDiv) return;
    
    // 1) Master alarm disabled — highest priority.
    if (!alarmEnabled) {
        badgeDiv.className = 'status-badge status-disabled-badge';
        badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
        detailsDiv.innerHTML =
            '<div class="small text-muted">Enable <em>Connection Failure Alarm</em> above to activate monitoring.</div>';
        return;
    }
    
    // 2) If overall_bitmask != 0, show "No Alarm", else show "Alarm Active"
    if (overallBitmask !== 0) {
        badgeDiv.className = 'status-badge status-inactive';
        badgeDiv.innerHTML = '<i class="fas fa-check-circle"></i> No Alarm';
        detailsDiv.innerHTML = '';
    } else {
        badgeDiv.className = 'status-badge status-active';
        badgeDiv.innerHTML = '<i class="fas fa-exclamation-triangle"></i> ALARM ACTIVE';
        detailsDiv.innerHTML = '<div class="small mt-1">Connection failure detected</div>';
    }
}

function updateTCPStatus(link, tcpBitmask) {
    const statusDiv = document.getElementById('tcp_status');
    const indicatorDiv = document.getElementById('tcp_indicator');
    const detailsDiv = document.getElementById('tcp_details');
    const badgeDiv = document.getElementById('tcp_monitor_badge');
    
    if (!statusDiv || !indicatorDiv || !detailsDiv) return;
    
    // Check if monitoring is enabled for TCP
    if (!monitorSettings.tcp) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
        if (badgeDiv) {
            badgeDiv.className = 'monitor-badge badge-not-monitored';
            badgeDiv.textContent = 'Not Monitored';
        }
        return;
    }
    
    // Update badge to show monitored
    if (badgeDiv) {
        badgeDiv.className = 'monitor-badge badge-monitored';
        badgeDiv.textContent = 'Monitored';
    }
    
    // If link == 0, show disabled
    if (link == 0) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">TCP/TLS is disabled</span>';
        return;
    }
    
    // If link == 1, check tcp_bitmask
    if (link == 1) {
        if (tcpBitmask !== 0) {
            statusDiv.classList.remove('status-disconnected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-connected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-check-circle text-success" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-success">CONNECTED</strong></div>`;
        } else {
            statusDiv.classList.remove('status-connected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-disconnected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-exclamation-triangle text-danger" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-danger">DISCONNECTED</strong></div>`;
        }
        return;
    }
    
    // Fallback for unexpected link value
    statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-disabled');
    statusDiv.classList.add('status-error');
    indicatorDiv.innerHTML = '';
    detailsDiv.innerHTML = '<span class="text-warning">Unknown status</span>';
}

function updateMQTTStatus(enable, mqttBitmask) {
    const statusDiv = document.getElementById('mqtt_status');
    const indicatorDiv = document.getElementById('mqtt_indicator');
    const detailsDiv = document.getElementById('mqtt_details');
    const badgeDiv = document.getElementById('mqtt_monitor_badge');
    
    if (!statusDiv || !indicatorDiv || !detailsDiv) return;
    
    // Check if monitoring is enabled for MQTT
    if (!monitorSettings.mqtt) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
        if (badgeDiv) {
            badgeDiv.className = 'monitor-badge badge-not-monitored';
            badgeDiv.textContent = 'Not Monitored';
        }
        return;
    }
    
    // Update badge to show monitored
    if (badgeDiv) {
        badgeDiv.className = 'monitor-badge badge-monitored';
        badgeDiv.textContent = 'Monitored';
    }
    
    // If enable == 0, show disabled
    if (enable == 0) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">MQTT Publisher is disabled</span>';
        return;
    }
    
    // If enable == 1, check mqtt_bitmask
    if (enable == 1) {
        if (mqttBitmask !== 0) {
            statusDiv.classList.remove('status-disconnected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-connected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-check-circle text-success" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-success">CONNECTED</strong></div>`;
        } else {
            statusDiv.classList.remove('status-connected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-disconnected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-exclamation-triangle text-danger" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-danger">DISCONNECTED</strong></div>`;
        }
        return;
    }
    
    // Fallback for unexpected enable value
    statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-disabled');
    statusDiv.classList.add('status-error');
    indicatorDiv.innerHTML = '';
    detailsDiv.innerHTML = '<span class="text-warning">Unknown status</span>';
}

function updateDDSStatus(enable, ddsBitmask) {
    const statusDiv = document.getElementById('dds_status');
    const indicatorDiv = document.getElementById('dds_indicator');
    const detailsDiv = document.getElementById('dds_details');
    const badgeDiv = document.getElementById('dds_monitor_badge');
    
    if (!statusDiv || !indicatorDiv || !detailsDiv) return;
    
    // Check if monitoring is enabled for DDS
    if (!monitorSettings.dds) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
        if (badgeDiv) {
            badgeDiv.className = 'monitor-badge badge-not-monitored';
            badgeDiv.textContent = 'Not Monitored';
        }
        return;
    }
    
    // Update badge to show monitored
    if (badgeDiv) {
        badgeDiv.className = 'monitor-badge badge-monitored';
        badgeDiv.textContent = 'Monitored';
    }
    
    // If enable == 0, show disabled
    if (enable == 0) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">DDS Publisher is disabled</span>';
        return;
    }
    
    // If enable == 1, check dds_bitmask
    if (enable == 1) {
        if (ddsBitmask !== 0) {
            statusDiv.classList.remove('status-disconnected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-connected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-check-circle text-success" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-success">CONNECTED</strong></div>`;
        } else {
            statusDiv.classList.remove('status-connected', 'status-error', 'status-disabled');
            statusDiv.classList.add('status-disconnected');
            indicatorDiv.innerHTML = '';
            detailsDiv.innerHTML = `<div><i class="fas fa-exclamation-triangle text-danger" style="font-size: 2rem;"></i></div>
                                   <div class="mt-2"><strong class="text-danger">DISCONNECTED</strong></div>`;
        }
        return;
    }
    
    // Fallback for unexpected enable value
    statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-disabled');
    statusDiv.classList.add('status-error');
    indicatorDiv.innerHTML = '';
    detailsDiv.innerHTML = '<span class="text-warning">Unknown status</span>';
}

function updateOPCUAStatus(bitmask, enabled) {
    const statusDiv = document.getElementById('opcua_status');
    const indicatorDiv = document.getElementById('opcua_indicator');
    const detailsDiv = document.getElementById('opcua_details');
    const badgeDiv = document.getElementById('opcua_monitor_badge');
    
    if (!statusDiv || !indicatorDiv || !detailsDiv) return;
    
    // If monitoring is disabled, show disabled state
    if (!monitorSettings.opcua) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
        if (badgeDiv) {
            badgeDiv.className = 'monitor-badge badge-not-monitored';
            badgeDiv.textContent = 'Not Monitored';
        }
        return;
    }
    
    // Update badge to show monitored
    if (badgeDiv) {
        badgeDiv.className = 'monitor-badge badge-monitored';
        badgeDiv.textContent = 'Monitored';
    }
    
    // If the OPC UA server is not enabled, show disabled
    if (enabled == 0) {
        statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disabled');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = '<span class="text-muted">OPC UA Server is disabled</span>';
        return;
    }
    
    // Normal status based on bitmask (1 = online, 0 = offline)
    if (bitmask !== 0) {
        statusDiv.classList.remove('status-disconnected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-connected');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = `<div><i class="fas fa-check-circle text-success" style="font-size: 2rem;"></i></div>
                               <div class="mt-2"><strong class="text-success">CONNECTED</strong></div>`;
    } else {
        statusDiv.classList.remove('status-connected', 'status-error', 'status-disabled');
        statusDiv.classList.add('status-disconnected');
        indicatorDiv.innerHTML = '';
        detailsDiv.innerHTML = `<div><i class="fas fa-exclamation-triangle text-danger" style="font-size: 2rem;"></i></div>
                               <div class="mt-2"><strong class="text-danger">DISCONNECTED</strong></div>`;
    }
}

function fetchProtocolStatus() {
    // Check if any protocol is being monitored
    const anyMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua;
    
    if (!anyMonitored) {
        // No protocols monitored - show appropriate message (respect master alarm switch)
        const badgeDiv = document.getElementById('alarmStatusBadge');
        const detailsDiv = document.getElementById('alarmDetails');
        if (badgeDiv) {
            if (!alarmEnabled) {
                badgeDiv.className = 'status-badge status-disabled-badge';
                badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
            } else {
                badgeDiv.className = 'status-badge status-inactive';
                badgeDiv.innerHTML = '<i class="fas fa-info-circle"></i> No Alarm';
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
        
        // Update all status cards to show disabled
        ['tcp', 'mqtt', 'dds', 'opcua'].forEach(protocol => {
            const statusDiv = document.getElementById(`${protocol}_status`);
            const indicatorDiv = document.getElementById(`${protocol}_indicator`);
            const detailsDiv = document.getElementById(`${protocol}_details`);
            const badgeDiv = document.getElementById(`${protocol}_monitor_badge`);
            
            if (statusDiv) {
                statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
                statusDiv.classList.add('status-disabled');
            }
            if (indicatorDiv) {
                indicatorDiv.innerHTML = '';
            }
            if (detailsDiv) {
                detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
            }
            if (badgeDiv) {
                badgeDiv.className = 'monitor-badge badge-not-monitored';
                badgeDiv.textContent = 'Not Monitored';
            }
        });
        
        const timestampElem = document.getElementById('updateTimestamp');
        if (timestampElem) {
            timestampElem.innerHTML = '<i class="fas fa-info-circle"></i> Not monitoring';
        }
        return;
    }
    
    // At least one protocol is monitored - fetch status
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
            
            // Update alarm status based on overall_bitmask
            if (data.overall_bitmask !== undefined) {
                updateAlarmStatus(data.overall_bitmask);
            }
            
            // Update TCP status
            if (data.tcp_link !== undefined && data.tcp_bitmask !== undefined) {
                updateTCPStatus(data.tcp_link, data.tcp_bitmask);
            }
            
            // Update MQTT status
            if (data.mqtt_enable !== undefined && data.mqtt_bitmask !== undefined) {
                updateMQTTStatus(data.mqtt_enable, data.mqtt_bitmask);
            }
            
            // Update DDS status
            if (data.dds_enable !== undefined && data.dds_bitmask !== undefined) {
                updateDDSStatus(data.dds_enable, data.dds_bitmask);
            }
            
            // Update OPC UA status
            if (data.opcua_enable !== undefined && data.opcua_bitmask !== undefined) {
                updateOPCUAStatus(data.opcua_bitmask, data.opcua_enable);
            }
        })
        .catch(error => {
            console.error('Error fetching status:', error);
            showError();
        });
}

function showError() {
    const timestampElem = document.getElementById('updateTimestamp');
    if (timestampElem) {
        timestampElem.innerHTML = '<i class="fas fa-exclamation-triangle"></i> Error';
    }
}

// Initialize badge states on page load
function initializeBadges() {
    ['tcp', 'mqtt', 'dds', 'opcua'].forEach(protocol => {
        const monitorBadge = document.getElementById(`${protocol}_monitor_badge`);
        if (monitorBadge) {
            if (monitorSettings[protocol]) {
                monitorBadge.className = 'monitor-badge badge-monitored';
                monitorBadge.textContent = 'Monitored';
            } else {
                monitorBadge.className = 'monitor-badge badge-not-monitored';
                monitorBadge.textContent = 'Not Monitored';
            }
        }
    });
    
    // If no protocols are monitored, update all status cards
    const anyMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua;
    if (!anyMonitored) {
        ['tcp', 'mqtt', 'dds', 'opcua'].forEach(protocol => {
            const statusDiv = document.getElementById(`${protocol}_status`);
            const indicatorDiv = document.getElementById(`${protocol}_indicator`);
            const detailsDiv = document.getElementById(`${protocol}_details`);
            
            if (statusDiv) {
                statusDiv.classList.remove('status-connected', 'status-disconnected', 'status-error', 'status-disabled');
                statusDiv.classList.add('status-disabled');
            }
            if (indicatorDiv) {
                indicatorDiv.innerHTML = '';
            }
            if (detailsDiv) {
                detailsDiv.innerHTML = '<span class="text-muted">Monitoring disabled</span>';
            }
        });
        
        const badgeDiv = document.getElementById('alarmStatusBadge');
        const detailsDiv = document.getElementById('alarmDetails');
        if (badgeDiv) {
            if (!alarmEnabled) {
                badgeDiv.className = 'status-badge status-disabled-badge';
                badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
            } else {
                badgeDiv.className = 'status-badge status-inactive';
                badgeDiv.innerHTML = '<i class="fas fa-info-circle"></i> No Alarm';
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
    }
}

// Start polling only if at least one protocol is monitored
const anyMonitored = monitorSettings.tcp || monitorSettings.mqtt || monitorSettings.dds || monitorSettings.opcua;

if (anyMonitored) {
    initializeBadges();
    fetchProtocolStatus();
    pollingInterval = setInterval(fetchProtocolStatus, 5000);
} else {
    // No protocols monitored - show appropriate state
    initializeBadges();
    // Show no protocols monitored state (respect master alarm switch)
    const badgeDiv = document.getElementById('alarmStatusBadge');
    const detailsDiv = document.getElementById('alarmDetails');
    if (badgeDiv) {
        if (!alarmEnabled) {
            badgeDiv.className = 'status-badge status-disabled-badge';
            badgeDiv.innerHTML = '<i class="fas fa-bell-slash"></i> Alarm Disabled';
        } else {
            badgeDiv.className = 'status-badge status-inactive';
            badgeDiv.innerHTML = '<i class="fas fa-info-circle"></i> No Alarm';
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
}
</script>

<?php 
$con->close(); 
require '_assets/includes/foot-include.php'; 
?>