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

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Insert default relay mappings if not exist
for($i = 1; $i <= 8; $i++) {
    $check = mysqli_query($con, "SELECT id FROM opcua_variables WHERE relay_number = $i");
    if($check && mysqli_num_rows($check) == 0) {
        mysqli_query($con, "INSERT INTO opcua_variables (relay_number, node_id, data_type, description, on_value, off_value) VALUES ($i, 'ns=2;s=Relay$i', 'Boolean', 'Relay $i control', 'true', 'false')");
    }
}

// Check if config record exists
$check_config = mysqli_query($con, "SELECT id FROM opcua_config WHERE id = 1");
if (!$check_config || mysqli_num_rows($check_config) == 0) {
    mysqli_query($con, "INSERT INTO opcua_config (id, enabled, client_endpoint, client_appname, client_security, client_security_mode, client_auth_type, client_username, client_password, client_timeout) 
                        VALUES (1, 0, 'opc.tcp://192.168.1.100:4840', 'GatewayClient', 'None', 'None', 'Anonymous', '', '', 10000)");
}

// get current values for page
$sql = "SELECT * FROM opcua_config WHERE id = 1";
$results = mysqli_query($con, $sql);

if ($results && mysqli_num_rows($results) > 0) {
    $row = mysqli_fetch_assoc($results);
    $enabled = $row['enabled'] ?? 0;
    $client_endpoint = $row['client_endpoint'] ?? 'opc.tcp://192.168.1.100:4840';
    $client_appname = $row['client_appname'] ?? 'GatewayClient';
    $client_url = $row['client_url'] ?? 'urn:opcua:client';
    $client_security = $row['client_security'] ?? 'None';
    $client_security_mode = $row['client_security_mode'] ?? 'None';
    $client_auth_type = $row['client_auth_type'] ?? 'Anonymous';
    $client_username = $row['client_username'] ?? '';
    $client_password = $row['client_password'] ?? '';
    $client_timeout = $row['client_timeout'] ?? 10000;
} else {
    $enabled = 0;
    $client_endpoint = 'opc.tcp://192.168.1.100:4840';
    $client_appname = 'GatewayClient';
    $client_url = 'urn:opcua:client';
    $client_security = 'None';
    $client_security_mode = 'None';
    $client_auth_type = 'Anonymous';
    $client_username = '';
    $client_password = '';
    $client_timeout = 10000;
}

// Fetch relay variable mappings
$var_sql = "SELECT * FROM opcua_variables ORDER BY relay_number ASC";
$var_results = mysqli_query($con, $var_sql);
$var_data = array();
if ($var_results && mysqli_num_rows($var_results) > 0) {
    while ($var_row = mysqli_fetch_assoc($var_results)) {
        $var_data[$var_row['relay_number']] = $var_row;
    }
}

// ------------------ CERTIFICATE CHECKS (CLIENT SIDE) ------------------
// Fixed paths for client certificates
$client_cert_path = '/etc/ssl/opcua/certs/client_cert.der';
$client_key_path  = '/etc/ssl/opcua/certs/client_key.der';
$server_cert_path = '/etc/ssl/opcua/certs/trustlist/server_cert.der'; // Server certificate for trustlist

$client_cert_available = file_exists($client_cert_path) ? 1 : 0;
$client_key_available  = file_exists($client_key_path) ? 1 : 0;
$server_cert_available = file_exists($server_cert_path) ? 1 : 0;

// Overall certificate availability for security (client cert + key + server cert)
$certs_available = ($client_cert_available && $client_key_available && $server_cert_available) ? 1 : 0;

// For display, we also need to know if certs are missing
$cert_missing = ($certs_available == 0) ? true : false;

// Check trustlist for server_cert.der
$trustlist_dir = '/etc/ssl/opcua/trustlist/';
$trustlist_has_server_cert = 0;
$trustlist_server_cert_count = 0;

if (is_dir($trustlist_dir) && is_readable($trustlist_dir)) {
    // Check specifically for server_cert.der in trustlist
    $server_cert_in_trustlist = $trustlist_dir . 'server_cert.der';
    if (file_exists($server_cert_in_trustlist) && is_file($server_cert_in_trustlist)) {
        $trustlist_has_server_cert = 1;
        $trustlist_server_cert_count = 1;
    }
}

// -----------------------------------------------------------------------
// Checkbox checked state
$checked = ($enabled == 1) ? 'checked="checked"' : '';

// ✅ UPDATED: Security Policy options for open62541 1.4.6
$security_none = ($client_security == 'None') ? 'selected="selected"' : '';
$security_basic256sha256 = ($client_security == 'Basic256Sha256') ? 'selected="selected"' : '';
$security_aes128 = ($client_security == 'Aes128_Sha256_RsaOaep') ? 'selected="selected"' : '';
$security_aes256 = ($client_security == 'Aes256_Sha256_RsaPss') ? 'selected="selected"' : '';

// Security Mode options - disable if certs missing or policy is None
$mode_none = ($client_security_mode == 'None') ? 'selected="selected"' : '';
$mode_sign = ($client_security_mode == 'Sign') ? 'selected="selected"' : '';
$mode_sign_encrypt = ($client_security_mode == 'SignAndEncrypt') ? 'selected="selected"' : '';

// Authentication options
$auth_anonymous = ($client_auth_type == 'Anonymous') ? 'selected="selected"' : '';
$auth_username = ($client_auth_type == 'UserName') ? 'selected="selected"' : '';

?>

<?php require '_assets/includes/head-include.php'; ?>

    <title>OPC UA Client</title>
    <style>
        .code-block {
            background: #1e1e1e;
            color: #d4d4d4;
            padding: 12px;
            border-radius: 8px;
            font-family: 'Courier New', monospace;
            font-size: 13px;
            margin-top: 8px;
            overflow-x: auto;
        }
        .code-block .comment { color: #6a9955; }
        .code-block .keyword { color: #569cd6; }
        .code-block .string { color: #ce9178; }
        .code-block .number { color: #b5cea8; }
        .security-badge {
            display: inline-block;
            padding: 2px 8px;
            border-radius: 4px;
            font-size: 11px;
            font-weight: bold;
            margin-left: 8px;
        }
        .badge-none { background: #6c757d; color: white; }
        .badge-sign { background: #ffc107; color: #856404; }
        .badge-encrypt { background: #28a745; color: white; }
        .table-vars th {
            background: #f8f9fa;
            font-weight: 600;
        }
        .error_message p, .success_message p {
            margin-bottom: 0;
        }
        .mapping-row {
            transition: background 0.2s;
        }
        .mapping-row:hover {
            background: #f8f9fa;
        }
        
        /* New styles for certificate status */
        .cert-status-badge {
            display: inline-block;
            padding: 4px 12px;
            border-radius: 20px;
            font-size: 12px;
            font-weight: 600;
        }
        .cert-available {
            background: #d4edda;
            color: #155724;
        }
        .cert-missing {
            background: #f8d7da;
            color: #721c24;
        }
        .cert-warning {
            background: #fff3cd;
            color: #856404;
        }
        .cert-info {
            background: #d1ecf1;
            color: #0c5460;
        }
        .security-warning-box {
            border-left: 4px solid #ffc107;
            background: #fff3cd;
            padding: 12px 15px;
            border-radius: 4px;
            margin-top: 10px;
        }
        .security-danger-box {
            border-left: 4px solid #dc3545;
            background: #f8d7da;
            padding: 12px 15px;
            border-radius: 4px;
            margin-top: 10px;
        }
        .security-info-box {
            border-left: 4px solid #17a2b8;
            background: #d1ecf1;
            padding: 12px 15px;
            border-radius: 4px;
            margin-top: 10px;
        }
        .security-success-box {
            border-left: 4px solid #28a745;
            background: #d4edda;
            padding: 12px 15px;
            border-radius: 4px;
            margin-top: 10px;
        }
        .cert-requirements-toggle {
            cursor: pointer;
            color: #007bff;
            text-decoration: none;
            user-select: none;
        }
        .cert-requirements-toggle:hover {
            text-decoration: underline;
        }
        .fixed-path {
            font-family: 'Courier New', monospace;
            font-size: 13px;
            background: #f8f9fa;
            padding: 4px 8px;
            border-radius: 4px;
            border: 1px solid #dee2e6;
        }
        .security-section-header {
            background: #f8f9fa;
            padding: 8px 15px;
            border-radius: 6px;
            margin-bottom: 15px;
        }
        .security-section-header i {
            color: #667eea;
        }
        .config-card {
            margin-bottom: 1.5rem;
            border: none;
            border-radius: 12px;
            box-shadow: 0 2px 4px rgba(0,0,0,0.08);
        }
        .config-card .card-header {
            background: white;
            border-bottom: 2px solid #f0f0f0;
            border-radius: 12px 12px 0 0 !important;
            padding: 1rem 1.25rem;
            font-weight: 600;
        }
        .trustlist-badge {
            display: inline-block;
            padding: 3px 10px;
            border-radius: 12px;
            font-size: 11px;
            font-weight: 600;
            background: #e8f5e9;
            color: #2e7d32;
        }
        .trustlist-empty {
            background: #fff3e0;
            color: #e65100;
        }

        /* Password toggle button style */
        .input-group .btn-outline-secondary {
            border-color: #ced4da;
            border-left: none;
        }
        .input-group .btn-outline-secondary:hover {
            background-color: #f8f9fa;
        }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">OPC UA Client</h2>
            
            <div id="error_message_opcua" class="error_message">
                <p>
                    <?php 
                        $error_message_opcua = $_SESSION['error_message_opcua'] ?? '';
                        echo $error_message_opcua;
                        unset($_SESSION['error_message_opcua']);
                    ?>
                </p>
            </div>
            <div id="success_message_opcua" class="success_message">
                <p>
                    <?php 
                        $success_message_opcua = $_SESSION['success_message_opcua'] ?? '';
                        echo $success_message_opcua;
                        unset($_SESSION['success_message_opcua']);
                    ?>
                </p>
            </div>
            
            <div class="card config-card">    
                <form action="_assets/admin/admin-opcua-client.php" method="post">
                    <br>
                    
                    <!-- Enable OPC UA Client Checkbox -->
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_opcua_client" name="enable_opcua_client" value="1" <?php echo $checked; ?>>
                                <label class="form-check-label" for="enable_opcua_client">
                                    <strong>Enable OPC UA Client</strong>
                                </label>
                            </div>
                        </div>
                    </div>
                    
                    <!-- OPC UA Client Configuration -->
                    <div id="client_config_section">
                        <hr>
                        
                        <!-- Connection Settings -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Connection Settings</strong></label>
                        </div>
                        <div class="form-group row">
                            <label for="client_endpoint" class="col-sm-2 col-form-label">Server Endpoint URL:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="client_endpoint" name="client_endpoint" value="<?php echo htmlspecialchars($client_endpoint); ?>" placeholder="opc.tcp://192.168.1.100:4840">
                                <small class="text-muted">Format: opc.tcp://[hostname or IP]:[port]</small>
                            </div>
                        </div>
                        <div class="form-group row">
                            <label for="client_appname" class="col-sm-2 col-form-label">Application Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="client_appname" name="client_appname" value="<?php echo htmlspecialchars($client_appname); ?>">
                                <small class="text-muted">Client application identifier shown to the server</small>
                            </div>
                        </div>
                        <div class="form-group row">
                            <label for="client_url" class="col-sm-2 col-form-label">Application URI:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="client_url" name="client_url" value="<?php echo htmlspecialchars($client_url); ?>" placeholder="urn:opcua:client">
                                <small class="text-muted">Unique identifier for this client instance (must match certificate if using security)</small>
                            </div>
                        </div>
                        
                        <!-- Security Settings -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Security Settings</strong></label>
                        </div>
                        
                        <!-- Security Policy -->
                        <div class="form-group row">
                            <label for="client_security" class="col-sm-2 col-form-label">Security Policy:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_security" name="client_security">
                                    <option value="None" <?php echo $security_none; ?>>None (No encryption)</option>
                                    <option value="Basic256Sha256" <?php echo $security_basic256sha256; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>
                                        Basic256Sha256 (Recommended)
                                        <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?>
                                    </option>
                                    <option value="Aes128_Sha256_RsaOaep" <?php echo $security_aes128; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>
                                        Aes128_Sha256_RsaOaep
                                        <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?>
                                    </option>
                                    <option value="Aes256_Sha256_RsaPss" <?php echo $security_aes256; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>
                                        Aes256_Sha256_RsaPss
                                        <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?>
                                    </option>
                                </select>
                                <small class="text-muted">
                                    <i class="fas fa-info-circle"></i> 
                                    Encryption algorithm for secure communication. Must match server configuration.
                                </small>
                                <?php if($certs_available == 0): ?>
                                <div class="security-warning-box mt-2">
                                    <i class="fas fa-exclamation-triangle"></i> 
                                    <strong>Client certificates not available.</strong> Only "None" policy is available. 
                                    <a href="certificates.php" class="alert-link">Manage certificates</a>
                                </div>
                                <?php endif; ?>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label for="client_security_mode" class="col-sm-2 col-form-label">Security Mode:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_security_mode" name="client_security_mode">
                                    <option value="None" <?php echo $mode_none; ?>>None <span class="security-badge badge-none">No security</span></option>
                                    <option value="Sign" <?php echo $mode_sign; ?> <?php echo ($certs_available == 0 || $client_security == 'None') ? 'disabled' : ''; ?>>Sign <span class="security-badge badge-sign">Message signing only</span></option>
                                    <option value="SignAndEncrypt" <?php echo $mode_sign_encrypt; ?> <?php echo ($certs_available == 0 || $client_security == 'None') ? 'disabled' : ''; ?>>Sign and Encrypt <span class="security-badge badge-encrypt">Full encryption</span></option>
                                </select>
                                <small class="text-muted">Message signing and encryption level</small>
                                <?php if($certs_available == 0 && $client_security != 'None'): ?>
                                <div class="security-danger-box mt-2">
                                    <i class="fas fa-times-circle"></i> 
                                    <strong>Security mode disabled.</strong> Client certificates are required to use Sign or SignAndEncrypt.
                                </div>
                                <?php endif; ?>
                            </div>
                        </div>
                        
                        <!-- =============== CERTIFICATE STATUS SECTION =============== -->
                        <div class="form-group row mt-3">
                            <label class="col-sm-2 col-form-label"><strong> Certificate Status</strong></label>
                            <div class="col-sm-10">
                                <div class="security-section-header">
                                    <i class="fas fa-info-circle"></i> 
                                    <small>For security policies other than "None", the client must present its own certificate and private key, and trust the server via its certificate.</small>
                                </div>
                                
                                <!-- Client Certificate Status -->
                                <?php if($certs_available == 1): ?>
                                <div class="security-success-box">
                                    <i class="fas fa-check-circle"></i> 
                                    <strong>All client certificates are available.</strong> Security policies are enabled.
                                    <div class="mt-2">
                                        <span class="cert-status-badge cert-available">✅ Client Certificate: <?php echo basename($client_cert_path); ?></span>
                                        <span class="cert-status-badge cert-available">✅ Private Key: <?php echo basename($client_key_path); ?></span>
                                        <span class="cert-status-badge cert-available">✅ Server Certificate (Trust): <?php echo basename($server_cert_path); ?></span>
                                    </div>
                                    <div class="mt-2">
                                        <a href="certificates.php" class="btn btn-outline-primary btn-sm">
                                            <i class="fas fa-edit"></i> Manage Certificates
                                        </a>
                                    </div>
                                </div>
                                <?php else: ?>
                                <div class="security-warning-box">
                                    <i class="fas fa-exclamation-triangle"></i> 
                                    <strong>Certificates missing</strong> – Only SecurityPolicy=None is available.
                                    <ul class="mt-2 mb-0" style="padding-left:20px;">
                                        <li><strong>Client certificate:</strong> <?php echo $client_cert_available ? '✅' : '❌'; ?> <code><?php echo basename($client_cert_path); ?></code></li>
                                        <li><strong>Private key:</strong> <?php echo $client_key_available ? '✅' : '❌'; ?> <code><?php echo basename($client_key_path); ?></code></li>
                                        <li><strong>Server certificate (Trust):</strong> <?php echo $server_cert_available ? '✅' : '❌'; ?> <code><?php echo basename($server_cert_path); ?></code></li>
                                    </ul>
                                    <div class="mt-2">
                                        <a href="certificates.php" class="btn btn-warning btn-sm">
                                            <i class="fas fa-certificate"></i> <strong>Upload Certificates Now</strong>
                                        </a>
                                        <span class="text-muted ml-2">Required for security policies</span>
                                    </div>
                                </div>
                                <?php endif; ?>
                                
                                <!-- Trustlist Status - Only shows server_cert.der -->
                                <div class="mt-3">
                                    <div class="security-section-header" style="background: #e3f2fd; border-left: 4px solid #1976d2;">
                                        <i class="fas fa-address-book"></i> 
                                        <strong>Trustlist Status</strong>
                                        <small class="text-muted">(Server certificate in trustlist)</small>
                                    </div>
                                    
                                    <?php if($trustlist_has_server_cert == 1): ?>
                                    <div class="security-success-box">
                                        <i class="fas fa-check-circle"></i> 
                                        <strong>Server certificate is in the trustlist</strong>
                                        <div class="mt-2">
                                            <span class="cert-status-badge cert-available">✅ server_cert.der</span>
                                            <span class="trustlist-badge">In Trustlist</span>
                                        </div>
                                        <div class="mt-2">
                                            <small class="text-muted">
                                                <i class="fas fa-info-circle"></i> 
                                                The server certificate <code>server_cert.der</code> has been added to 
                                                <code>/etc/ssl/opcua/trustlist/</code> and is ready for client authentication.
                                            </small>
                                        </div>
                                    </div>
                                    <?php else: ?>
                                    <div class="security-warning-box">
                                        <i class="fas fa-exclamation-triangle"></i> 
                                        <strong>Server certificate not found in trustlist</strong>
                                        <ul class="mt-2 mb-0" style="padding-left:20px;">
                                            <li><strong>Missing:</strong> <code>server_cert.der</code> in <code>/etc/ssl/opcua/trustlist/</code></li>
                                            <li><strong>Required for:</strong> Client trust verification when connecting to OPC UA server</li>
                                        </ul>
                                        <div class="mt-2">
                                            <a href="certificates.php" class="btn btn-warning btn-sm">
                                                <i class="fas fa-upload"></i> <strong>Add server_cert.der to Trustlist</strong>
                                            </a>
                                            <span class="text-muted ml-2">Required for client-server trust</span>
                                        </div>
                                        <div class="mt-2">
                                            <small class="text-muted">
                                                <i class="fas fa-info-circle"></i> 
                                                The client needs the server's certificate in its trustlist to establish a secure connection.
                                            </small>
                                        </div>
                                    </div>
                                    <?php endif; ?>
                                </div>
                                
                                <!-- Certificate Requirements - Collapsible (Hidden by Default) -->
                            <div class="mt-3">
                                <div class="cert-requirements-toggle" onclick="toggleCertRequirements()" style="cursor: pointer; color: #007bff; text-decoration: none; user-select: none;">
                                    <i class="fas fa-chevron-right" id="certChevron"></i> 
                                    <strong>View Certificate Requirements & Guidelines</strong>
                                </div>
                                <div id="certRequirementsContent" style="display: none; margin-top: 10px;">
                                    <div class="p-3 bg-light rounded border">
                                        <!-- Server Certificate Section -->
                                        <div class="row mb-3">
                                            <div class="col-md-6">
                                                <h6><i class="fas fa-server text-primary"></i> Server Certificate Requirements:</h6>
                                                <ul class="small" style="padding-left: 20px;">
                                                    <li><strong>Format:</strong> DER (Binary) format accepted</li>
                                                    <li><strong>Certificate:</strong> <code>client_cert.der</code> (must be valid X.509)</li>
                                                    <li><strong>Private Key:</strong> <code>client_key.der</code> (PKCS#8 or PKCS#1)</li>
                                                    <li><strong>Key Length:</strong> RSA 2048-bit or higher recommended</li>
                                                </ul>
                                            </div>
                                            <div class="col-md-6">
                                                <h6><i class="fas fa-users text-info"></i> Trustlist Server Certificate:</h6>
                                                <ul class="small" style="padding-left: 20px;">
                                                    <li><strong>Format:</strong> DER (Binary) format accepted</li>
                                                    <li><strong>Naming:</strong> <code>server_cert.der</code></li>
                                                </ul>
                                            </div>
                                        </div>
                                        
                                        <!-- Upload Instructions -->
                                        <div class="mt-3 p-3 bg-white rounded border">
                                            <h6><i class="fas fa-upload text-success"></i> How to Upload Server Certificate (DER Format):</h6>
                                            <ol class="small" style="padding-left: 20px; margin-bottom: 8px;">
                                                <li><strong>Prepare your server certificate:</strong> Ensure it's in DER format with extension <code>.der</code></li>
                                                <li><strong>Name your certificate file:</strong> Use the format <code>server_cert.der</code> </li>
                                                <li><strong>Use the web interface:</strong> Navigate to <a href="certificates.php">Certificates Management</a> page to upload your server certificate</li>
                                                <li><strong>Supported client types:</strong> All OPC UA clients (PLCs, SCADA systems, IoT devices, etc.)</li>
                                                <li><strong>Important:</strong> The server must present a certificate that matches the thumbprint of a certificate in the trustlist</li>
                                            </ol>
                                        </div>
                                        
                                        <!-- Certificate Generation Tool -->
                                        <div class="mt-3 p-3 bg-white rounded border">
                                            <h6><i class="fas fa-download text-primary"></i> Certificate Generation Tool</h6>
                                            <p class="small text-muted mb-2">
                                                To generate valid self-signed certificates and private keys in DER format for your OPC UA server or clients, please download the official Certificate Generation Tool from the <strong><a href="certificates.php">Certificates Management</a></strong> page.
                                            </p>
                                            <div class="security-info-box mt-2" style="border-left-color: #17a2b8; background: #d1ecf1; padding: 8px 12px;">
                                                <i class="fas fa-info-circle"></i> 
                                                <small><strong>Note:</strong> The Certificate Generation Tool includes both the Python script and configuration file needed to create valid certificates that are compatible with open62541.</small>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            </div>
                        </div>
                        <!-- =============== END CERTIFICATE STATUS SECTION =============== -->
                        
                        <!-- Authentication -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Authentication</strong></label>
                        </div>
                        <div class="form-group row">
                            <label for="client_auth_type" class="col-sm-2 col-form-label">Authentication Type:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_auth_type" name="client_auth_type">
                                    <option value="Anonymous" <?php echo $auth_anonymous; ?>>Anonymous</option>
                                    <option value="UserName" <?php echo $auth_username; ?>>Username / Password</option>
                                </select>
                            </div>
                        </div>
                        <div id="username_fields" style="display: none;">
                            <div class="form-group row">
                                <label for="client_username" class="col-sm-2 col-form-label">Username:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="client_username" name="client_username" value="<?php echo htmlspecialchars($client_username); ?>" placeholder="Enter username">
                                </div>
                            </div>
                            <div class="form-group row">
                                <label for="client_password" class="col-sm-2 col-form-label">Password:</label>
                                <div class="col-sm-10">
                                    <div class="input-group">
                                        <input type="password" class="form-control" id="client_password" name="client_password" 
                                               value="<?php echo htmlspecialchars($client_password); ?>" 
                                               placeholder="Enter password" 
                                               autocomplete="new-password">
                                        <div class="input-group-append">
                                            <button class="btn btn-outline-secondary" type="button" onclick="togglePasswordVisibility()">
                                                <i class="fas fa-eye" id="passwordToggleIcon"></i>
                                            </button>
                                        </div>
                                    </div>
                                    <?php if($client_auth_type == 'UserName' && $client_security == 'None'): ?>
                                    <div class="security-danger-box mt-2">
                                        <i class="fas fa-exclamation-triangle"></i> 
                                        <strong>SECURITY WARNING:</strong> Password will be transmitted in <strong>PLAIN TEXT</strong> 
                                        because no encryption is enabled. This is highly insecure!
                                    </div>
                                    <?php endif; ?>
                                </div>
                            </div>
                        </div>
                        <div class="form-group row">
                            <label for="client_timeout" class="col-sm-2 col-form-label">Session Timeout (ms):</label>
                            <div class="col-sm-10">
                                <input type="number" class="form-control" id="client_timeout" name="client_timeout" value="<?php echo $client_timeout; ?>" min="1000" max="120000">
                                <small class="text-muted">How long to wait before session expires</small>
                            </div>
                        </div>
                        
                        <!-- OPC UA Variable Mapping -->
                        <hr>
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>OPC UA Variable Mapping</strong></label>
                            <div class="col-sm-10">
                                <p class="text-muted">Map OPC UA node values from the remote server to control each relay output</p>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="table-responsive">
                                    <table class="table table-bordered table-sm table-vars">
                                        <thead>
                                            <tr>
                                                <th width="5%">Relay</th>
                                                <th width="30%">OPC UA Node ID</th>
                                                <th width="12%">Data Type</th>
                                                <th width="15%">ON Value</th>
                                                <th width="15%">OFF Value</th>
                                                <th width="23%">Description</th>
                                            </tr>
                                        </thead>
                                        <tbody>
                                            <?php for($i = 1; $i <= 8; $i++): 
                                                $node_id = isset($var_data[$i]['node_id']) ? $var_data[$i]['node_id'] : "ns=2;s=Relay$i";
                                                $data_type = isset($var_data[$i]['data_type']) ? $var_data[$i]['data_type'] : 'Boolean';
                                                $on_value = isset($var_data[$i]['on_value']) ? $var_data[$i]['on_value'] : 'true';
                                                $off_value = isset($var_data[$i]['off_value']) ? $var_data[$i]['off_value'] : 'false';
                                                $description = isset($var_data[$i]['description']) ? $var_data[$i]['description'] : "Relay $i control";
                                            ?>
                                            <tr class="mapping-row">
                                                <td class="text-center"><strong><?php echo $i; ?></strong></td>
                                                <td>
                                                    <input type="text" class="form-control form-control-sm" name="node_id[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($node_id); ?>" placeholder="ns=2;s=Relay<?php echo $i; ?>">
                                                    <small class="text-muted">e.g., ns=2;s=Relay<?php echo $i; ?> or ns=2;i=1001</small>
                                                </td>
                                                <td>
                                                    <select class="form-control form-control-sm" name="data_type[<?php echo $i; ?>]">
                                                        <option value="Boolean" <?php echo ($data_type == 'Boolean') ? 'selected' : ''; ?>>Boolean</option>
                                                        <option value="Byte" <?php echo ($data_type == 'Byte') ? 'selected' : ''; ?>>Byte (UInt8)</option>
                                                        <option value="UInt16" <?php echo ($data_type == 'UInt16') ? 'selected' : ''; ?>>UInt16</option>
                                                        <option value="UInt32" <?php echo ($data_type == 'UInt32') ? 'selected' : ''; ?>>UInt32</option>
                                                        <option value="UInt64" <?php echo ($data_type == 'UInt64') ? 'selected' : ''; ?>>UInt64</option>
                                                        <option value="String" <?php echo ($data_type == 'String') ? 'selected' : ''; ?>>String</option>
                                                    </select>
                                                </td>
                                                <td>
                                                    <input type="text" class="form-control form-control-sm" name="on_value[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($on_value); ?>" placeholder="true, 1, ON">
                                                </td>
                                                <td>
                                                    <input type="text" class="form-control form-control-sm" name="off_value[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($off_value); ?>" placeholder="false, 0, OFF">
                                                </td>
                                                <td>
                                                    <input type="text" class="form-control form-control-sm" name="description[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($description); ?>" placeholder="Description">
                                                </td>
                                            </tr>
                                            <?php endfor; ?>
                                        </tbody>
                                    </table>
                                </div>
                                <small class="text-muted mt-2 d-block">
                                    <i class="fas fa-info-circle"></i> 
                                    When the OPC UA node value matches <strong>ON Value</strong>, the relay turns ON.<br>
                                    When the value matches <strong>OFF Value</strong>, the relay turns OFF.
                                </small>
                            </div>
                        </div>
                        
                        <!-- Native OPC UA Format Example -->
                        <hr>
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Native OPC UA Format</strong></label>
                            <div class="col-sm-10">
                                <p class="text-muted mb-2">The OPC UA client receives data from any OPC UA server in this native format:</p>
                                <div class="code-block">
                                    <span class="comment">// OPC UA Node Structure (Example)</span><br>
                                    {<br>
                                    &nbsp;&nbsp;<span class="string">"NodeId"</span>: <span class="string">"ns=2;s=Relay1"</span>,<br>
                                    &nbsp;&nbsp;<span class="string">"BrowseName"</span>: <span class="string">"Relay1"</span>,<br>
                                    &nbsp;&nbsp;<span class="string">"DataType"</span>: <span class="string">"Boolean"</span>,<br>
                                    &nbsp;&nbsp;<span class="string">"Value"</span>: <span class="keyword">true</span><br>
                                    }<br>
                                    <br>
                                    <span class="comment">// Example with different data types:</span><br>
                                    { <span class="string">"NodeId"</span>: <span class="string">"ns=2;s=Temperature"</span>, <span class="string">"Value"</span>: <span class="number">23.5</span> }<br>
                                    { <span class="string">"NodeId"</span>: <span class="string">"ns=2;s=Status"</span>, <span class="string">"Value"</span>: <span class="string">"Running"</span> }<br>
                                    <br>
                                    <span class="comment">// The client compares the Value with your configured ON/OFF values</span>
                                </div>
                                <small class="text-muted mt-2 d-block">
                                    <i class="fas fa-info-circle"></i> 
                                    <strong>How it works:</strong> When the received <strong>Value</strong> matches the configured <strong>ON Value</strong>, the relay turns ON.<br>
                                    When the value matches the <strong>OFF Value</strong>, the relay turns OFF.
                                </small>
                            </div>
                        </div>
                    </div>
                    
                    <hr>
                    
                    <!-- Features Info -->
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Features:</label>
                        <div class="col-sm-10">
                            <p>
                            <span style="padding-left: 20px;">- Connects to any OPC UA server</span><br>
                            <span style="padding-left: 20px;">- Reads Boolean/Int16/Int32/String values from server nodes</span><br>
                            <span style="padding-left: 20px;">- Maps 8 server nodes to 8 relay outputs</span><br>
                            <span style="padding-left: 20px;">- Configurable ON/OFF value mapping per relay</span><br>
                            <span style="padding-left: 20px;">- Supports multiple security policies and authentication</span><br>
                            </p>
                        </div>
                    </div>
                    
                    <div class="card-footer bg-white">
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save Configuration</button>
                    </div>
                </form>
            </div>
        </div>
    </div>
    
    <script>
        const enableCheckbox = document.getElementById('enable_opcua_client');
        const clientConfig = document.getElementById('client_config_section');
        const authType = document.getElementById('client_auth_type');
        const usernameFields = document.getElementById('username_fields');
        const securityPolicy = document.getElementById('client_security');
        const securityMode = document.getElementById('client_security_mode');
        const certsAvailable = <?php echo $certs_available; ?>;
        
        function toggleConfig() {
            if (enableCheckbox && enableCheckbox.checked) {
                // When enabled: enable all inputs
                const inputs = document.querySelectorAll('#client_config_section input, #client_config_section select');
                inputs.forEach(input => input.disabled = false);
                
                // Re-apply security-specific disabled states
                updateSecurityOptions();
                toggleAuthFields();
            } else if (enableCheckbox) {
                // When disabled: keep everything visible but disable inputs
                const inputs = document.querySelectorAll('#client_config_section input, #client_config_section select');
                inputs.forEach(input => input.disabled = true);
            }
        }
        
        function toggleAuthFields() {
            if (authType && authType.value === 'UserName') {
                usernameFields.style.display = 'block';
                // Only enable username fields if client is enabled
                if (enableCheckbox && enableCheckbox.checked) {
                    const inputs = usernameFields.querySelectorAll('input');
                    inputs.forEach(input => input.disabled = false);
                }
            } else if (usernameFields) {
                usernameFields.style.display = 'none';
                const inputs = usernameFields.querySelectorAll('input');
                inputs.forEach(input => input.disabled = true);
            }
        }
        
        function togglePasswordVisibility() {
            const passwordInput = document.getElementById('client_password');
            const icon = document.getElementById('passwordToggleIcon');
            
            if (passwordInput.type === 'password') {
                passwordInput.type = 'text';
                icon.className = 'fas fa-eye-slash';
            } else {
                passwordInput.type = 'password';
                icon.className = 'fas fa-eye';
            }
        }
        
        function updateSecurityOptions() {
            // Only update security options if client is enabled
            if (!enableCheckbox || !enableCheckbox.checked) {
                return;
            }
            
            const policy = securityPolicy.value;
            const isNone = (policy === 'None');
            
            // Enable/disable security mode options based on policy and certs
            const modeOptions = securityMode.querySelectorAll('option');
            modeOptions.forEach(opt => {
                if (opt.value === 'None') {
                    opt.disabled = false;
                } else {
                    opt.disabled = (isNone || !certsAvailable);
                }
            });
            
            // If policy is None, force mode to None
            if (isNone) {
                securityMode.value = 'None';
            } else if (securityMode.value === 'None' && certsAvailable) {
                // Suggest SignAndEncrypt
                securityMode.value = 'SignAndEncrypt';
            }
            
            // Show/hide warnings about missing certs
            const warningBoxes = document.querySelectorAll('.security-warning-box, .security-danger-box');
            warningBoxes.forEach(box => {
                if (!isNone && certsAvailable) {
                    box.style.display = 'none';
                } else {
                    box.style.display = 'block';
                }
            });
        }
        
        function toggleCertRequirements() {
            const content = document.getElementById('certRequirementsContent');
            const chevron = document.getElementById('certChevron');
            
            if (content.style.display === 'none' || content.style.display === '') {
                content.style.display = 'block';
                chevron.className = 'fas fa-chevron-down';
            } else {
                content.style.display = 'none';
                chevron.className = 'fas fa-chevron-right';
            }
        }
        
        if (enableCheckbox) enableCheckbox.addEventListener('change', toggleConfig);
        if (authType) authType.addEventListener('change', toggleAuthFields);
        if (securityPolicy) securityPolicy.addEventListener('change', updateSecurityOptions);
        if (securityMode) securityMode.addEventListener('change', updateSecurityOptions);
        
        document.addEventListener('DOMContentLoaded', () => {
            // Set initial state - enable/disable based on checkbox
            toggleConfig();
            toggleAuthFields();
            updateSecurityOptions();
        });
        
        // Auto-hide messages after 5 seconds
        setTimeout(function() {
            const successMsg = document.querySelector('.success_message p');
            const errorMsg = document.querySelector('.error_message p');
            if (successMsg && successMsg.innerText.trim() !== '') {
                successMsg.style.display = 'none';
            }
            if (errorMsg && errorMsg.innerText.trim() !== '') {
                errorMsg.style.display = 'none';
            }
        }, 5000);
    </script>
    
    <?php $con->close(); ?>
    
    <?php require '_assets/includes/foot-include.php'; ?>
    
    </body>
    </html>