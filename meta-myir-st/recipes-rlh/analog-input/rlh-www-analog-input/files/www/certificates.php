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

?>

<?php require '_assets/includes/head-include.php'; ?>
    <script>
        function showPopup(message) {
            alert(message);
        }
        
        function submitForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
            
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    if (response.message) {
                        showPopup(response.message); // Show the single message
                    }  else {
                        // Loop through the response array and show each message in a popup
                        response.forEach(item => {
                            let fullmessage ="File " + item.filename + ": " + item.message;
                            showPopup(fullmessage);  // Call showPopup for each message
                        });
                    }
                } else {
                    showPopup("Upload failed. Server error.");
                }
            };
            
            xhr.onerror = function () {
                showPopup("Upload failed. Network error.");
            };
            
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
        
        function submitSelfForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
            
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    showPopup(response.message);
                } else {
                    showPopup("Self-signed certificate failed to generate. Server error.");
                }
            };
            
            xhr.onerror = function () {
                showPopup("Self-signed certificate failed to generate. Network error.");
            };
            
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
        
        function submitDeleteForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
            
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    showPopup(response.message);
                } else {
                    showPopup("Request to delete certificate failed. Server error.");
                }
            };
            
            xhr.onerror = function () {
                showPopup("Request to delete certificate failed. Server error.");
            };
            
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
        
        // Function to show/hide MQTT note in Generate section
        function checkMqttGenerate() {
            var mqttGenerate = document.getElementById('mqtt');
            var brokerGenerate = document.getElementById('broker');
            var mqttNoteGenerate = document.getElementById('mqttNoteGenerate');
            
            if ((mqttGenerate && mqttGenerate.checked) || (brokerGenerate && brokerGenerate.checked)) {
                mqttNoteGenerate.style.display = 'block';
            } else {
                mqttNoteGenerate.style.display = 'none';
            }
        }
        
        // Function to show/hide MQTT note in Upload section
        function checkMqttUpload() {
            var mqttUpload = document.getElementById('mqtt1');
            var brokerUpload = document.getElementById('broker1');
            var mqttNoteUpload = document.getElementById('mqttNoteUpload');
            
            if ((mqttUpload && mqttUpload.checked) || (brokerUpload && brokerUpload.checked)) {
                mqttNoteUpload.style.display = 'block';
            } else {
                mqttNoteUpload.style.display = 'none';
            }
        }
        
        // Function to show/hide MQTT note in Delete section
        function checkMqttDelete() {
            var mqttDelete = document.getElementById('mqtt2');
            var brokerDelete = document.getElementById('broker2');
            var mqttNoteDelete = document.getElementById('mqttNoteDelete');
            
            if ((mqttDelete && mqttDelete.checked) || (brokerDelete && brokerDelete.checked)) {
                mqttNoteDelete.style.display = 'block';
            } else {
                mqttNoteDelete.style.display = 'none';
            }
        }
    </script>    
        
    <script>
        document.addEventListener('DOMContentLoaded', function() {
            document.getElementById('cert_file').addEventListener('change', function() {
                const fileList = document.getElementById('fileList');
                fileList.innerHTML = ''; // Clear the file list
                
                // Loop through each selected file and add the name to the list
                Array.from(this.files).forEach(file => {
                    const fileItem = document.createElement('div');
                    fileItem.textContent = file.name;
                    fileList.appendChild(fileItem);
                });
            });
            
            // Generate section event listeners
            var mqttGenerate = document.getElementById('mqtt');
            var brokerGenerate = document.getElementById('broker');
            if (mqttGenerate) mqttGenerate.addEventListener('change', checkMqttGenerate);
            if (brokerGenerate) brokerGenerate.addEventListener('change', checkMqttGenerate);
            checkMqttGenerate();
            
            // Upload section event listeners
            var mqttUpload = document.getElementById('mqtt1');
            var brokerUpload = document.getElementById('broker1');
            if (mqttUpload) mqttUpload.addEventListener('change', checkMqttUpload);
            if (brokerUpload) brokerUpload.addEventListener('change', checkMqttUpload);
            checkMqttUpload();
            
            // Delete section event listeners
            var mqttDelete = document.getElementById('mqtt2');
            var brokerDelete = document.getElementById('broker2');
            if (mqttDelete) mqttDelete.addEventListener('change', checkMqttDelete);
            if (brokerDelete) brokerDelete.addEventListener('change', checkMqttDelete);
            checkMqttDelete();
        });
    </script>
        
