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

// Get online subscriber count for badge
$subscriber_count_query = "SELECT COUNT(*) as count FROM mqtt_publisher_status WHERE status = 'online'";
$subscriber_count_result = mysqli_query($con, $subscriber_count_query);
$subscriber_count = mysqli_fetch_assoc($subscriber_count_result)['count'] ?? 0;

// Fetch configuration
$query1 = "SELECT * FROM mqtt_sub_conf";
$results1 = mysqli_query($con, $query1);
$row1 = mysqli_fetch_assoc($results1);

// General settings
$enable    = $row1['enable'] ?? 0;
$broker    = $row1['broker'] ?? '';
$port      = $row1['port'] ?? 1883;
$client_id = $row1['client_id'] ?? '';
$login     = $row1['login'] ?? 0;
$username  = $row1['username'] ?? '';
$password  = $row1['password'] ?? '';
$tls       = $row1['tls'] ?? 0;
$qos       = $row1['qos'] ?? 0;
$topic     = $row1['topic'] ?? '';
$connection= $row1['connection'] ?? '';

// AWS settings
$broker_type     = $row1['broker_type'] ?? 'general';
$aws_endpoint    = $row1['aws_endpoint'] ?? '';
$aws_region      = $row1['aws_region'] ?? '';
$aws_thing_name  = $row1['aws_thing_name'] ?? '';
$aws_client_cert = $row1['aws_client_cert'] ?? '';
$aws_private_key = $row1['aws_private_key'] ?? '';
$aws_ca_cert     = $row1['aws_ca_cert'] ?? '';

$checked1 = ($enable == 1) ? 'checked="checked"' : '';
$checked2 = ($login == 1) ? 'checked="checked"' : '';
$checked3 = ($tls == 1) ? 'checked="checked"' : '';

$chosen4 = $chosen5 = $chosen6 = '';
switch ($qos) {
    case 0:  $chosen4 = 'selected="selected"'; break;
    case 1:  $chosen5 = 'selected="selected"'; break;
    case 2:  $chosen6 = 'selected="selected"'; break;
}

// Helper: status message for general CA cert
function statusMessage($file, $name) {
    if (file_exists($file)) {
        return "<span style='color: green;'>** $name is present</span>";
    } else {
        return "<span style='color: red;'>* $name is not present</span>";
    }
}

$ca_crt_path = '/etc/ssl/mqtt/certs/ca.crt';
$ca_crt_exists = file_exists($ca_crt_path);

// AWS certificate checks
$aws_dir = '/etc/ssl/mqtt/certs/aws/';
$aws_client_cert_path = $aws_dir . 'client.crt';
$aws_private_key_path = $aws_dir . 'client.key';
$aws_ca_cert_path     = $aws_dir . 'root-CA.crt';

$client_cert_exists = file_exists($aws_client_cert_path);
$private_key_exists = file_exists($aws_private_key_path);
$ca_cert_exists     = file_exists($aws_ca_cert_path);

// Determine if TLS should be checked for AWS (preserve value)
$aws_tls_checked = ($tls == 1) ? 'checked="checked"' : '';
// For AWS we force TLS on, but we can leave it to the user's saved preference.
// We'll make it checked by default if not set.
if (empty($aws_tls_checked) && $broker_type == 'aws') {
    $aws_tls_checked = 'checked="checked"';
}

