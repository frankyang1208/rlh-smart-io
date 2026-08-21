<?php 
// JSON handler at top – for certificate deletion
if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_POST['delete_certificate'])) {
    header('Content-Type: application/json');
    require '_assets/includes/db-connection-include.php';
    $cookie_lifetime = 600;
    session_set_cookie_params([
        'lifetime' => $cookie_lifetime,
        'path' => '/',
        'secure' => isset($_SERVER['HTTPS']),
        'httponly' => true,
        'samesite' => 'Lax'
    ]);
    session_start();
    if (!isset($_SESSION['loggedin']) || $_SESSION['id'] == 2) {
        echo json_encode(['success' => false, 'message' => 'Unauthorized']);
        exit();
    }
    $filename = isset($_POST['filename']) ? basename($_POST['filename']) : '';
    if (empty($filename) || strpos($filename, 'server_') !== 0 || pathinfo($filename, PATHINFO_EXTENSION) !== 'der') {
        echo json_encode(['success' => false, 'message' => 'Invalid file']);
        exit();
    }
    $trustlist_dir = '/etc/ssl/opcua/certs/trustlist/';
    $file_path = $trustlist_dir . $filename;
    if (!file_exists($file_path)) {
        echo json_encode(['success' => false, 'message' => 'File not found']);
        exit();
    }
    if (!is_writable($file_path)) {
        echo json_encode(['success' => false, 'message' => 'Permission denied']);
        exit();
    }
    if (unlink($file_path)) {
        echo json_encode(['success' => true, 'message' => 'Certificate deleted']);
    } else {
        echo json_encode(['success' => false, 'message' => 'Delete failed']);
    }
    exit();
}

// Regular page load
require '_assets/includes/db-connection-include.php';

$cookie_lifetime = 600;
session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);
session_start();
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

// --- Create/ensure 4 analog output channels (relay_number 1-4) ---
for($i = 1; $i <= 4; $i++) {
    $check = mysqli_query($con, "SELECT id FROM opcua_variables WHERE relay_number = $i");
    if($check && mysqli_num_rows($check) == 0) {
        mysqli_query($con, "INSERT INTO opcua_variables (relay_number, node_id, data_type, description, on_value, off_value) VALUES ($i, 'ns=2;s=AnalogOutput$i', 'Double', 'Analog Output $i', '', '')");
    }
}

// Delete any extra channels beyond 4 (if any)
mysqli_query($con, "DELETE FROM opcua_variables WHERE relay_number > 4");