<?php
function checkCertificates($paths, $message) {
    foreach ($paths as $path) {
        if (!file_exists($path)) {
            return "<span style='color: red;'>⚠️ $message are not present</span>";
        }
    }
    return "<span style='color: green;'>✅ $message are present</span>";
}

function checkOpcuaTrustlist() {
    $trustlist_dir = '/etc/ssl/opcua/certs/trustlist/';
    
    // Check if directory exists and is readable
    if (!is_dir($trustlist_dir) || !is_readable($trustlist_dir)) {
        return "<span style='color: red;'>⚠️ OPCUA trustlist directory not accessible</span>";
    }
    
    // Scan directory for .der files
    $der_files = glob($trustlist_dir . '*.der');
    
    // Check if any .der files exist
    if (empty($der_files)) {
        return "<span style='color: red;'>⚠️ OPCUA trustlist has no valid .der certificates</span>";
    }
    
    // Verify each file is valid and readable
    $valid_files = 0;
    foreach ($der_files as $file) {
        if (is_file($file) && is_readable($file) && filesize($file) > 0) {
            $valid_files++;
        }
    }
    
    if ($valid_files > 0) {
        return "<span style='color: green;'>✅ OPCUA trustlist has " . $valid_files . " valid .der certificate(s)</span>";
    } else {
        return "<span style='color: red;'>⚠️ OPCUA trustlist has no valid .der certificates</span>";
    }
}

$https_presence = checkCertificates(
    ['/etc/nginx/certs/ca.crt', '/etc/nginx/certs/server.crt', '/etc/nginx/certs/server.key'], 
    'HTTPS server certificates'
);

$input_presence = checkCertificates(
    ['/etc/ssl/input/certs/ca.crt', '/etc/ssl/input/certs/client.crt', '/etc/ssl/input/certs/client.key'],
    'TCP/TLS Tunnel certificates'
);

$dnp_presence = checkCertificates(
    ['/etc/ssl/dnp/certs/ca.crt', '/etc/ssl/dnp/certs/server.crt', '/etc/ssl/dnp/certs/server.key'], 
    'DNP Outstation (server) certificates'
);

$radius_presence = checkCertificates(
    ['/etc/ssl/radius/certs/ca.crt', '/etc/ssl/radius/certs/client.crt', '/etc/ssl/radius/certs/client.key'], 
    'Radius Client certificates'
);

$wpa_presence_client = checkCertificates(
    ['/etc/ssl/supplicant/certs/client.crt', '/etc/ssl/supplicant/certs/client.key', '/etc/ssl/supplicant/certs/ca.crt'], 
    '802.1x Supplicant certificates'
);

$mqtt_publisher_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/ca.crt'], 
    'MQTT Publisher CA certificate'
);

$mqtt_broker_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/broker-server.crt', '/etc/ssl/mqtt/certs/server.key', '/etc/ssl/mqtt/certs/ca.crt'], 
    'MQTT Broker certificates'
);

$opcua_server_presence = checkCertificates(
    ['/etc/ssl/opcua/certs/server_cert.der', '/etc/ssl/opcua/certs/server_key.der'], 
    'OPCUA server certificates (server_cert.der/server_key.der)'
);

// Check OPCUA trustlist for any valid .der files
$opcua_trustlist_presence = checkOpcuaTrustlist();

// ===============================
// DDS Security (OpenDDS format)
// ===============================

$dds_publisher_presence = checkCertificates(
    [
        '/etc/ssl/dds/certs/identity_ca_cert.pem',
        '/etc/ssl/dds/certs/permissions_ca_cert.pem',
        '/etc/ssl/dds/certs/publisher_part_cert.pem',
        '/etc/ssl/dds/certs/publisher_part_private_key.pem',
        '/etc/ssl/dds/certs/governance_signed.p7s',
        '/etc/ssl/dds/certs/permissions_publisher_signed.p7s'
    ],
    'DDS publisher artifacts'
);

