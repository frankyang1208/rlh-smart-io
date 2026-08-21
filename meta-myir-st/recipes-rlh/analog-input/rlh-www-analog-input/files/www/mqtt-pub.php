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

// Fetch configuration including new Azure columns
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

// ----- NEW: Azure settings -----
$azure_iot_hostname        = $row1['azure_iot_hostname'] ?? '';
$azure_device_id           = $row1['azure_device_id'] ?? '';
$azure_sas_token           = $row1['azure_sas_token'] ?? '';
$azure_eventgrid_namespace = $row1['azure_eventgrid_namespace'] ?? '';
$azure_eventgrid_client_id = $row1['azure_eventgrid_client_id'] ?? '';
$azure_eventgrid_client_cert = $row1['azure_eventgrid_client_cert'] ?? '';
$azure_eventgrid_private_key = $row1['azure_eventgrid_private_key'] ?? '';
$azure_eventgrid_ca_cert     = $row1['azure_eventgrid_ca_cert'] ?? '';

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

// Azure Event Grid certificate checks (same paths)
$azure_eg_dir = '/etc/ssl/mqtt/certs/azure/';
$azure_eg_client_cert_path = $azure_eg_dir . 'client.crt';
$azure_eg_private_key_path = $azure_eg_dir . 'client.key';
$azure_eg_ca_cert_path     = $azure_eg_dir . 'root-CA.crt';

$azure_eg_client_cert_exists = file_exists($azure_eg_client_cert_path);
$azure_eg_private_key_exists = file_exists($azure_eg_private_key_path);
$azure_eg_ca_cert_exists     = file_exists($azure_eg_ca_cert_path);

$aws_tls_checked = ($tls == 1) ? 'checked="checked"' : '';
if (empty($aws_tls_checked) && $broker_type == 'aws') {
    $aws_tls_checked = 'checked="checked"';
}