require '_assets/includes/head-include.php'; 
?>
<title>MQTT Subscriber</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <div class="d-flex justify-content-between align-items-center mb-4">
                <h2 class="mb-0">MQTT Subscriber</h2>
            </div>
            
            <div id="error_message_mqtt_sub" class="error_message">
                <p>
                    <?php 
                        echo $_SESSION['error_message'] ?? '';
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_sub" class="success_message">
                <p>
                    <?php 
                        echo $_SESSION['success_message'] ?? '';
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>

            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-mqtt-sub.php" method="post" enctype="multipart/form-data">
                        <!-- Enable checkbox -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="mqtt_sub_enable" name="mqtt_sub_enable" <?php echo $checked1; ?>>
                                    <label class="form-check-label">Enable MQTT Subscriber</label>
                                </div>
                            </div>
                        </div>
						
                        <!-- Broker Type Dropdown -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Broker Type:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select"  id="broker_type" name="broker_type">
                                    <option value="general" <?php echo ($broker_type == 'general') ? 'selected' : ''; ?>>General MQTT Broker</option>
                                    <option value="aws" <?php echo ($broker_type == 'aws') ? 'selected' : ''; ?>>AWS IoT Core</option>
                                </select>
                            </div>
                        </div>
                        
                        <!-- ===== GENERAL MQTT SETTINGS ===== -->
                        <div id="general-settings">
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Broker IP:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="broker_address" name="broker_address" value="<?php echo $broker; ?>" maxlength="50">
                                    <small id="ip_error" class="text-danger" style="display:none;">Please enter a valid IP address.</small>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Port:</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="mqtt_sub_port" name="mqtt_sub_port" value="<?php echo $port; ?>" min="0" max="65535">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Subscriber Unique ID:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="client_id" name="client_id" maxlength="50" value="<?php echo $client_id; ?>" placeholder="Enter subscriber unique ID">
                                </div>
                            </div>
                            <hr>                        
                            
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_login" name="mqtt_login" <?php echo $checked2; ?>>
                                        <label class="form-check-label">Login Broker</label>
                                    </div>
                                </div>
                            </div>
                            
                            <div id="login">
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Username:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" id="login_username" name="login_username" maxlength="50" value="<?php echo $username; ?>" placeholder="Enter username">
                                    </div>
                                </div>
                                
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Password:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" id="login_password" name="login_password" maxlength="240" value="<?php echo $password; ?>" placeholder="Enter Password">
                                    </div>
                                </div>
                            </div>
                            <hr>
                            
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_tls_enable" name="mqtt_tls_enable" <?php echo $checked3; ?>>
                                        <label class="form-check-label">Enable MQTT TLS</label>
                                    </div>
                                </div>
                            </div>
                            <div id="certificate">
                                <!-- CA Certificate upload (same design as AWS) -->
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">CA Certificate:</label>
                                    <div class="col-sm-10">
                                        <?php if ($ca_crt_exists): ?>
                                            <span style="color: green;">✔ Available</span>
                                            <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('general_ca_upload')">Replace</button>
                                            <div id="general_ca_upload" style="display:none; margin-top:5px;">
                                                <input type="file" class="form-control-file" name="general_ca_cert_file" accept=".crt,.pem">
                                                <small class="form-text text-muted">Upload a new CA certificate (PEM).</small>
                                            </div>
                                        <?php else: ?>
                                            <span style="color: red;">✘ Not available</span>
                                            <div style="margin-top:5px;">
                                                <input type="file" class="form-control-file" name="general_ca_cert_file" accept=".crt,.pem" required>
                                                <small class="form-text text-muted">Upload CA certificate (PEM).</small>
                                            </div>
                                        <?php endif; ?>
                                    </div>
                                </div>
                            
                                <!-- Keep the existing alert with instructions for self-signed certificates -->
                                <div class="form-group row">
                                    <div class="col-sm-2"></div>
                                    <div class="col-sm-10 alert alert-info alert-dismissible" style="max-width: 800px; border-left: 4px solid #17a2b8;">
                                        <strong><i class="fas fa-info-circle"></i> TLS Certificate Setup</strong>
                                        <p class="mt-2 mb-1">
                                            To enable TLS, upload your MQTT broker's <code>ca.crt</code> certificate file using the 
                                            <a href="certificates.php" class="alert-link"><strong>Certificates Page</strong></a>.
                                        </p>
                                        <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                            <span aria-hidden="true">×</span>
                                        </button>
                                    </div>
                                </div>
                            </div>
                            <hr>
                        </div> <!-- end general-settings -->
                        
                        <!-- ===== AWS IOT CORE SETTINGS ===== -->
                        <div id="aws-settings" style="display:none;">
                            <!-- AWS IoT Core Setup Guide -->
                            <div class="form-group row">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="alert alert-light border" style="border-left: 4px solid #ff9900 !important; background: #fafafa; border-radius: 4px;">
                                        <div class="d-flex align-items-start">
                                            <div class="mr-3" style="font-size: 2rem; color: #ff9900; line-height: 1;">
                                                <i class="fab fa-aws"></i>
                                            </div>
                                            <div class="flex-grow-1">
                                                <h6 class="mb-2" style="color: #232f3e; font-weight: 600;">AWS IoT Core Setup</h6>
                                                <div class="row small">
                                                    <div class="col-md-12">
                                                        <span class="badge badge-secondary mr-1">1</span> Create a Thing in AWS console and get endpoint<br>
                                                        <span class="badge badge-secondary mr-1">2</span> Download certificates (client.crt, client.key, root-CA.crt)<br>
                                                        <span class="badge badge-secondary mr-1">3</span> Upload certificates & enter endpoint/region/thing name<br>
                                                        <span class="badge badge-success mr-1">✓</span> Save to connect
                                                    </div>
                                                </div>
                                                <div class="mt-1">
                                                    <small class="text-muted">
                                                        <i class="fas fa-external-link-alt"></i> 
                                                        <a href="https://docs.aws.amazon.com/iot/latest/developerguide/iot-gs.html" target="_blank" class="text-primary">AWS IoT Core Documentation</a>
                                                    </small>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">AWS Endpoint:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="aws_endpoint" name="aws_endpoint" value="<?php echo $aws_endpoint; ?>" placeholder="e.g., a1b2c3d4e5f6-ats.iot.us-east-1.amazonaws.com">
                                    <small class="form-text text-muted">Your AWS IoT Core endpoint (found in the AWS IoT console).</small>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Region:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="aws_region" name="aws_region" value="<?php echo $aws_region; ?>" placeholder="e.g., us-east-1">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Thing Name (Client ID):</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="aws_thing_name" name="aws_thing_name" value="<?php echo $aws_thing_name; ?>" placeholder="Your AWS IoT thing name">
                                </div>
                            </div>
                            
                            <!-- Client Certificate -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Client Certificate:</label>
                                <div class="col-sm-10">
                                    <?php if ($client_cert_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('client_cert_upload')">Replace</button>
                                        <div id="client_cert_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_client_cert_file" accept=".crt,.pem">
                                            <small class="form-text text-muted">Upload a new client certificate (PEM format).</small>
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <div style="margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_client_cert_file" accept=".crt,.pem" required>
                                            <small class="form-text text-muted">Upload client certificate (PEM).</small>
                                        </div>
                                    <?php endif; ?>
                                    <input type="hidden" name="aws_client_cert" value="<?php echo $aws_client_cert_path; ?>">
                                </div>
                            </div>
                            
                            <!-- Private Key -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Private Key:</label>
                                <div class="col-sm-10">
                                    <?php if ($private_key_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('private_key_upload')">Replace</button>
                                        <div id="private_key_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_private_key_file" accept=".key,.pem">
                                            <small class="form-text text-muted">Upload a new private key (PEM).</small>
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <div style="margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_private_key_file" accept=".key,.pem" required>
                                            <small class="form-text text-muted">Upload private key (PEM).</small>
                                        </div>
                                    <?php endif; ?>
                                    <input type="hidden" name="aws_private_key" value="<?php echo $aws_private_key_path; ?>">
                                </div>
                            </div>
                            
                            <!-- Root CA Certificate -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Root CA Certificate:</label>
                                <div class="col-sm-10">
                                    <?php if ($ca_cert_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('ca_cert_upload')">Replace</button>
                                        <div id="ca_cert_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_ca_cert_file" accept=".crt,.pem">
                                            <small class="form-text text-muted">Upload a new root CA certificate (PEM).</small>
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <div style="margin-top:5px;">
                                            <input type="file" class="form-control-file" name="aws_ca_cert_file" accept=".crt,.pem" required>
                                            <small class="form-text text-muted">Upload root CA certificate (PEM).</small>
                                        </div>
                                    <?php endif; ?>
                                    <input type="hidden" name="aws_ca_cert" value="<?php echo $aws_ca_cert_path; ?>">
                                </div>
                            </div>
                            
                            <!-- TLS (always required for AWS) -->
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_tls_enable_aws" name="mqtt_tls_enable" <?php echo $aws_tls_checked; ?>>
                                        <label class="form-check-label">Enable TLS (required for AWS IoT Core)</label>
                                    </div>
                                    <small class="form-text text-muted">AWS IoT Core requires TLS. Keep this checked.</small>
                                </div>
                            </div>
                            <hr>
                        </div> <!-- end aws-settings -->
                        
                        <!-- ===== COMMON SETTINGS ===== -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">QoS Level:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="qos_level" name="qos_level">
                                    <option id="qos_level_0" value="0" <?php echo $chosen4; ?>>QoS 0 (At most once)</option>
                                    <option id="qos_level_1" value="1" <?php echo $chosen5; ?>>QoS 1 (At least once) </option>
                                    <option id="qos_level_2" value="2" <?php echo $chosen6; ?>>QoS 2 (Exactly once)</option>
                                </select>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Topic:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="mqtt_topic" name="mqtt_topic" maxlength="90" value="<?php echo $topic; ?>" placeholder="Enter topic to subscribe">
                            </div>
                        </div>
                        
                        <!-- Accepted Format Section (unchanged) -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Accepted Format</label>
                            <div class="col-sm-10">
                                <div class="json-note">
                                    <div class="format-header" style="cursor: pointer;" onclick="toggleFormatDetails()">
                                        <strong><i class="fas fa-file-code"></i> JSON Message Format</strong>
                                        <span class="size-limit-badge"><i class="fas fa-weight-hanging"></i> Max Size: 1 KB (1024 bytes)</span>
                                        <span id="toggleIcon" style="float: right; color: #007bff;">
                                            <i class="fas fa-chevron-down"></i> <span id="toggleText">Show details</span>
                                        </span>
                                    </div>
                                    
                                    <div id="formatDetails" style="display: none; margin-top: 15px;">
                                        <p class="mt-2 mb-2">The system accepts <strong>any JSON format</strong> (not restricted to a specific schema).</p>
                                        
                                        <div class="alert alert-warning mb-2" style="border-left: 4px solid #ffc107;">
                                            <strong><i class="fas fa-exclamation-triangle"></i> Size Limit:</strong>
                                            <p class="mb-0 mt-1">All JSON messages <strong>MUST NOT exceed 1 KB (1024 bytes)</strong>. Messages larger than this limit will be rejected.</p>
                                        </div>
                                        
                                        <p class="example-title"><strong>Example - GPIO Control Message:</strong></p>
                                        <p style="font-size: 0.9rem; color: #495057; margin: -0.5rem 0 0.5rem 0;">
                                            This message format controls relays via the GPIO protocol. Each character in the 
                                            <code>status</code> and <code>mask</code> strings represents an individual input (1-8, left to right).
                                        </p>
                                        <pre>
{
  "from": "192.168.1.100",
  "status": "10101010",
  "mask": "11111111"
}</pre>
                                        
                                        <p class="example-title"><strong>Example - Sensor Data Message (any other format):</strong></p>
                                        <pre>
{
  "temperature": 25.5,
  "humidity": 65,
  "sensor_id": "sensor_001",
  "unit": "celsius"
}</pre>
                                        
                                        <p class="example-title"><strong>Example - Heartbeat Message:</strong></p>
                                        <pre>
{
  "type": "heartbeat",
  "timestamp": 1234567890,
  "status": "online"
}</pre>
                                        
                                        <ul class="mt-3 mb-0">
                                            <li><strong>GPIO Control:</strong> If the JSON contains <code>from</code>, <code>status</code>, and <code>mask</code> fields, it will be processed for relay control</li>
                                            <li><strong>Other JSON:</strong> Any other JSON format is accepted, saved to database, and can be processed by the Conditional Logic Engine (CLE)</li>
                                            <li><strong>Size Limit:</strong> All JSON messages must be ≤ 1 KB (1024 bytes) - larger messages are rejected</li>
                                        </ul>
                                        
                                        <div class="info-box" style="margin-top: 15px;">
                                            <strong><i class="fas fa-external-link-alt"></i> For External Developers:</strong>
                                            <p class="mt-2 mb-0">
                                                If an external device or application connects to this MQTT system, please use the JSON format described above.
                                                <strong>Any valid JSON format is accepted</strong> as long as the total message size does not exceed <strong>1 KB (1024 bytes)</strong>.
                                                GPIO control messages must include the <code>from</code>, <code>status</code>, and <code>mask</code> fields as shown in the example.
                                            </p>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                    </form>
                </div>
            </div>
        </div>
    </div>
    
    <style>
        .json-note { background: #f8f9fa; padding: 15px; margin-top: 15px; border-radius: 4px; }
        .size-limit-badge { background: #dc3545; color: white; padding: 3px 8px; border-radius: 12px; font-size: 12px; margin-left: 10px; font-weight: normal; }
        .info-box { background: #e7f3ff; padding: 15px; border-radius: 4px; }
        pre { background: #fff; padding: 10px; border-radius: 4px; border: 1px solid #ddd; font-family: monospace; font-size: 13px; overflow-x: auto; }
        .example-title { font-weight: 600; margin-top: 10px; margin-bottom: 5px; color: #495057; }
        .format-header { user-select: none; transition: background-color 0.2s; }
        .format-header:hover { background-color: rgba(0, 123, 255, 0.05); margin: -5px; padding: 5px; border-radius: 4px; }
    </style>
    
<script>
    // Toggle format details
    function toggleFormatDetails() {
        var details = document.getElementById("formatDetails");
        var icon = document.getElementById("toggleIcon");
        var toggleText = document.getElementById("toggleText");
        if (details.style.display === "none" || details.style.display === "") {
            details.style.display = "block";
            icon.innerHTML = '<i class="fas fa-chevron-up"></i> <span id="toggleText">Show less</span>';
        } else {
            details.style.display = "none";
            icon.innerHTML = '<i class="fas fa-chevron-down"></i> <span id="toggleText">Show details</span>';
        }
    }

    // IP validation
    document.getElementById('broker_address').addEventListener('input', function() {
        const brokerAddress = document.getElementById('broker_address').value;
        const ipError = document.getElementById('ip_error');
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
        if (ipPattern.test(brokerAddress)) {
            ipError.style.display = 'none';
        } else {
            ipError.style.display = 'block';
        }
    });

    // Toggle login section
    document.addEventListener("DOMContentLoaded", function () {
        var checkbox = document.getElementById("mqtt_login");
        var loginDiv = document.getElementById("login");
        function toggleLoginDiv() {
            loginDiv.style.display = checkbox.checked ? "block" : "none";
        }
        toggleLoginDiv();
        checkbox.addEventListener("change", toggleLoginDiv);
    });

    // Toggle commands
    document.getElementById("toggleCommands").addEventListener("click", function(event) {
        event.preventDefault();
        var commandBlock = document.getElementById("commandBlock");
        if (commandBlock.style.display === "none") {
            commandBlock.style.display = "block";
        } else {
            commandBlock.style.display = "none";
        }
    });

    // Toggle TLS certificate section
    document.addEventListener("DOMContentLoaded", function () {
        var checkbox = document.getElementById("mqtt_tls_enable");
        var certificateDiv = document.getElementById("certificate");
        function toggleCertificateDiv() {
            certificateDiv.style.display = checkbox.checked ? "block" : "none";
        }
        toggleCertificateDiv();
        checkbox.addEventListener("change", toggleCertificateDiv);
    });

    // Enable/disable fields based on 'Enable'
    const mqttSubEnable = document.getElementById('mqtt_sub_enable');
    const mqttbrokeraddress = document.getElementById('broker_address');
    const mqttsubport = document.getElementById('mqtt_sub_port');
    const mqttlogin = document.getElementById('mqtt_login');
    const loginusername = document.getElementById('login_username');
    const loginpassword = document.getElementById('login_password');
    const clientid = document.getElementById('client_id'); 
    const mqtttlsenable = document.getElementById('mqtt_tls_enable');
    const qoslevel = document.getElementById('qos_level');
    const mqtttopic = document.getElementById('mqtt_topic');
    
    function toggleSelect() {
        var disabled = !mqttSubEnable.checked;
        mqttbrokeraddress.disabled = disabled;
        mqttsubport.disabled = disabled;
        mqttlogin.disabled = disabled;
        loginusername.disabled = disabled;
        loginpassword.disabled = disabled;
        clientid.disabled = disabled;
        mqtttlsenable.disabled = disabled;
        qoslevel.disabled = disabled;
        mqtttopic.disabled = disabled;
        // Also disable AWS fields (they are inside aws-settings)
        document.querySelectorAll('#aws-settings input, #aws-settings select').forEach(el => el.disabled = disabled);
    }
    mqttSubEnable.addEventListener('change', toggleSelect);
    document.addEventListener('DOMContentLoaded', toggleSelect);

    // Toggle between General and AWS
    document.addEventListener("DOMContentLoaded", function() {
        const brokerTypeSelect = document.getElementById('broker_type');
        const generalSettings = document.getElementById('general-settings');
        const awsSettings = document.getElementById('aws-settings');
        const tlsCheckboxGeneral = document.getElementById('mqtt_tls_enable');
        const tlsCheckboxAWS = document.getElementById('mqtt_tls_enable_aws');

        function toggleSettings() {
            if (brokerTypeSelect.value === 'aws') {
                generalSettings.style.display = 'none';
                awsSettings.style.display = 'block';
                // Force TLS on for AWS
                tlsCheckboxAWS.checked = true;
                tlsCheckboxAWS.disabled = false;
                tlsCheckboxGeneral.disabled = true;
                // Disable general TLS checkbox (it's hidden anyway)
            } else {
                generalSettings.style.display = 'block';
                awsSettings.style.display = 'none';
                tlsCheckboxGeneral.disabled = false;
                tlsCheckboxAWS.disabled = true;
            }
        }
        toggleSettings();
        brokerTypeSelect.addEventListener('change', toggleSettings);
    });

    // Toggle upload fields for AWS certificates
    function toggleUpload(elementId) {
        var el = document.getElementById(elementId);
        if (el) {
            el.style.display = (el.style.display === 'none' || el.style.display === '') ? 'block' : 'none';
        }
    }
</script>

<?php $con->close(); ?>    
<?php require '_assets/includes/foot-include.php'; ?>