// Check/insert config row
$check_config = mysqli_query($con, "SELECT id FROM opcua_config WHERE id = 1");
if (!$check_config || mysqli_num_rows($check_config) == 0) {
    mysqli_query($con, "INSERT INTO opcua_config (id, enabled, client_endpoint, client_appname, client_security, client_security_mode, client_auth_type, client_username, client_password, client_timeout) 
                        VALUES (1, 0, 'opc.tcp://192.168.1.100:4840', 'GatewayClient', 'None', 'None', 'Anonymous', '', '', 10000)");
}

// Fetch config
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

// Fetch channel mappings (only relay_number 1-4)
$var_sql = "SELECT * FROM opcua_variables WHERE relay_number BETWEEN 1 AND 4 ORDER BY relay_number ASC";
$var_results = mysqli_query($con, $var_sql);
$var_data = array();
if ($var_results && mysqli_num_rows($var_results) > 0) {
    while ($var_row = mysqli_fetch_assoc($var_results)) {
        $var_data[$var_row['relay_number']] = $var_row;
    }
}

// Fetch analog output config for mapping status
$analog_outputs = array();
$ao_sql = "SELECT id, source, mapping_protocol FROM analog_output WHERE id BETWEEN 1 AND 4";
$ao_result = mysqli_query($con, $ao_sql);
if ($ao_result) {
    while ($ao_row = mysqli_fetch_assoc($ao_result)) {
        $analog_outputs[$ao_row['id']] = $ao_row;
    }
}

// Certificate checks (same as before)
$client_cert_path = '/etc/ssl/opcua/certs/client_cert.der';
$client_key_path  = '/etc/ssl/opcua/certs/client_key.der';
$client_cert_available = file_exists($client_cert_path) ? 1 : 0;
$client_key_available  = file_exists($client_key_path) ? 1 : 0;
$certs_available = ($client_cert_available && $client_key_available) ? 1 : 0;

$trustlist_dir = '/etc/ssl/opcua/certs/trustlist/';
$trustlist_has_server_cert = (file_exists($trustlist_dir . 'server_cert.der') && is_file($trustlist_dir . 'server_cert.der')) ? 1 : 0;

// Get trustlist files for deletion
$trustlist_files = array();
if (is_dir($trustlist_dir) && is_readable($trustlist_dir)) {
    $files = glob($trustlist_dir . 'server_*.der');
    if ($files !== false) {
        foreach ($files as $file) {
            clearstatcache(true, $file);
            $file_size = @filesize($file);
            $file_mtime = @filemtime($file);
            if ($file_mtime === false) $file_mtime = time();
            $trustlist_files[] = array(
                'name' => basename($file),
                'size' => $file_size,
                'modified' => $file_mtime,
                'writable' => is_writable($file)
            );
        }
        usort($trustlist_files, function($a, $b) { return strcmp($a['name'], $b['name']); });
    }
}

$checked = ($enabled == 1) ? 'checked="checked"' : '';
// Security/authentication options
$security_none = ($client_security == 'None') ? 'selected="selected"' : '';
$security_basic256sha256 = ($client_security == 'Basic256Sha256') ? 'selected="selected"' : '';
$security_aes128 = ($client_security == 'Aes128_Sha256_RsaOaep') ? 'selected="selected"' : '';
$security_aes256 = ($client_security == 'Aes256_Sha256_RsaPss') ? 'selected="selected"' : '';
$mode_none = ($client_security_mode == 'None') ? 'selected="selected"' : '';
$mode_sign = ($client_security_mode == 'Sign') ? 'selected="selected"' : '';
$mode_sign_encrypt = ($client_security_mode == 'SignAndEncrypt') ? 'selected="selected"' : '';
$auth_anonymous = ($client_auth_type == 'Anonymous') ? 'selected="selected"' : '';
$auth_username = ($client_auth_type == 'UserName') ? 'selected="selected"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>OPC UA Client – Analog Outputs</title>
    <style>
        .code-block { background: #1e1e1e; color: #d4d4d4; padding: 12px; border-radius: 8px; }
        .code-block .comment { color: #6a9955; }
        .code-block .keyword { color: #569cd6; }
        .code-block .string { color: #ce9178; }
        .code-block .number { color: #b5cea8; }
        .security-badge { display: inline-block; padding: 2px 8px; border-radius: 4px; font-size: 11px; font-weight: bold; margin-left: 8px; }
        .badge-none { background: #6c757d; color: white; }
        .badge-sign { background: #ffc107; color: #856404; }
        .badge-encrypt { background: #28a745; color: white; }
        .table-vars th { background: #f8f9fa; font-weight: 600; }
        .error_message p, .success_message p { margin-bottom: 0; }
        .mapping-row { transition: background 0.2s; }
        .mapping-row:hover { background: #f8f9fa; }
        .cert-status-badge { display: inline-block; padding: 4px 12px; border-radius: 20px; font-size: 12px; font-weight: 600; }
        .cert-available { background: #d4edda; color: #155724; }
        .cert-missing { background: #f8d7da; color: #721c24; }
        .cert-warning { background: #fff3cd; color: #856404; }
        .cert-info { background: #d1ecf1; color: #0c5460; }
        .security-warning-box { border-left: 4px solid #ffc107; background: #fff3cd; padding: 12px 15px; border-radius: 4px; margin-top: 10px; }
        .security-danger-box { border-left: 4px solid #dc3545; background: #f8d7da; padding: 12px 15px; border-radius: 4px; margin-top: 10px; }
        .security-info-box { border-left: 4px solid #17a2b8; background: #d1ecf1; padding: 12px 15px; border-radius: 4px; margin-top: 10px; }
        .security-success-box { border-left: 4px solid #28a745; background: #d4edda; padding: 12px 15px; border-radius: 4px; margin-top: 10px; }
        .cert-requirements-toggle { cursor: pointer; color: #007bff; text-decoration: none; user-select: none; }
        .cert-requirements-toggle:hover { text-decoration: underline; }
        .fixed-path { font-family: 'Courier New', monospace; font-size: 13px; background: #f8f9fa; padding: 4px 8px; border-radius: 4px; border: 1px solid #dee2e6; }
        .security-section-header { background: #f8f9fa; padding: 8px 15px; border-radius: 6px; margin-bottom: 15px; }
        .security-section-header i { color: #667eea; }
        .config-card { margin-bottom: 1.5rem; border: none; border-radius: 12px; box-shadow: 0 2px 4px rgba(0,0,0,0.08); }
        .config-card .card-header { background: white; border-bottom: 2px solid #f0f0f0; border-radius: 12px 12px 0 0 !important; padding: 1rem 1.25rem; font-weight: 600; }
        .trustlist-badge { display: inline-block; padding: 3px 10px; border-radius: 12px; font-size: 11px; font-weight: 600; background: #e8f5e9; color: #2e7d32; }
        .trustlist-empty { background: #fff3e0; color: #e65100; }
        .input-group .btn-outline-secondary { border-color: #ced4da; border-left: none; }
        .input-group .btn-outline-secondary:hover { background-color: #f8f9fa; }

        /* Trustlist table styles */
        .trustlist-table { width: 100%; border-collapse: collapse; font-size: 13px; }
        .trustlist-table thead th { background: #f8f9fa; padding: 8px 10px; font-weight: 600; border-bottom: 2px solid #dee2e6; text-align: left; font-size: 12px; }
        .trustlist-table tbody td { padding: 6px 10px; border-bottom: 1px solid #e9ecef; vertical-align: middle; font-size: 12px; }
        .trustlist-table tbody tr:hover { background: #f8f9fa; }
        .trustlist-table .file-size { font-size: 11px; color: #6c757d; }
        .trustlist-table .file-date { font-size: 11px; color: #6c757d; }
        .cert-filename { font-family: 'Courier New', monospace; font-size: 11px; background: #f1f3f5; padding: 2px 6px; border-radius: 3px; }
        .btn-delete-cert { color: #dc3545; padding: 2px 10px; font-size: 11px; border: 1px solid #dc3545; border-radius: 4px; background: transparent; transition: all 0.2s; cursor: pointer; white-space: nowrap; }
        .btn-delete-cert:hover:not(:disabled) { background: #dc3545; color: white; }
        .btn-delete-cert:disabled { opacity: 0.4; cursor: not-allowed; }
        .btn-delete-cert .spinner-border { width: 12px; height: 12px; border-width: 2px; }
        .trustlist-table .action-cell { text-align: center; width: 80px; }
        .trustlist-table .filename-cell { width: 40%; }
        .trustlist-table .size-cell { width: 15%; }
        .trustlist-table .date-cell { width: 30%; }

        .toast-container { position: fixed; top: 80px; right: 20px; z-index: 9999; max-width: 400px; }
        .toast { background: white; border-radius: 8px; box-shadow: 0 4px 12px rgba(0,0,0,0.15); padding: 15px 20px; margin-bottom: 10px; border-left: 4px solid #28a745; animation: slideIn 0.3s ease; display: flex; align-items: center; justify-content: space-between; }
        .toast-error { border-left-color: #dc3545; }
        .toast-success { border-left-color: #28a745; }
        .toast .toast-message { flex: 1; font-size: 14px; }
        .toast .toast-close { background: none; border: none; font-size: 20px; color: #6c757d; cursor: pointer; padding: 0 5px; }
        .toast .toast-close:hover { color: #343a40; }
        @keyframes slideIn { from { transform: translateX(100%); opacity: 0; } to { transform: translateX(0); opacity: 1; } }
        .row-deleting { animation: fadeOut 0.4s ease forwards; }
        @keyframes fadeOut { from { opacity: 1; transform: scale(1); } to { opacity: 0; transform: scale(0.95); } }

        .data-type-badge { display: inline-block; padding: 3px 8px; border-radius: 12px; font-size: 11px; font-weight: 600; margin-top: 5px; }
        .badge-double { background: #e8eaf6; color: #283593; }
        .badge-float { background: #f3e5f5; color: #7b1fa2; }
        .badge-integer { background: #e3f2fd; color: #1976d2; }
        .badge-boolean { background: #e8f5e9; color: #388e3c; }
        .badge-string { background: #fff3e0; color: #f57c00; }

        /* Borderless input fields for channels (like the Server page) */
        .form-control-sm-custom,
        .select-sm-custom {
            width: 100%;
            padding: 6px 4px;
            border: none !important;
            border-bottom: 1px solid #ced4da !important;
            border-radius: 0 !important;
            font-size: 13px;
            background: transparent !important;
            transition: border-color 0.2s;
            box-shadow: none !important;
        }
        .form-control-sm-custom:focus,
        .select-sm-custom:focus {
            border-bottom-color: #667eea !important;
            outline: none !important;
        }
        .form-control-sm-custom:disabled,
        .select-sm-custom:disabled {
            opacity: 0.7;
            cursor: not-allowed;
            border-bottom-color: #dee2e6 !important;
        }
        .form-control-sm-custom::placeholder,
        .select-sm-custom::placeholder {
            color: #adb5bd;
        }
        .select-sm-custom {
            padding-right: 20px;
            appearance: none;
            background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='8' viewBox='0 0 12 8'%3E%3Cpath d='M1 1l5 5 5-5' stroke='%236c757d' stroke-width='1.5' fill='none' stroke-linecap='round'/%3E%3C/svg%3E");
            background-repeat: no-repeat;
            background-position: right 4px center;
        }
        .select-sm-custom::-ms-expand {
            display: none;
        }

        /* Styles for the Mapped status column */
        .relay-mapping-table .mapped-status {
            display: inline-flex;
            align-items: center;
            text-decoration: none;
            font-weight: 600;
            font-size: 13px;
            padding: 3px 10px;
            border-radius: 12px;
            transition: all 0.2s;
        }
        .relay-mapping-table .mapped-status .status-dot {
            display: inline-block;
            width: 10px;
            height: 10px;
            border-radius: 50%;
            margin-right: 6px;
        }
        .relay-mapping-table .mapped-yes {
            color: #155724;
            background: #d4edda;
        }
        .relay-mapping-table .mapped-yes .status-dot {
            background: #28a745;
        }
        .relay-mapping-table .mapped-no {
            color: #721c24;
            background: #f8d7da;
        }
        .relay-mapping-table .mapped-no .status-dot {
            background: #dc3545;
        }
        .relay-mapping-table .mapped-status:hover {
            opacity: 0.8;
            text-decoration: none;
        }
    </style>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">OPC UA Client
                <a href="manual.php?page=opcua.html" class="btn btn-sm btn-outline-info ml-2"><i class="fas fa-question-circle"></i> Help</a>
            </h2>
            <div id="toastContainer" class="toast-container"></div>
            <div id="error_message_opcua" class="error_message"><p><?php echo $_SESSION['error_message_opcua'] ?? ''; unset($_SESSION['error_message_opcua']); ?></p></div>
            <div id="success_message_opcua" class="success_message"><p><?php echo $_SESSION['success_message_opcua'] ?? ''; unset($_SESSION['success_message_opcua']); ?></p></div>

            <div class="card config-card">
                <form action="_assets/admin/admin-opcua-client.php" method="post">
                    <!-- Enable -->
                    <div class="form-group row mb-0">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_opcua_client" name="enable_opcua_client" value="1" <?php echo $checked; ?>>
                                <label class="form-check-label" for="enable_opcua_client"><strong>Enable OPC UA Client</strong></label>
                                <small class="text-muted d-block mt-1">Reads analog values from OPC UA server and maps them to 4 analog output channels.</small>
                            </div>
                        </div>
                    </div>
                    <div id="client_config_section">
                        <hr>
                        <!-- Connection Settings -->
                        <div class="form-group row"><label class="col-sm-2 col-form-label"><strong>Connection Settings</strong></label></div>
                        <div class="form-group row">
                            <label for="client_endpoint" class="col-sm-2 col-form-label">Server Endpoint URL:</label>
                            <div class="col-sm-10"><input type="text" class="form-control" id="client_endpoint" name="client_endpoint" value="<?php echo htmlspecialchars($client_endpoint); ?>" placeholder="opc.tcp://192.168.1.100:4840"><small class="text-muted">Format: opc.tcp://[hostname or IP]:[port]</small></div>
                        </div>
                        <div class="form-group row">
                            <label for="client_appname" class="col-sm-2 col-form-label">Application Name:</label>
                            <div class="col-sm-10"><input type="text" class="form-control" id="client_appname" name="client_appname" value="<?php echo htmlspecialchars($client_appname); ?>" placeholder="GatewayClient"><small class="text-muted">Client application identifier shown to the server</small></div>
                        </div>
                        <div class="form-group row">
                            <label for="client_url" class="col-sm-2 col-form-label">Application URI:</label>
                            <div class="col-sm-10"><input type="text" class="form-control" id="client_url" name="client_url" value="<?php echo htmlspecialchars($client_url); ?>" placeholder="urn:opcua:client"><small class="text-muted">Unique identifier (must match certificate if using security)</small></div>
                        </div>

                        <!-- Security Settings -->
                        <div class="form-group row"><label class="col-sm-2 col-form-label"><strong>Security Settings</strong></label></div>
                        <div class="form-group row">
                            <label for="client_security" class="col-sm-2 col-form-label">Security Policy:</label>
                            <div class="col-sm-10" style="max-width: 600px;">
                                <select class="form-control default_select" id="client_security" name="client_security">
                                    <option value="None" <?php echo $security_none; ?>>None (No encryption)</option>
                                    <option value="Basic256Sha256" <?php echo $security_basic256sha256; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>Basic256Sha256 (Recommended) <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?></option>
                                    <option value="Aes128_Sha256_RsaOaep" <?php echo $security_aes128; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>Aes128_Sha256_RsaOaep <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?></option>
                                    <option value="Aes256_Sha256_RsaPss" <?php echo $security_aes256; ?> <?php echo ($certs_available == 0) ? 'disabled' : ''; ?>>Aes256_Sha256_RsaPss <?php echo ($certs_available == 0) ? '(⚠️ Certs missing)' : ''; ?></option>
                                </select>
                                <small class="text-muted">Encryption algorithm. Must match server configuration.</small>
                                <?php if($certs_available == 0): ?>
                                <div class="security-warning-box mt-2"><i class="fas fa-exclamation-triangle"></i> <strong>Client certificates missing.</strong> Only "None" policy available. <a href="certificates.php">Manage certificates</a></div>
                                <?php endif; ?>
                            </div>
                        </div>
                        <div class="form-group row">
                            <label for="client_security_mode" class="col-sm-2 col-form-label">Security Mode:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_security_mode" name="client_security_mode">
                                    <option value="None" <?php echo $mode_none; ?>>None (No security)</option>
                                    <option value="Sign" <?php echo $mode_sign; ?> <?php echo ($certs_available == 0 || $client_security == 'None') ? 'disabled' : ''; ?>>Sign <span class="security-badge badge-sign">Message signing only</span></option>
                                    <option value="SignAndEncrypt" <?php echo $mode_sign_encrypt; ?> <?php echo ($certs_available == 0 || $client_security == 'None') ? 'disabled' : ''; ?>>Sign and Encrypt <span class="security-badge badge-encrypt">Full encryption</span></option>
                                </select>
                                <small class="text-muted">Message signing and encryption level</small>
                                <?php if($certs_available == 0 && $client_security != 'None'): ?>
                                <div class="security-danger-box mt-2"><i class="fas fa-times-circle"></i> <strong>Security mode disabled.</strong> Client certificates required.</div>
                                <?php endif; ?>
                            </div>
                        </div>

                        <!-- Certificate Status Section -->
                        <div class="form-group row mt-3" >
                            <label class="col-sm-2 col-form-label"><strong>Certificate Status</strong></label>
                            <div class="col-sm-10" style="max-width: 600px;">
                                <div class="security-section-header"><i class="fas fa-info-circle"></i> <small>For security policies other than "None", the client must present its own certificate and private key, and trust the server via its certificate.</small></div>
                                <?php if($certs_available == 1): ?>
                                <div class="security-success-box"><i class="fas fa-check-circle"></i> <strong>All client certificates are available.</strong> Security policies enabled. <div class="mt-2"><span class="cert-status-badge cert-available">✅ Client Certificate</span> <span class="cert-status-badge cert-available">✅ Private Key</span></div><div class="mt-2"><a href="certificates.php" class="btn btn-outline-primary btn-sm"><i class="fas fa-edit"></i> Manage Certificates</a></div></div>
                                <?php else: ?>
                                <div class="security-warning-box"><i class="fas fa-exclamation-triangle"></i> <strong>Certificates missing</strong> – Only SecurityPolicy=None available. <ul class="mt-2 mb-0"><li><strong>Client certificate:</strong> <?php echo $client_cert_available ? '✅' : '❌'; ?> <code><?php echo basename($client_cert_path); ?></code></li><li><strong>Private key:</strong> <?php echo $client_key_available ? '✅' : '❌'; ?> <code><?php echo basename($client_key_path); ?></code></li></ul><div class="mt-2"><a href="certificates.php" class="btn btn-warning btn-sm"><i class="fas fa-certificate"></i> <strong>Upload Certificates Now</strong></a></div></div>
                                <?php endif; ?>
                                <!-- Trustlist -->
                                <div class="mt-3">
                                    <div class="security-section-header" style="background:#e3f2fd;border-left:4px solid #1976d2;"><i class="fas fa-address-book"></i> <strong>Trustlist Status</strong> <small class="text-muted">(Server certificate in trustlist)</small></div>
                                    <?php if($trustlist_has_server_cert == 1): ?>
                                    <div class="security-success-box" id="trustlistStatusBox"><i class="fas fa-check-circle"></i> <strong>Server certificate is in the trustlist</strong><div class="mt-2"><span class="cert-status-badge cert-available">✅ server_cert.der</span><span class="trustlist-badge">In Trustlist</span></div></div>
                                    <?php else: ?>
                                    <div class="security-warning-box" id="trustlistStatusBox"><i class="fas fa-exclamation-triangle"></i> <strong>Server certificate not found in trustlist</strong><ul class="mt-2 mb-0"><li><strong>Missing:</strong> <code>server_cert.der</code></li><li><strong>Required for:</strong> Client trust verification</li></ul><div class="mt-2"><a href="certificates.php" class="btn btn-warning btn-sm"><i class="fas fa-upload"></i> <strong>Add server_cert.der to Trustlist</strong></a></div></div>
                                    <?php endif; ?>
                                    <!-- Trustlist table -->
                                    <?php if(count($trustlist_files) > 0): ?>
                                    <div class="mt-3" id="trustlistTableContainer">
                                        <div class="card"><div class="card-header bg-white py-2"><h6 class="mb-0"><i class="fas fa-list"></i> Trustlist Certificates</h6></div><div class="card-body p-0"><div class="table-responsive"><table class="trustlist-table"><thead><tr><th>Filename</th><th>Size</th><th>Last Modified</th><th>Action</th></tr></thead><tbody>
                                        <?php foreach($trustlist_files as $file): $size_display = ($file['size'] >= 1048576) ? number_format($file['size']/1048576,2).' MB' : (($file['size'] >= 1024) ? number_format($file['size']/1024,2).' KB' : number_format($file['size']).' bytes'); $date_display = ($file['modified'] > 0 && date('Y', $file['modified']) > 1970 && date('Y', $file['modified']) < date('Y')+1) ? date('Y-m-d H:i', $file['modified']) : 'Unknown'; $row_id = 'row-'.md5($file['name']); ?>
                                        <tr id="<?php echo $row_id; ?>" data-filename="<?php echo htmlspecialchars($file['name']); ?>"><td><span class="cert-filename"><?php echo htmlspecialchars($file['name']); ?></span></td><td class="file-size"><?php echo $size_display; ?></td><td class="file-date"><?php echo $date_display; ?></td><td><button class="btn-delete-cert" onclick="deleteCertificate('<?php echo htmlspecialchars($file['name']); ?>','<?php echo $row_id; ?>')" <?php echo $file['writable'] ? '' : 'disabled'; ?>><i class="fas fa-trash"></i> Delete</button></td></tr>
                                        <?php endforeach; ?>
                                        </tbody></table></div></div></div></div>
                                    <?php endif; ?>
                                </div>
                                <!-- Collapsible Guidelines -->
                                <div class="mt-3"><div class="cert-requirements-toggle" onclick="toggleCertRequirements()"><i class="fas fa-chevron-right" id="certChevron"></i> <strong>View Certificate Requirements & Guidelines</strong></div><div id="certRequirementsContent" style="display:none;margin-top:10px;"><div class="p-3 bg-light rounded border">...</div></div></div>
                            </div>
                        </div>

                        <!-- Authentication -->
                        <div class="form-group row"><label class="col-sm-2 col-form-label"><strong>Authentication</strong></label></div>
                        <div class="form-group row">
                            <label for="client_auth_type" class="col-sm-2 col-form-label">Authentication Type:</label>
                            <div class="col-sm-10"><select class="form-control default_select" id="client_auth_type" name="client_auth_type"><option value="Anonymous" <?php echo $auth_anonymous; ?>>Anonymous</option><option value="UserName" <?php echo $auth_username; ?>>Username / Password</option></select></div>
                        </div>
                        <div id="username_fields" style="display: none;">
                            <div class="form-group row"><label for="client_username" class="col-sm-2 col-form-label">Username:</label><div class="col-sm-10"><input type="text" class="form-control" id="client_username" name="client_username" value="<?php echo htmlspecialchars($client_username); ?>" placeholder="Enter username"></div></div>
                            <div class="form-group row"><label for="client_password" class="col-sm-2 col-form-label">Password:</label><div class="col-sm-10"><div class="input-group"><input type="password" class="form-control" id="client_password" name="client_password" value="<?php echo htmlspecialchars($client_password); ?>" placeholder="Enter password" autocomplete="new-password"><div class="input-group-append"><button class="btn btn-outline-secondary" type="button" onclick="togglePasswordVisibility()"><i class="fas fa-eye" id="passwordToggleIcon"></i></button></div></div></div></div>
                        </div>
                        <div class="form-group row"><label for="client_timeout" class="col-sm-2 col-form-label">Session Timeout (ms):</label><div class="col-sm-10"><input type="number" class="form-control" id="client_timeout" name="client_timeout" value="<?php echo $client_timeout; ?>" min="1000" max="120000"><small class="text-muted">How long to wait before session expires</small></div></div>

                        <!-- ===== 4 Analog Output Channels with Mapped Column ===== -->
                        <hr>
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Analog Output Channels</strong></label>
                            <div class="col-sm-10">
                                <p class="text-muted">Define which OPC UA nodes correspond to each analog output channel. The client will read these values and map them to the corresponding analog output (e.g., 4‑20 mA).</p>
                            </div>
                        </div>
                        <div class="form-group row">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="table-responsive">
                                    <table class="table table-bordered table-sm table-vars relay-mapping-table">
                                        <thead>
                                            <tr>
                                                <th width="8%" class="text-center">Channel</th>
                                                <th width="30%">OPC UA Node ID</th>
                                                <th width="18%">Data Type</th>
                                                <th width="10%" class="text-center">Mapped</th>
                                                <th width="34%">Description</th>
                                            </tr>
                                        </thead>
                                        <tbody>
                                        <?php for($i = 1; $i <= 4; $i++):
                                            $node_id = isset($var_data[$i]['node_id']) ? $var_data[$i]['node_id'] : "ns=2;s=AnalogOutput$i";
                                            $data_type = isset($var_data[$i]['data_type']) ? $var_data[$i]['data_type'] : 'Double';
                                            $description = isset($var_data[$i]['description']) ? $var_data[$i]['description'] : "Analog Output $i";
                                            $badge_class = ($data_type == 'Float') ? 'badge-float' : (in_array($data_type, ['Byte','UInt16','UInt32','UInt64']) ? 'badge-integer' : 'badge-double');

                                            // Determine mapped status from analog_output table
                                            $mapped = false;
                                            if (isset($analog_outputs[$i]) && 
                                                $analog_outputs[$i]['source'] == 1 && 
                                                $analog_outputs[$i]['mapping_protocol'] == 4) {
                                                $mapped = true;
                                            }
                                        ?>
                                        <tr class="mapping-row">
                                            <td class="text-center"><strong><?php echo $i; ?></strong></td>
                                            <td>
                                                <input type="text" class="form-control-sm-custom" name="node_id[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($node_id); ?>" placeholder="ns=2;s=AnalogOutput<?php echo $i; ?>">
                                                <small class="text-muted" style="font-size:10px;">e.g., ns=2;s=AnalogOutput<?php echo $i; ?></small>
                                            </td>
                                            <td>
                                                <select class="select-sm-custom" name="data_type[<?php echo $i; ?>]" onchange="updateDataTypeInfo(this, <?php echo $i; ?>)">
                                                    <optgroup label="Floating Point">
                                                        <option value="Double" <?php echo ($data_type == 'Double') ? 'selected' : ''; ?>>Double (64‑bit float)</option>
                                                        <option value="Float" <?php echo ($data_type == 'Float') ? 'selected' : ''; ?>>Float (32‑bit)</option>
                                                    </optgroup>
                                                    <optgroup label="Unsigned Integers">
                                                        <option value="Byte" <?php echo ($data_type == 'Byte') ? 'selected' : ''; ?>>Byte (UInt8) - 8-bit unsigned (0-255)</option>
                                                        <option value="UInt16" <?php echo ($data_type == 'UInt16') ? 'selected' : ''; ?>>UInt16 - 16-bit unsigned (0-65,535)</option>
                                                        <option value="UInt32" <?php echo ($data_type == 'UInt32') ? 'selected' : ''; ?>>UInt32 - 32-bit unsigned (0-4.29B)</option>
                                                        <option value="UInt64" <?php echo ($data_type == 'UInt64') ? 'selected' : ''; ?>>UInt64 - 64-bit unsigned (0-1.84E19)</option>
                                                    </optgroup>
                                                </select>
                                                <span class="data-type-badge <?php echo $badge_class; ?>" id="badge_<?php echo $i; ?>"><?php echo $data_type; ?></span>
                                            </td>
                                            <td class="text-center align-middle">
                                                <a href="analog-output-config.php?ch=<?php echo $i; ?>" 
                                                   class="mapped-status <?php echo $mapped ? 'mapped-yes' : 'mapped-no'; ?>" 
                                                   title="<?php echo $mapped ? 'Mapped to an OPC UA node' : 'Not mapped to OPC UA'; ?>">
                                                    <span class="status-dot"></span>
                                                    <?php echo $mapped ? 'Yes' : 'No'; ?>
                                                </a>
                                            </td>
                                            <td>
                                                <input type="text" class="form-control-sm-custom" name="description[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($description); ?>" placeholder="Channel description">
                                            </td>
                                        </tr>
                                        <?php endfor; ?>
                                        </tbody>
                                    </table>
                                </div>
                                <small class="text-muted"><i class="fas fa-info-circle"></i> The client reads the specified OPC UA nodes and writes the values to the 4 analog output channels. <strong>Mapped</strong> indicates whether the channel is currently configured to receive values via OPC UA (source=1, protocol=4).</small>
                            </div>
                        </div>

                        <!-- Native OPC UA Format Example -->
                        <hr>
                        <div class="form-group row" ><label class="col-sm-2 col-form-label"><strong>Native OPC UA Format</strong></label><div class="col-sm-10" style="max-width: 600px;"><p class="text-muted">The client receives data in this format:</p><div class="code-block"><span class="comment">// OPC UA Node Structure</span><br>{<br>&nbsp;&nbsp;<span class="string">"NodeId"</span>: <span class="string">"ns=2;s=AnalogOutput1"</span>,<br>&nbsp;&nbsp;<span class="string">"Value"</span>: <span class="number">12.345</span><br>}</div><small class="text-muted">The <strong>Value</strong> is written to the corresponding analog output channel.</small></div></div>
                    </div>

                    <hr>
                    <div class="form-group row"><label class="col-sm-2 col-form-label">Features:</label><div class="col-sm-10"><p><span style="padding-left:20px;">- Connects to any OPC UA server</span><br><span style="padding-left:20px;">- Reads analog values (Double, Float, UInt8–64) from server nodes</span><br><span style="padding-left:20px;">- Maps 4 server nodes to 4 analog output channels</span><br><span style="padding-left:20px;">- Supports multiple security policies and authentication</span></p></div></div>

                    <div class="card-footer bg-white"><button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save Configuration</button></div>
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
            if (!enableCheckbox || !enableCheckbox.checked) {
                return;
            }
            const policy = securityPolicy.value;
            const isNone = (policy === 'None');
            const modeOptions = securityMode.querySelectorAll('option');
            modeOptions.forEach(opt => {
                if (opt.value === 'None') {
                    opt.disabled = false;
                } else {
                    opt.disabled = (isNone || !certsAvailable);
                }
            });
            if (isNone) {
                securityMode.value = 'None';
            } else if (securityMode.value === 'None' && certsAvailable) {
                securityMode.value = 'SignAndEncrypt';
            }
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

        function updateDataTypeInfo(select, channel) {
            const dataType = select.value;
            const badge = document.getElementById('badge_' + channel);
            if (badge) {
                badge.textContent = dataType;
                badge.className = 'data-type-badge';
                if (dataType === 'Double' || dataType === 'Float') {
                    badge.classList.add('badge-double');
                } else {
                    badge.classList.add('badge-integer');
                }
            }
        }

        function deleteCertificate(filename, rowId) {
            if (!confirm(`Are you sure you want to delete the certificate file: "${filename}"?\n\nThis action cannot be undone!`)) {
                return;
            }
            const row = document.getElementById(rowId);
            if (!row) {
                showToast('Error: Row not found', 'error');
                return;
            }
            const button = row.querySelector('.btn-delete-cert');
            if (button) {
                button.disabled = true;
                button.innerHTML = '<span class="spinner-border spinner-border-sm" role="status" aria-hidden="true"></span>';
            }
            const formData = new FormData();
            formData.append('delete_certificate', '1');
            formData.append('filename', filename);
            const url = window.location.pathname;
            fetch(url, {
                method: 'POST',
                body: formData,
                headers: { 'X-Requested-With': 'XMLHttpRequest' }
            })
            .then(response => {
                const contentType = response.headers.get('content-type');
                if (!contentType || !contentType.includes('application/json')) {
                    throw new Error('Server returned non-JSON response');
                }
                return response.json();
            })
            .then(data => {
                if (data.success) {
                    row.classList.add('row-deleting');
                    setTimeout(() => {
                        row.remove();
                        showToast(data.message, 'success');
                        const remainingRows = document.querySelectorAll('#trustlistBody tr').length;
                        updateTrustlistStatus(remainingRows);
                    }, 400);
                } else {
                    if (button) {
                        button.disabled = false;
                        button.innerHTML = '<i class="fas fa-trash"></i> Delete';
                    }
                    showToast(data.message, 'error');
                }
            })
            .catch(error => {
                console.error('Fetch error:', error);
                if (button) {
                    button.disabled = false;
                    button.innerHTML = '<i class="fas fa-trash"></i> Delete';
                }
                showToast('Error: ' + error.message, 'error');
            });
        }

        function updateTrustlistStatus(count) {
            const statusBox = document.getElementById('trustlistStatusBox');
            const tableContainer = document.getElementById('trustlistTableContainer');
            if (statusBox) {
                if (count === 0) {
                    const parent = statusBox.parentElement;
                    const newHtml = `
                        <div class="security-warning-box" id="trustlistStatusBox">
                            <i class="fas fa-exclamation-triangle"></i> 
                            <strong>No Server Certificates in Trustlist</strong>
                            <div class="mt-2">
                                <a href="certificates.php" class="btn btn-warning btn-sm">
                                    <i class="fas fa-upload"></i> <strong>Add server_cert.der</strong>
                                </a>
                            </div>
                        </div>
                    `;
                    const tempDiv = document.createElement('div');
                    tempDiv.innerHTML = newHtml;
                    const newElement = tempDiv.firstElementChild;
                    if (statusBox.parentNode) {
                        statusBox.parentNode.replaceChild(newElement, statusBox);
                    }
                    if (tableContainer) {
                        tableContainer.style.display = 'none';
                    }
                } else {
                    // Update the count inside the box if needed
                    const currentHtml = statusBox.innerHTML;
                    const updatedHtml = currentHtml.replace(
                        /<strong>Trustlist has \d+ certificate\(s\)<\/strong>/,
                        `<strong>Trustlist has ${count} certificate(s)</strong>`
                    );
                    if (updatedHtml !== currentHtml) {
                        statusBox.innerHTML = updatedHtml;
                    }
                }
            }
        }

        function showToast(message, type = 'success') {
            const container = document.getElementById('toastContainer');
            if (!container) return;
            const toast = document.createElement('div');
            toast.className = `toast toast-${type}`;
            const icon = type === 'success' ? 'fa-check-circle' : 'fa-exclamation-circle';
            const color = type === 'success' ? '#28a745' : '#dc3545';
            toast.innerHTML = `
                <span class="toast-message">
                    <i class="fas ${icon}" style="color: ${color}; margin-right: 10px;"></i>
                    ${message}
                </span>
                <button class="toast-close" onclick="this.parentElement.remove()">&times;</button>
            `;
            container.appendChild(toast);
            setTimeout(() => {
                if (toast.parentElement) {
                    toast.style.opacity = '0';
                    toast.style.transition = 'opacity 0.3s ease';
                    setTimeout(() => {
                        if (toast.parentElement) {
                            toast.remove();
                        }
                    }, 300);
                }
            }, 5000);
        }

        // Event listeners
        document.addEventListener('DOMContentLoaded', function() {
            toggleConfig();
            toggleAuthFields();
            updateSecurityOptions();
        });

        if (enableCheckbox) enableCheckbox.addEventListener('change', toggleConfig);
        if (authType) authType.addEventListener('change', toggleAuthFields);
        if (securityPolicy) securityPolicy.addEventListener('change', updateSecurityOptions);
        if (securityMode) securityMode.addEventListener('change', updateSecurityOptions);

        // Auto-hide messages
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