require '_assets/includes/head-include.php'; 
?>
<title>MQTT Publisher</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">
                MQTT Publisher
                <a href="manual.php?page=mqtt-pub.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <!-- Feature Description -->
            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">This service reads the device's input states (GPIO pins) and publishes them to the MQTT network with the specified topic. Subscribers on the network can receive real-time status updates of the device's inputs.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Messages are published periodically and immediately when input states change.</small></p>
            </div>
            
            <div id="error_message_mqtt_pub" class="error_message">
                <p>
                    <?php 
                        echo $_SESSION['error_message'] ?? '';
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_pub" class="success_message">
                <p>
                    <?php 
                        echo $_SESSION['success_message'] ?? '';
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-mqtt-pub.php" method="post" enctype="multipart/form-data">
                        <!-- Enable checkbox -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="mqtt_pub_enable" name="mqtt_pub_enable" <?php echo $checked1; ?>>
                                    <label class="form-check-label">Enable MQTT Publisher</label>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Broker Type Dropdown -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Broker Type:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="broker_type" name="broker_type">
                                    <option value="general" <?php echo ($broker_type == 'general') ? 'selected' : ''; ?>>General MQTT Broker</option>
                                    <option value="aws" <?php echo ($broker_type == 'aws') ? 'selected' : ''; ?>>AWS IoT Core</option>
                                    <option value="azure_iot" <?php echo ($broker_type == 'azure_iot') ? 'selected' : ''; ?>>Azure IoT Hub</option>
                                    <option value="azure_eventgrid" <?php echo ($broker_type == 'azure_eventgrid') ? 'selected' : ''; ?>>Azure Event Grid MQTT</option>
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
                            
                            <!-- TLS checkbox for General (no name, only for UI) -->
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_tls_enable_general" <?php echo $checked3; ?>>
                                        <label class="form-check-label">Enable MQTT TLS</label>
                                    </div>
                                </div>
                            </div>
                            <div id="certificate">
                                <div class="form-group row mb-0">
                                    <div class="col-sm-2"> <label>CA Certificate:</label> </div>
                                    <div class="col-sm-10"> <label> <?php echo statusMessage($ca_crt_path, 'CA certificate'); ?> </label> </div>
                                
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
                                            <input type="file" class="form-control-file" name="aws_client_cert_file" accept=".crt,.pem" >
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
                                            <input type="file" class="form-control-file" name="aws_private_key_file" accept=".key,.pem">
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
                                            <input type="file" class="form-control-file" name="aws_ca_cert_file" accept=".crt,.pem">
                                            <small class="form-text text-muted">Upload root CA certificate (PEM).</small>
                                        </div>
                                    <?php endif; ?>
                                    <input type="hidden" name="aws_ca_cert" value="<?php echo $aws_ca_cert_path; ?>">
                                </div>
                            </div>
                            
                            <!-- TLS checkbox for AWS (no name, only UI) -->
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="mqtt_tls_enable_aws" <?php echo $aws_tls_checked; ?>>
                                        <label class="form-check-label">Enable TLS (required for AWS IoT Core)</label>
                                    </div>
                                    <small class="form-text text-muted">AWS IoT Core requires TLS. Keep this checked.</small>
                                </div>
                            </div>
                            <hr>
                        </div> <!-- end aws-settings -->
                        
                        <!-- ===== AZURE IOT HUB SETTINGS ===== -->
                        <div id="azure-iot-settings" style="display:none;">
                            <div class="alert alert-info" style="border-left:4px solid #0078d4;">
                                <i class="fab fa-microsoft"></i> <strong>Azure IoT Hub MQTT</strong><br>
                                Connect your device using the MQTT protocol. Follow the official guide:
                                <a href="https://learn.microsoft.com/en-us/azure/iot-hub/iot-mqtt-connect-to-iot-hub?utm_source=chatgpt.com" target="_blank">
                                    Communicate with an IoT hub using the MQTT protocol
                                </a>.
                                <br><small class="text-muted">Authentication uses a <strong>Shared Access Signature (SAS)</strong> token. Use the IoT Hub hostname, device ID, and a generated SAS token.</small>
                            </div>
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">IoT Hub Hostname:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="azure_iot_hostname" name="azure_iot_hostname"
                                           value="<?php echo htmlspecialchars($azure_iot_hostname); ?>" placeholder="your-hub.azure-devices.net">
                                    <small class="form-text text-muted">Found in the Azure portal → IoT Hub → Overview.</small>
                                </div>
                            </div>
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Device ID:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="azure_device_id" name="azure_device_id"
                                           value="<?php echo htmlspecialchars($azure_device_id); ?>" placeholder="my-device">
                                </div>
                            </div>
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">SAS Token:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="azure_sas_token" name="azure_sas_token"
                                           value="<?php echo htmlspecialchars($azure_sas_token); ?>" placeholder="SharedAccessSignature sr=...">
                                    <small class="form-text text-muted">
                                        Generate with 
                                        <code>az iot hub generate-sas-token --device-id &lt;device&gt; --hub-name &lt;hub&gt;</code>
                                        or from the Azure portal. See the link above for details.
                                    </small>
                                </div>
                            </div>
                            <!-- TLS always enabled (no checkbox, will be handled by JS) -->
                            <!-- CA certificate upload (same as general) -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">CA Certificate:</label>
                                <div class="col-sm-10">
                                    <?php if ($ca_crt_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('azure_iot_ca_upload')">Replace</button>
                                        <div id="azure_iot_ca_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="general_ca_cert_file" accept=".crt,.pem">
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <input type="file" class="form-control-file" name="general_ca_cert_file" accept=".crt,.pem">
                                    <?php endif; ?>
                                    <small class="form-text text-muted">Upload the Baltimore CyberTrust Root or DigiCert Global Root (PEM) – often required for Azure.</small>
                                </div>
                            </div>
                            <hr>
                        </div>
                        
                        <!-- ===== AZURE EVENT GRID MQTT SETTINGS ===== -->
                        <div id="azure-eventgrid-settings" style="display:none;">
                            <div class="alert alert-info" style="border-left:4px solid #0078d4;">
                                <i class="fab fa-microsoft"></i> <strong>Azure Event Grid MQTT</strong><br>
                                Uses <strong>X.509 client certificates</strong> (mTLS). Follow the 
                                <a href="https://learn.microsoft.com/en-us/azure/event-grid/mqtt-publish-and-subscribe-portal" target="_blank">official guide</a>.
                            </div>
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Namespace Hostname:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="azure_eventgrid_namespace" name="azure_eventgrid_namespace"
                                           value="<?php echo htmlspecialchars($azure_eventgrid_namespace); ?>" placeholder="your-namespace.region-1.ts.eventgrid.azure.net">
                                </div>
                            </div>
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Client ID:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="azure_eventgrid_client_id" name="azure_eventgrid_client_id"
                                           value="<?php echo htmlspecialchars($azure_eventgrid_client_id); ?>" placeholder="my-mqtt-client">
                                    <small class="form-text text-muted">Must match the client ID registered in Event Grid.</small>
                                </div>
                            </div>
                            <!-- Client Certificate -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Client Certificate:</label>
                                <div class="col-sm-10">
                                    <?php if ($azure_eg_client_cert_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('azure_eg_client_upload')">Replace</button>
                                        <div id="azure_eg_client_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="azure_eventgrid_client_cert_file" accept=".crt,.pem">
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <input type="file" class="form-control-file" name="azure_eventgrid_client_cert_file" accept=".crt,.pem">
                                    <?php endif; ?>
                                    <input type="hidden" name="azure_eventgrid_client_cert" value="<?php echo $azure_eg_client_cert_path; ?>">
                                </div>
                            </div>
                            <!-- Private Key -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Private Key:</label>
                                <div class="col-sm-10">
                                    <?php if ($azure_eg_private_key_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('azure_eg_key_upload')">Replace</button>
                                        <div id="azure_eg_key_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="azure_eventgrid_private_key_file" accept=".key,.pem">
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <input type="file" class="form-control-file" name="azure_eventgrid_private_key_file" accept=".key,.pem">
                                    <?php endif; ?>
                                    <input type="hidden" name="azure_eventgrid_private_key" value="<?php echo $azure_eg_private_key_path; ?>">
                                </div>
                            </div>
                            <!-- Root CA Certificate -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Root CA Certificate:</label>
                                <div class="col-sm-10">
                                    <?php if ($azure_eg_ca_cert_exists): ?>
                                        <span style="color: green;">✔ Available</span>
                                        <button type="button" class="btn btn-sm btn-outline-secondary ml-2" onclick="toggleUpload('azure_eg_ca_upload')">Replace</button>
                                        <div id="azure_eg_ca_upload" style="display:none; margin-top:5px;">
                                            <input type="file" class="form-control-file" name="azure_eventgrid_ca_cert_file" accept=".crt,.pem">
                                        </div>
                                    <?php else: ?>
                                        <span style="color: red;">✘ Not available</span>
                                        <input type="file" class="form-control-file" name="azure_eventgrid_ca_cert_file" accept=".crt,.pem">
                                        <small class="form-text text-muted">Optional – if not provided, system default CA bundle will be used.</small>
                                    <?php endif; ?>
                                    <input type="hidden" name="azure_eventgrid_ca_cert" value="<?php echo $azure_eg_ca_cert_path; ?>">
                                </div>
                            </div>
                            <!-- TLS always enabled (no checkbox, handled by JS) -->
                            <hr>
                        </div>
                        
                        <!-- ===== SINGLE HIDDEN FIELD FOR TLS (submitted value) ===== -->
                        <input type="hidden" id="mqtt_tls_enable_hidden" name="mqtt_tls_enable" value="<?php echo $tls; ?>">
                        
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
                                <small class="form-text text-muted">Messages are published in JSON format with 'source', 'AI1', ... ,'AI4' fields</small>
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
        </div>
    </div>
    
    <style>
        pre { background: #fff; padding: 10px; border-radius: 4px; border: 1px solid #ddd; font-family: monospace; font-size: 13px; overflow-x: auto; }
    </style>
    
<script>
document.addEventListener("DOMContentLoaded", function() {
    var brokerType = document.getElementById('broker_type');
    var generalDiv = document.getElementById('general-settings');
    var awsDiv = document.getElementById('aws-settings');
    var azureIotDiv = document.getElementById('azure-iot-settings');
    var azureEgDiv = document.getElementById('azure-eventgrid-settings');
    var tlsGeneral = document.getElementById('mqtt_tls_enable_general');
    var tlsAWS = document.getElementById('mqtt_tls_enable_aws');
    var enableCheck = document.getElementById('mqtt_pub_enable');
    var hiddenTls = document.getElementById('mqtt_tls_enable_hidden');

    // ---- Update hidden TLS value ----
    function updateTlsValue() {
        var type = brokerType.value;
        var tls = 0;
        if (type === 'general') {
            tls = tlsGeneral && tlsGeneral.checked ? 1 : 0;
        } else if (type === 'aws') {
            tls = tlsAWS && tlsAWS.checked ? 1 : 0;
        } else if (type === 'azure_iot' || type === 'azure_eventgrid') {
            tls = 1;  // Azure always requires TLS
        }
        hiddenTls.value = tls;
    }

    // ---- Toggle visibility of sections and TLS controls ----
    function toggleSettings() {
        if (!brokerType) return;
        var type = brokerType.value;

        generalDiv.style.display = 'none';
        awsDiv.style.display = 'none';
        azureIotDiv.style.display = 'none';
        azureEgDiv.style.display = 'none';

        if (type === 'general') {
            generalDiv.style.display = 'block';
            tlsGeneral.disabled = false;
            tlsAWS.disabled = true;
            // Show certificate section based on TLS checkbox
            var certDiv = document.getElementById('certificate');
            if (certDiv) {
                certDiv.style.display = tlsGeneral.checked ? 'block' : 'none';
            }
        } else if (type === 'aws') {
            awsDiv.style.display = 'block';
            tlsAWS.checked = true;
            tlsAWS.disabled = false;
            tlsGeneral.disabled = true;
        } else if (type === 'azure_iot') {
            azureIotDiv.style.display = 'block';
            tlsGeneral.disabled = true;
            tlsAWS.disabled = true;
        } else if (type === 'azure_eventgrid') {
            azureEgDiv.style.display = 'block';
            tlsGeneral.disabled = true;
            tlsAWS.disabled = true;
        }

        updateTlsValue();
    }

    // ---- Login toggle ----
    var loginCheck = document.getElementById('mqtt_login');
    var loginDiv = document.getElementById('login');
    if (loginCheck && loginDiv) {
        function toggleLogin() {
            loginDiv.style.display = loginCheck.checked ? 'block' : 'none';
        }
        toggleLogin();
        loginCheck.addEventListener('change', toggleLogin);
    }

    // ---- General TLS checkbox ----
    if (tlsGeneral) {
        tlsGeneral.addEventListener('change', function() {
            var certDiv = document.getElementById('certificate');
            if (certDiv && brokerType.value === 'general') {
                certDiv.style.display = tlsGeneral.checked ? 'block' : 'none';
            }
            updateTlsValue();
        });
    }

    // ---- AWS TLS checkbox ----
    if (tlsAWS) {
        tlsAWS.addEventListener('change', updateTlsValue);
    }

    // ---- Broker type change ----
    brokerType.addEventListener('change', function() {
        toggleSettings();
    });

    // ---- Enable checkbox (for completeness) ----
    if (enableCheck) {
        enableCheck.addEventListener('change', toggleSettings);
    }

    // ---- Initial setup ----
    toggleSettings();

    // ---- IP validation ----
    var ipInput = document.getElementById('broker_address');
    var ipError = document.getElementById('ip_error');
    if (ipInput && ipError) {
        ipInput.addEventListener('input', function() {
            var pattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
            ipError.style.display = pattern.test(this.value) ? 'none' : 'block';
        });
    }

    // ---- Toggle upload fields ----
    window.toggleUpload = function(elementId) {
        var el = document.getElementById(elementId);
        if (el) el.style.display = (el.style.display === 'none' || el.style.display === '') ? 'block' : 'none';
    };
});
</script>

<?php $con->close(); ?>    
<?php require '_assets/includes/foot-include.php'; ?>