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

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fetch configuration including new AWS columns
$query1 = "SELECT * FROM mqtt_pub_conf";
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

?>

<?php
    function statusMessage($file, $name) {
        if (file_exists($file)) {
            return "<span style='color: green;'>** $name is present</span>";
        } else {
            return "<span style='color: red;'>* $name is not present</span>";
        }
    }
    
    $ca_crt_presence = statusMessage('/etc/ssl/mqtt/certs/ca.crt', 'CA certificate');
    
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
    if (empty($aws_tls_checked) && $broker_type == 'aws') {
        $aws_tls_checked = 'checked="checked"';
    }
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>MQTT Publisher</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">
                MQTT Publisher
                <!-- Help link to manual -->
                <a href="manual.php?page=mqtt.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <!-- Feature Description Box -->
            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">This service reads the device's input analog value and publishes them to the MQTT network with the specified topic. Subscribers on the network can receive real-time value updates of the device's analog inputs.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Messages are published periodically and immediately when analog input value change.</small></p>
            </div>
            
            <div id="error_message_mqtt_pub" class="error_message">
                <p>
                    <?php 
                        $error_message_mqtt_pub = $_SESSION['error_message'];
                        echo $error_message_mqtt_pub;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_pub" class="success_message">
                <p>
                    <?php 
                        $success_message_mqtt_pub = $_SESSION['success_message'];
                        echo $success_message_mqtt_pub;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            <!-- form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-mqtt-pub.php" method="post" enctype="multipart/form-data">
                        <!-- first section -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="mqtt_pub_enable" name="mqtt_pub_enable" <?php echo $checked1; ?>>
                                    <label class="form-check-label">
                                        Enable MQTT Publisher 
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Broker Type Dropdown -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Broker Type:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="broker_type" name="broker_type">
                                    <option value="general" <?php echo ($broker_type == 'general') ? 'selected' : ''; ?>>MQTT Broker</option>
                                    <option value="aws" <?php echo ($broker_type == 'aws') ? 'selected' : ''; ?>>AWS IoT Core</option>
                                </select>
                            </div>
                        </div>
                        
                        <!-- ===== AWS IOT CORE SETUP GUIDE ===== -->
                        <div id="aws-setup-guide" style="display:none;" class="mb-4">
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
                                                    <div class="col-md-6">
                                                        <span class="badge badge-secondary mr-1">1</span> Create a Thing in AWS console, and get a AWS Endpoint.<br>
                                                        <span class="badge badge-secondary mr-1">2</span> Download certificates (client.crt, client.key, root-CA.crt), and Upload certificates below<br>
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
                                    <input type="number" class="form-control" id="mqtt_pub_port" name="mqtt_pub_port" value="<?php echo $port; ?>" min="0" max="65535">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Publisher Unique ID:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="client_id" name="client_id" maxlength="50" value="<?php echo $client_id; ?>" placeholder="Enter publisher unique ID">
                                </div>
                            </div>
                            <hr>                        
                            
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_login" name="mqtt_login" <?php echo $checked2; ?>>
                                        <label class="form-check-label">
                                            Login Broker 
                                        </label>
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
                                        <label class="form-check-label">
                                            Enable MQTT TLS 
                                        </label>
                                    </div>
                                </div>
                            </div>
                            <div id="certificate">
                                <div class="form-group row mb-0">
                                    <div class="col-sm-2"> <label>CA Certificate:</label> </div>
                                    <div class="col-sm-10"> <label> <?php echo $ca_crt_presence; ?> </label> </div>
                                
                                    <div class="col-sm-2"></div>
                                    <div class="col-sm-10 alert alert-info alert-dismissible" style="max-width: 800px; border-left: 4px solid #17a2b8;">
                                        <strong><i class="fas fa-info-circle"></i> MQTT TLS Certificate Setup</strong>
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
                                    <small class="form-text text-muted">This will be used as the MQTT client ID.</small>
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
                                <input type="text" class="form-control" id="mqtt_topic" name="mqtt_topic" maxlength="90" value="<?php echo $topic; ?>" placeholder="Enter topic to publish">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Message Format:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" value="JSON (Fixed Format)" readonly disabled>
                                <small class="form-text text-muted">Messages are published in JSON format with 'from', 'status', and 'mask' fields</small>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2"></label>
                            <div class="col-sm-10" style="max-width: 800px;">
                                <label>Example Format:</label>
                                <pre id="formatExample" style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9;">{
  "source": "192.168.1.212",
  "AI1": "01.234",
  "AI2": "12.345",
  "AI3": "03.456",
  "AI4": "23.567"
}</pre>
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
    