?>

    
<title>Certs Management</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Certs Management 
            <!-- Help link to manual -->
                <a href="manual.php?page=certificate.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="success_message" class="success_message">
                <p>
                    <?php 
                        $success_message_self = $_SESSION['success_message_self'];
                        echo $success_message_self;
                        unset($_SESSION['success_message_self']);
                    ?>
                </p>
            </div>
            <div id="success_message_upload" class="success_message">
                <p>
                    <?php 
                        $success_message_upload = $_SESSION['success_message_upload'];
                        echo $success_message_upload;
                        unset($_SESSION['success_message_upload']);
                    ?>
                </p>
            </div>
            <div class="card mb-4 p-3">
                <h3 class="font-weight-bold">Certificate Files Status:</h3>
                <ul class="list-unstyled ml-3">
                    <li><?php echo $https_presence; ?></li>
                    <li><?php echo $input_presence; ?></li>
                    <li><?php echo $dnp_presence; ?></li>
                    <li><?php echo $radius_presence; ?></li>
                    <li><?php echo $wpa_presence_client; ?></li>
                    <li><?php echo $mqtt_publisher_presence; ?></li> 
                    <li><?php echo $mqtt_broker_presence; ?></li>
                    <li><?php echo $dds_publisher_presence; ?></li>
                    <li><?php echo $opcua_server_presence; ?></li>
                    <li><?php echo $opcua_trustlist_presence; ?></li>
                </ul>
            </div>
            
            <div class="card mb-4 top_margin"> 
                <div><b><h3>Download Certificates</h3></b></div>
                <div class="card-footer bg-white">
                    <form method="post" action="_assets/admin/admin-download-certs.php"> 
                        <div>
                            <button type="submit" id="download_file_button" class="btn btn-primary btn-lg">Download</button>
                        </div>      
                    </form>
                </div>
            </div>    
            
            <div class="card mb-4 top_margin">    
                <div><b><h3>Self-signed Certificate Generate</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-self-signed.php" method="post" onsubmit="return submitSelfForm(this);"> 
                        <div>
                            <input type="submit" class="btn btn-primary btn-lg" value="Generate" name="selfgenerate" id="upload_key_button">
                        </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server" name="https_server" >
                            <label class="form-check-label" for="https_server">
                                HTTPS (Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client" name="input_tls_client" >
                            <label class="form-check-label" for="input_tls_client">
                                TCP/TLS Tunnel (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server" name="dnp_tls_server" >
                            <label class="form-check-label" for="dnp_tls_server">
                                DNP TLS (Outstation/Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client" name="radius_auth_client">
                            <label class="form-check-label" for="radius_auth_client">
                                Web Access By Radius Client
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant" name="wpa_supplicant">
                            <label class="form-check-label" for="wpa_supplicant">
                                802.1x Supplicant (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt" name="mqtt" >
                            <label class="form-check-label">
                                MQTT Publisher (ca.crt)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker" name="broker">
                            <label class="form-check-label">
                                MQTT Broker (Server & ca.crt)
                            </label>
                        </div>
                        <!-- DDS Generate options -->
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub" name="dds_pub">
                            <label class="form-check-label" for="dds_pub">
                                DDS Publisher
                            </label>
                        </div>
                        
                        <!-- OPCUA Server -->
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server" name="opcua_server">
                            <label class="form-check-label" for="opcua_server">
                                OPCUA Server (server_cert.der / server_key.der)
                            </label>
                        </div>
                        
                        <br>
                        <!-- MQTT Note for Generate section -->
                        <div id="mqttNoteGenerate" class="alert alert-info alert-dismissible" style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong> 
                            The MQTT Publisher (ca.crt) and MQTT Broker (ca.crt) share the same CA certificate file. 
                            Generating the CA certificate for one will update it for both services.
                            <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                <span aria-hidden="true">×</span>
                            </button>
                        </div>
                        <div class="alert alert-warning alert-dismissible " style="max-width: 800px;">
                            Generate a new set of self-signed certificates and will replace the previous ones, it will take a few seconds.
                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                        </div>                        
                    </form>
                </div>
            </div>
            
            <div class="card mb-4 top_margin"> 
                <div><b><h3>Certificate File Upload</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-upload-cert.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                        <input type="file" name="cert_file[]" id="cert_file" accept=".crt,.key,.pem,.smime,.der" multiple>
                        <div id="fileList"></div> <!-- This div will show the file names -->
                        <div class="top_margin">
                            <input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button" name="uploadgenerate">
                        </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server1" name="https_server1" >
                            <label class="form-check-label" for="https_server">
                                HTTPS (Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client1" name="input_tls_client1" >
                            <label class="form-check-label" for="input_tls_client">
                                TCP/TLS Tunnel (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server1" name="dnp_tls_server1">
                            <label class="form-check-label" for="dnp_tls_server">
                                DNP TLS (Outstation/Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client1" name="radius_auth_client1" >
                            <label class="form-check-label" for="radius_auth_client">
                                Web Access By Radius Client
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant1" name="wpa_supplicant1" >
                            <label class="form-check-label" for="wpa_supplicant1">
                                802.1x Supplicant (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt1" name="mqtt1" >
                            <label class="form-check-label">
                                MQTT Publisher (ca.crt)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker1" name="broker1">
                            <label class="form-check-label">
                                MQTT Broker (Server & ca.crt)
                            </label>
                        </div>
                        <!-- DDS Upload options -->
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub1" name="dds_pub1">
                            <label class="form-check-label" for="dds_pub1">
                                DDS Publisher
                            </label>
                        </div>
                        
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server1" name="opcua_server1">
                            <label class="form-check-label" for="opcua_server1">
                                OPCUA Server
                            </label>
                            <small class="text-muted d-block ml-4">
                                <i class="fas fa-info-circle"></i> Upload client_*.der files to trustlist directory
                            </small>
                        </div>
                        <br>
                        <!-- MQTT Note for Upload section -->
                        <div id="mqttNoteUpload" class="alert alert-info alert-dismissible" style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong> 
                            The MQTT Publisher (ca.crt) and MQTT Broker (ca.crt) share the same CA certificate file. 
                            Uploading a ca.crt to either location will affect both services.
                            <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                <span aria-hidden="true">×</span>
                            </button>
                        </div>
                        <div class="alert alert-warning alert-dismissible" style="max-width: 800px;">
                            <strong>Allowed file names:</strong>
                            <ul class="mb-0 mt-2">
                                <li><strong>Certificate/Key files:</strong> ca.key, ca.crt, server.key, server.crt, client.key, client.crt</li>
                                <li><strong>PEM files:</strong> ca.pem, client.pem, server.pem</li>
                                <li><strong>DER files:</strong> client_*.der, server_cert.der, server_key.der</li>
                                <li><strong>DDS files (OpenDDS Security):</strong></li>
                                <ul>
                                    <li>identity_ca_cert.pem</li>
                                    <li>permissions_ca_cert.pem</li>
                                    <li>publisher_part_cert.pem</li>
                                    <li>publisher_part_private_key.pem</li>
                                    <li>governance_signed.p7s</li>
                                    <li>permissions_publisher_signed.p7s</li>
                                </ul>
                            </ul>
                            After uploading, the previous files will be replaced.
                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                        </div>
                    </form>
                    <br>
                </div>
            </div>
            
            <div class="card mb-4 top_margin"> 
                <div><b><h3>Certificate Files Delete</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-delete-certs.php" method="post" onsubmit="return submitDeleteForm(this);"> 
                        <div class="top_margin">
                            <input type="submit" class="btn btn-primary btn-lg" value="Delete" name="deletecerts" id="delete_key_button">
                        </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server2" name="https_server2" >
                            <label class="form-check-label" for="https_server2">
                                HTTPS (Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client2" name="input_tls_client2" >
                            <label class="form-check-label" for="input_tls_client2">
                                TCP/TLS Tunnel (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server2" name="dnp_tls_server2">
                            <label class="form-check-label" for="dnp_tls_server2">
                                DNP TLS (Outstation/Server)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client2" name="radius_auth_client2" >
                            <label class="form-check-label" for="radius_auth_client2">
                                Web Access By Radius Client
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant2" name="wpa_supplicant2" >
                            <label class="form-check-label" for="wpa_supplicant2">
                                802.1x Supplicant (Client)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt2" name="mqtt2">
                            <label class="form-check-label" for="mqtt2">
                                MQTT Publisher
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker2" name="broker2">
                            <label class="form-check-label" for="broker2">
                                MQTT Broker
                            </label>
                        </div>
                        <!-- DDS Delete options -->
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub2" name="dds_pub2">
                            <label class="form-check-label" for="dds_pub2">
                                DDS Publisher
                            </label>
                        </div>
                        
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server2" name="opcua_server2">
                            <label class="form-check-label" for="opcua_server2">
                                OPCUA Server
                            </label>
                        </div>
                        <br>
                        <!-- MQTT Note for Delete section -->
                        <div id="mqttNoteDelete" class="alert alert-info alert-dismissible" style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong> 
                            The MQTT Publisher (ca.crt) and MQTT Broker (ca.crt) share the same CA certificate file. 
                            Deleting the CA certificate for one will remove it for both services, breaking both.
                            <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                <span aria-hidden="true">×</span>
                            </button>
                        </div>
                    </form>
                </div>
            </div>
            
            <!-- the modals -->
            <?php require '_assets/includes/success-failure-modal-include.php'; ?>
            <!-- end the modals -->
            
        </div>
    </div>

<?php require '_assets/includes/foot-include.php'; ?>