<script>
    document.getElementById('broker_address').addEventListener('input', function() {
        const brokerAddress = document.getElementById('broker_address').value;
        const ipError = document.getElementById('ip_error');
        
        // Regular expression for validating an IP address
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;

        // Check if the input matches the IP address pattern
        if (ipPattern.test(brokerAddress)) {
            ipError.style.display = 'none';  // Hide the error message if valid
        } else {
            ipError.style.display = 'block'; // Show the error message if invalid
        }
    });
</script>    

<script>
document.addEventListener("DOMContentLoaded", function () {
    var checkbox = document.getElementById("mqtt_login");
    var loginDiv = document.getElementById("login");

    function toggleLoginDiv() {
        loginDiv.style.display = checkbox.checked ? "block" : "none";
    }

    // Initialize the visibility based on the initial state of the checkbox
    toggleLoginDiv();

    // Add event listener to update visibility when checkbox is toggled
    checkbox.addEventListener("change", toggleLoginDiv);
});

document.getElementById("toggleCommands").addEventListener("click", function(event) {
        event.preventDefault();
        var commandBlock = document.getElementById("commandBlock");
        if (commandBlock.style.display === "none") {
            commandBlock.style.display = "block";
        } else {
            commandBlock.style.display = "none";
        }
    });
</script>

<script>
document.addEventListener("DOMContentLoaded", function () {
    var checkbox = document.getElementById("mqtt_tls_enable");
    var certificateDiv = document.getElementById("certificate");

    function toggleCertificateDiv() {
        certificateDiv.style.display = checkbox.checked ? "block" : "none";
    }

    // Initialize the visibility based on the initial state of the checkbox
    toggleCertificateDiv();

    // Add event listener to update visibility when checkbox is toggled
    checkbox.addEventListener("change", toggleCertificateDiv);
});
</script>

<script>
        const mqttPubEnable         = document.getElementById('mqtt_pub_enable');
        const mqttbrokeraddress     = document.getElementById('broker_address');
        const mqttsubport           = document.getElementById('mqtt_pub_port');
        const mqttlogin             = document.getElementById('mqtt_login');
        const loginusername         = document.getElementById('login_username');
        const loginpassword         = document.getElementById('login_password');
        const clientid              = document.getElementById('client_id'); 
        const mqtttlsenable         = document.getElementById('mqtt_tls_enable');
        const qoslevel              = document.getElementById('qos_level');
        const mqtttopic             = document.getElementById('mqtt_topic');
        
        function toggleSelect() {
            var disabled = !mqttPubEnable.checked;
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
        
        // Add event listeners to all radio buttons
        mqttPubEnable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>

<!-- NEW: Toggle between General and AWS settings -->
<script>
document.addEventListener("DOMContentLoaded", function() {
    const brokerTypeSelect = document.getElementById('broker_type');
    const generalSettings = document.getElementById('general-settings');
    const awsSettings = document.getElementById('aws-settings');
    const awsSetupGuide = document.getElementById('aws-setup-guide');
    const tlsCheckboxGeneral = document.getElementById('mqtt_tls_enable');
    const tlsCheckboxAWS = document.getElementById('mqtt_tls_enable_aws');

    function toggleSettings() {
        if (brokerTypeSelect.value === 'aws') {
            generalSettings.style.display = 'none';
            awsSettings.style.display = 'block';
            awsSetupGuide.style.display = 'block';
            // Force TLS on for AWS
            tlsCheckboxAWS.checked = true;
            tlsCheckboxAWS.disabled = false;
            tlsCheckboxGeneral.disabled = true;
        } else {
            generalSettings.style.display = 'block';
            awsSettings.style.display = 'none';
            awsSetupGuide.style.display = 'none';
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