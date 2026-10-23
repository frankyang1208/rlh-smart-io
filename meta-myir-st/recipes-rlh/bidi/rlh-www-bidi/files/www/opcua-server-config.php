<?php 
// JSON handler MUST be at the very top, before any output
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
    
    if (empty($filename)) {
        echo json_encode(['success' => false, 'message' => 'No filename provided']);
        exit();
    }
    
    if (strpos($filename, 'client_') !== 0 || pathinfo($filename, PATHINFO_EXTENSION) !== 'der') {
        echo json_encode(['success' => false, 'message' => 'Invalid certificate file']);
        exit();
    }
    
    $trustlist_dir = '/etc/ssl/opcua/certs/server/trustlist/';
    $file_path = $trustlist_dir . $filename;
    
    if (!file_exists($file_path)) {
        echo json_encode(['success' => false, 'message' => 'Certificate file not found']);
        exit();
    }
    
    if (!is_writable($file_path)) {
        echo json_encode(['success' => false, 'message' => 'Cannot delete file - permission denied']);
        exit();
    }
    
    if (unlink($file_path)) {
        echo json_encode(['success' => true, 'message' => 'Certificate deleted successfully']);
    } else {
        echo json_encode(['success' => false, 'message' => 'Failed to delete certificate file']);
    }
    exit();
}

// Regular page load - include everything else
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

// Refresh to prevent premature logout during long sessions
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

// Redirect viewers - they shouldn't access admin config
if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fixed certificate paths - only check server certificates and trustlist
$cert_path = '/etc/ssl/opcua/certs/server/server_cert.der';
$key_path = '/etc/ssl/opcua/certs/server/server_key.der';
$trustlist_dir = '/etc/ssl/opcua/certs/server/trustlist/';

// Check if server certificate files exist on disk
$cert_available = (file_exists($cert_path) && file_exists($key_path)) ? 1 : 0;

// Check if trustlist has any client certificates
$trustlist_has_certs = 0;
if (is_dir($trustlist_dir) && is_readable($trustlist_dir)) {
    $files = glob($trustlist_dir . 'client_*.der');
    if ($files !== false && count($files) > 0) {
        $trustlist_has_certs = 1;
    }
}

// Count client certificates in trustlist - WITH PROPER FILE INFO
$trustlist_count = 0;
$trustlist_files = array();
if (is_dir($trustlist_dir) && is_readable($trustlist_dir)) {
    $files = glob($trustlist_dir . 'client_*.der');
    if ($files !== false) {
        $trustlist_count = count($files);
        // Get file details for display
        foreach ($files as $file) {
            // Clear stat cache to get fresh data
            clearstatcache(true, $file);
            
            // Get file size
            $file_size = @filesize($file);
            if ($file_size === false) {
                $stat = @stat($file);
                $file_size = ($stat !== false && isset($stat['size'])) ? $stat['size'] : 0;
            }
            
            // Get file modification time
            $file_mtime = @filemtime($file);
            if ($file_mtime === false) {
                $stat = @stat($file);
                $file_mtime = ($stat !== false && isset($stat['mtime'])) ? $stat['mtime'] : time();
            }
            
            // Check if file is writable
            $is_writable = is_writable($file);
            
            $trustlist_files[] = array(
                'name' => basename($file),
                'path' => $file,
                'size' => $file_size,
                'modified' => $file_mtime,
                'writable' => $is_writable
            );
        }
        // Sort by filename
        usort($trustlist_files, function($a, $b) {
            return strcmp($a['name'], $b['name']);
        });
    }
}

// ... (rest of your database code remains the same)
$create_server_table = "CREATE TABLE IF NOT EXISTS opcua_server_config (
    id INT PRIMARY KEY DEFAULT 1,
    enabled TINYINT DEFAULT 0,
    server_endpoint VARCHAR(255) DEFAULT 'opc.tcp://0.0.0.0:4840',
    server_name VARCHAR(255) DEFAULT 'OPC UA Server',
    server_url VARCHAR(255) DEFAULT 'urn:opcua:server',
    security_policy VARCHAR(50) DEFAULT 'None',
    security_mode VARCHAR(50) DEFAULT 'None',
    auth_type VARCHAR(50) DEFAULT 'Anonymous',
    username VARCHAR(100) DEFAULT '',
    password VARCHAR(100) DEFAULT '',
    timeout_ms INT DEFAULT 10000,
    scan_interval_ms INT DEFAULT 1000,
    cert_available TINYINT DEFAULT 0,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
)";
mysqli_query($con, $create_server_table);

$create_channels_table = "CREATE TABLE IF NOT EXISTS opcua_server_channels (
    id INT PRIMARY KEY AUTO_INCREMENT,
    channel_number INT NOT NULL UNIQUE,
    channel_name VARCHAR(50) NOT NULL,
    node_id VARCHAR(255) NOT NULL,
    data_type VARCHAR(20) DEFAULT 'Boolean',
    description VARCHAR(255) DEFAULT '',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
)";
mysqli_query($con, $create_channels_table);

// Ensure exactly one server config row exists (id=1)
$check_config = mysqli_query($con, "SELECT id FROM opcua_server_config WHERE id = 1");
if (!$check_config || mysqli_num_rows($check_config) == 0) {
    mysqli_query($con, "INSERT INTO opcua_server_config (id, enabled, server_endpoint, server_name, scan_interval_ms) 
                        VALUES (1, 1, 'opc.tcp://0.0.0.0:4840', 'Gateway OPC UA Server', 1000)");
}

// Pre-populate 4 channels on first run
for($i = 1; $i <= 4; $i++) {
    $check_channel = mysqli_query($con, "SELECT id FROM opcua_server_channels WHERE channel_number = $i");
    if (!$check_channel || mysqli_num_rows($check_channel) == 0) {
        mysqli_query($con, "INSERT INTO opcua_server_channels (channel_number, channel_name, node_id, data_type, description) 
                            VALUES ($i, 'Channel $i', 'ns=2;s=Channel$i', 'Boolean', 'Digital Input Channel $i')");
    }
}

$sql = "SELECT * FROM opcua_server_config WHERE id = 1";
$results = mysqli_query($con, $sql);

if ($results && mysqli_num_rows($results) > 0) {
    $row = mysqli_fetch_assoc($results);
    $enabled = $row['enabled'] ?? 1;
    $server_endpoint = $row['server_endpoint'] ?? 'opc.tcp://0.0.0.0:4840';
    $server_name = $row['server_name'] ?? 'OPC UA Server';
    $server_url = $row['server_url'] ?? 'urn:opcua:server';
    $security_policy = $row['security_policy'] ?? 'None';
    $security_mode = $row['security_mode'] ?? 'None';
    $auth_type = $row['auth_type'] ?? 'Anonymous';
    $server_username = $row['username'] ?? '';
    $server_password = $row['password'] ?? '';
    $timeout_ms = $row['timeout_ms'] ?? 10000;
    $scan_interval_ms = $row['scan_interval_ms'] ?? 1000;
} else {
    $enabled = 1;
    $server_endpoint = 'opc.tcp://0.0.0.0:4840';
    $server_name = 'OPC UA Server';
    $server_url = 'urn:opcua:server';
    $security_policy = 'None';
    $security_mode = 'None';
    $auth_type = 'Anonymous';
    $server_username = '';
    $server_password = '';
    $timeout_ms = 10000;
    $scan_interval_ms = 1000;
}

// --- MODIFIED SQL: add LEFT JOIN to input table to get publish status ---
$channels_sql = "SELECT c.*, COALESCE(i.pair, 0) as publish 
                 FROM opcua_server_channels c 
                 LEFT JOIN input i ON i.id = (c.channel_number - 1) 
                 ORDER BY c.channel_number ASC";
$channels_results = mysqli_query($con, $channels_sql);
$channels = array();
if ($channels_results && mysqli_num_rows($channels_results) > 0) {
    while ($channel_row = mysqli_fetch_assoc($channels_results)) {
        $channels[$channel_row['channel_number']] = $channel_row;
    }
}

$checked = ($enabled == 1) ? 'checked="checked"' : '';

// Security policies
$security_none = ($security_policy == 'None') ? 'selected="selected"' : '';
$security_basic256sha256 = ($security_policy == 'Basic256Sha256') ? 'selected="selected"' : '';
$security_aes128 = ($security_policy == 'Aes128_Sha256_RsaOaep') ? 'selected="selected"' : '';
$security_aes256 = ($security_policy == 'Aes256_Sha256_RsaPss') ? 'selected="selected"' : '';

$mode_none = ($security_mode == 'None') ? 'selected="selected"' : '';
$mode_sign = ($security_mode == 'Sign') ? 'selected="selected"' : '';
$mode_sign_encrypt = ($security_mode == 'SignAndEncrypt') ? 'selected="selected"' : '';

$auth_anonymous = ($auth_type == 'Anonymous') ? 'selected="selected"' : '';
$auth_username = ($auth_type == 'UserName') ? 'selected="selected"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>

    <title>OPC UA Server Configuration</title>
    <style>
        /* ... (keep all your existing CSS) ... */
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
        
        .channels-table-container {
            background: white;
            border-radius: 8px;
            overflow-x: auto;
        }
        .channels-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 14px;
        }
        .channels-table thead th {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 12px 10px;
            font-weight: 600;
            text-align: center;
            border: none;
            font-size: 13px;
        }
        .channels-table tbody tr {
            border-bottom: 1px solid #e9ecef;
            transition: background 0.2s;
        }
        .channels-table tbody tr:hover {
            background: #f8f9fa;
        }
        .channels-table tbody td {
            padding: 12px 10px;
            vertical-align: middle;
        }
        .channel-number {
            font-size: 18px;
            font-weight: bold;
            color: #667eea;
            text-align: center;
        }
        /* --- Borderless input fields for channels --- */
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
        .badge-integer { background: #e3f2fd; color: #1976d2; }
        .badge-boolean { background: #e8f5e9; color: #388e3c; }
        .badge-string { background: #fff3e0; color: #f57c00; }
        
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
        
        @media (max-width: 768px) {
            .channels-table thead th {
                font-size: 11px;
                padding: 8px 5px;
            }
            .channels-table tbody td {
                padding: 8px 5px;
            }
        }
        
        .channels-table-container::-webkit-scrollbar {
            height: 8px;
        }
        .channels-table-container::-webkit-scrollbar-track {
            background: #f1f1f1;
            border-radius: 10px;
        }
        .channels-table-container::-webkit-scrollbar-thumb {
            background: #888;
            border-radius: 10px;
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
        
        .fixed-path {
            font-family: 'Courier New', monospace;
            font-size: 13px;
            background: #f8f9fa;
            padding: 4px 8px;
            border-radius: 4px;
            border: 1px solid #dee2e6;
        }

        .input-group .btn-outline-secondary {
            border-color: #ced4da;
            border-left: none;
        }
        .input-group .btn-outline-secondary:hover {
            background-color: #f8f9fa;
        }

        /* Trustlist table styles - COMPACT VERSION */
        .trustlist-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 13px;
        }
        .trustlist-table thead th {
            background: #f8f9fa;
            padding: 8px 10px;
            font-weight: 600;
            border-bottom: 2px solid #dee2e6;
            text-align: left;
            font-size: 12px;
        }
        .trustlist-table tbody td {
            padding: 6px 10px;
            border-bottom: 1px solid #e9ecef;
            vertical-align: middle;
            font-size: 12px;
        }
        .trustlist-table tbody tr {
            transition: all 0.3s ease;
        }
        .trustlist-table tbody tr:hover {
            background: #f8f9fa;
        }
        .trustlist-table .file-size {
            font-size: 11px;
            color: #6c757d;
        }
        .trustlist-table .file-date {
            font-size: 11px;
            color: #6c757d;
        }
        .cert-filename {
            font-family: 'Courier New', monospace;
            font-size: 11px;
            background: #f1f3f5;
            padding: 2px 6px;
            border-radius: 3px;
        }
        .btn-delete-cert {
            color: #dc3545;
            padding: 2px 10px;
            font-size: 11px;
            border: 1px solid #dc3545;
            border-radius: 4px;
            background: transparent;
            transition: all 0.2s;
            cursor: pointer;
            white-space: nowrap;
        }
        .btn-delete-cert:hover:not(:disabled) {
            background: #dc3545;
            color: white;
        }
        .btn-delete-cert:disabled {
            opacity: 0.4;
            cursor: not-allowed;
        }
        .btn-delete-cert .spinner-border {
            width: 12px;
            height: 12px;
            border-width: 2px;
        }
        .trustlist-table .action-cell {
            text-align: center;
            width: 80px;
        }
        .trustlist-table .filename-cell {
            width: 40%;
        }
        .trustlist-table .size-cell {
            width: 15%;
        }
        .trustlist-table .date-cell {
            width: 30%;
        }
        
        /* Toast notification */
        .toast-container {
            position: fixed;
            top: 80px;
            right: 20px;
            z-index: 9999;
            max-width: 400px;
        }
        .toast {
            background: white;
            border-radius: 8px;
            box-shadow: 0 4px 12px rgba(0,0,0,0.15);
            padding: 15px 20px;
            margin-bottom: 10px;
            border-left: 4px solid #28a745;
            animation: slideIn 0.3s ease;
            display: flex;
            align-items: center;
            justify-content: space-between;
        }
        .toast-error {
            border-left-color: #dc3545;
        }
        .toast-success {
            border-left-color: #28a745;
        }
        .toast .toast-message {
            flex: 1;
            font-size: 14px;
        }
        .toast .toast-close {
            background: none;
            border: none;
            font-size: 20px;
            color: #6c757d;
            cursor: pointer;
            padding: 0 5px;
        }
        .toast .toast-close:hover {
            color: #343a40;
        }
        
        @keyframes slideIn {
            from {
                transform: translateX(100%);
                opacity: 0;
            }
            to {
                transform: translateX(0);
                opacity: 1;
            }
        }
        
        .row-deleting {
            animation: fadeOut 0.4s ease forwards;
        }
        @keyframes fadeOut {
            from {
                opacity: 1;
                transform: scale(1);
            }
            to {
                opacity: 0;
                transform: scale(0.95);
            }
        }
        /* Additional style for publish badge and link */
        .publish-badge {
            display: inline-block;
            padding: 2px 8px;
            border-radius: 12px;
            font-size: 11px;
            font-weight: 600;
        }
        .publish-badge-yes {
            background: #d4edda;
            color: #155724;
        }
        .publish-badge-no {
            background: #f8d7da;
            color: #721c24;
        }
        .publish-edit-link {
            font-size: 12px;
            margin-left: 4px;
            color: #6c757d;
            text-decoration: none;
        }
        .publish-edit-link:hover {
            color: #007bff;
        }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">OPC UA Server Configuration
            <!-- Help link to manual -->
                <a href="manual.php?page=opcua-server.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <!-- Toast Notification Container -->
            <div id="toastContainer" class="toast-container"></div>
            
            <div id="error_message_opcua_server" class="error_message">
                <p>
                    <?php 
                        $error_message = $_SESSION['error_message_opcua_server'] ?? '';
                        echo $error_message;
                        unset($_SESSION['error_message_opcua_server']);
                    ?>
                </p>
            </div>
            <div id="success_message_opcua_server" class="success_message">
                <p>
                    <?php 
                        $success_message = $_SESSION['success_message_opcua_server'] ?? '';
                        echo $success_message;
                        unset($_SESSION['success_message_opcua_server']);
                    ?>
                </p>
            </div>
            
            <!-- Server Configuration Card -->
            <div class="card config-card" id="server_config_card">
                <form action="_assets/admin/admin-opcua-server.php" method="post">
                    <div class="card-header bg-white">
                        <h5 class="mb-0">Server Configuration</h5>
                    </div>
                    <div class="card-body">
                        <!-- Enable/Disable -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="enable_opcua_server" name="enable_opcua_server" value="1" <?php echo $checked; ?>>
                                    <label class="form-check-label" for="enable_opcua_server">
                                        <strong>Enable OPC UA Server</strong>
                                    </label>
                                    <small class="text-muted d-block mt-1">
                                        When enabled, the server will publish 8 digital input channels for OPC UA clients to read
                                    </small>
                                </div>
                            </div>
                        </div>
                        
                        <div id="server_config_section">
                            <hr>
                            
                            <!-- Server Settings -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label"><strong>Server Settings</strong></label>
                            </div>
                            <div class="form-group row">
                                <label for="server_endpoint" class="col-sm-2 col-form-label">Server Endpoint:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="server_endpoint" name="server_endpoint" value="<?php echo htmlspecialchars($server_endpoint); ?>" placeholder="opc.tcp://0.0.0.0:4840">
                                    <small class="text-muted">Format: opc.tcp://[IP]:[port] (use 0.0.0.0 to listen on all interfaces)</small>
                                </div>
                            </div>
                            <div class="form-group row">
                                <label for="server_name" class="col-sm-2 col-form-label">Server Name:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="server_name" name="server_name" value="<?php echo htmlspecialchars($server_name); ?>" placeholder="OPC UA Server">
                                    <small class="text-muted">Display name shown to connecting clients</small>
                                </div>
                            </div>
                            <div class="form-group row">
                                <label for="server_url" class="col-sm-2 col-form-label">Application URI:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="server_url" name="server_url" value="<?php echo htmlspecialchars($server_url); ?>" placeholder="urn:opcua:server">
                                    <small class="text-muted">Unique identifier for this server instance (must match certificate if using security)</small>
                                </div>
                            </div>
                            
                            <!-- Security Settings -->
                            <div class="form-group row mt-3">
                                <label class="col-sm-2 col-form-label"><strong>Security Settings</strong></label>
                            </div>
                            
                            <!-- Security Policy -->
                            <div class="form-group row">
                                <label for="security_policy" class="col-sm-2 col-form-label">Security Policy:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="security_policy" name="security_policy">
                                        <option value="None" <?php echo $security_none; ?>>None (No encryption)</option>
                                        <option value="Basic256Sha256" <?php echo $security_basic256sha256; ?> <?php echo ($cert_available == 0) ? 'disabled' : ''; ?>>
                                            Basic256Sha256 <?php echo ($cert_available == 0) ? '(⚠️ No cert)' : ''; ?>
                                        </option>
                                        <option value="Aes128_Sha256_RsaOaep" <?php echo $security_aes128; ?> <?php echo ($cert_available == 0) ? 'disabled' : ''; ?>>
                                            Aes128_Sha256_RsaOaep <?php echo ($cert_available == 0) ? '(⚠️ No cert)' : ''; ?>
                                        </option>
                                        <option value="Aes256_Sha256_RsaPss" <?php echo $security_aes256; ?> <?php echo ($cert_available == 0) ? 'disabled' : ''; ?>>
                                            Aes256_Sha256_RsaPss <?php echo ($cert_available == 0) ? '(⚠️ No cert)' : ''; ?>
                                        </option>
                                    </select>
                                    <small class="text-muted">Encryption algorithm for secure communication</small>
                                    <?php if($cert_available == 0): ?>
                                    <div class="security-warning-box mt-2" style="max-width: 600px;">
                                        <i class="fas fa-exclamation-triangle"></i> 
                                        <strong>Server certificates not available.</strong> Only "None" policy is available. 
                                        <a href="certificates.php" class="alert-link">Manage the certificates first</a>
                                    </div>
                                    <?php endif; ?>
                                </div>
                            </div>
                            
                            <!-- Security Mode -->
                            <div class="form-group row">
                                <label for="security_mode" class="col-sm-2 col-form-label">Security Mode:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="security_mode" name="security_mode">
                                        <option value="None" <?php echo $mode_none; ?>>None <span class="security-badge badge-none">No security</span></option>
                                        <option value="Sign" <?php echo $mode_sign; ?> <?php echo ($cert_available == 0 || $security_policy == 'None') ? 'disabled' : ''; ?>>Sign <span class="security-badge badge-sign">Message signing only</span></option>
                                        <option value="SignAndEncrypt" <?php echo $mode_sign_encrypt; ?> <?php echo ($cert_available == 0 || $security_policy == 'None') ? 'disabled' : ''; ?>>Sign and Encrypt <span class="security-badge badge-encrypt">Full encryption</span></option>
                                    </select>
                                    <small class="text-muted">Message signing and encryption level</small>
                                    <?php if($cert_available == 0 && ($security_policy != 'None')): ?>
                                    <div class="security-danger-box mt-2" style="max-width: 600px;">
                                        <i class="fas fa-times-circle"></i> 
                                        <strong>Security mode disabled.</strong> Server certificates must be available to use Sign or SignAndEncrypt.
                                    </div>
                                    <?php endif; ?>
                                </div>
                            </div>
                            
                            <!-- Authentication -->
                            <div class="form-group row mt-3">
                                <label class="col-sm-2 col-form-label"><strong>Authentication</strong></label>
                            </div>
                            <div class="form-group row">
                                <label for="auth_type" class="col-sm-2 col-form-label">Authentication Type:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="auth_type" name="auth_type">
                                        <option value="Anonymous" <?php echo $auth_anonymous; ?>>Anonymous (No authentication)</option>
                                        <option value="UserName" <?php echo $auth_username; ?>>Username / Password</option>
                                    </select>
                                    <small class="text-muted">Client authentication method</small>
                                </div>
                            </div>
                            <div id="username_fields" style="<?php echo ($auth_type == 'UserName') ? 'display: block;' : 'display: none;'; ?>">
                                <div class="form-group row">
                                    <label for="server_username" class="col-sm-2 col-form-label">Username:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" id="server_username" name="server_username" 
                                               value="<?php echo htmlspecialchars($server_username); ?>" 
                                               placeholder="Enter username"
                                               autocomplete="username">
                                    </div>
                                </div>
                                <div class="form-group row">
                                    <label for="server_password" class="col-sm-2 col-form-label">Password:</label>
                                    <div class="col-sm-10">
                                        <div class="input-group">
                                            <input type="password" class="form-control" id="server_password" name="server_password" 
                                                   value="<?php echo htmlspecialchars($server_password); ?>" 
                                                   placeholder="Enter password" 
                                                   autocomplete="current-password">
                                            <div class="input-group-append">
                                                <button class="btn btn-outline-secondary" type="button" onclick="togglePasswordVisibility()">
                                                    <i class="fas fa-eye" id="passwordToggleIcon"></i>
                                                </button>
                                            </div>
                                        </div>
                                        <?php if($auth_type == 'UserName' && $security_policy == 'None'): ?>
                                        <div class="security-danger-box mt-2" style="max-width: 600px;">
                                            <i class="fas fa-exclamation-triangle"></i> 
                                            <strong>SECURITY WARNING:</strong> Password will be transmitted in <strong>PLAIN TEXT</strong> 
                                            because no encryption is enabled. This is highly insecure!
                                        </div>
                                        <?php endif; ?>
                                    </div>
                                </div>
                            </div>
                            
                            <!-- Session & Performance -->
                            <div class="form-group row mt-3">
                                <label class="col-sm-2 col-form-label"><strong>Session & Performance</strong></label>
                            </div>
                            <div class="form-group row">
                                <label for="timeout_ms" class="col-sm-2 col-form-label">Session Timeout (ms):</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="timeout_ms" name="timeout_ms" value="<?php echo $timeout_ms; ?>" min="1000" max="120000" step="1000">
                                    <small class="text-muted">How long to wait before session expires (1000 - 120000 ms)</small>
                                </div>
                            </div>
                            <div class="form-group row">
                                <label for="scan_interval_ms" class="col-sm-2 col-form-label">Scan Interval (ms):</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="scan_interval_ms" name="scan_interval_ms" value="<?php echo $scan_interval_ms; ?>" min="5" max="60000">
                                    <small class="text-muted">
                                        <i class="fas fa-chart-line"></i> 
                                        How often the server reads and updates channel values. 
                                        Recommended: 1000ms (1 second) for most applications.
                                    </small>
                                </div>
                            </div>
                            
                            <!-- Certificate Status -->
                            <div class="form-group row mt-3">
                                <label class="col-sm-2 col-form-label"><strong><i class="fas fa-certificate"></i> Certificate Status</strong></label>
                                <div class="col-sm-10">
                                    <!-- Server Certificate Status -->
                                    <?php if($cert_available == 1): ?>
                                    <div class="security-success-box" style="max-width: 600px;">
                                        <i class="fas fa-check-circle"></i> 
                                        <strong>Server Certificates Available</strong> - All security policies are enabled.
                                        <br>Certificate: <code>server_cert.der</code> | Private Key: <code>server_key.der</code>
                                    </div>
                                    <?php else: ?>
                                    <div class="security-danger-box" style="max-width: 600px;">
                                        <i class="fas fa-times-circle"></i> 
                                        <strong>Server Certificates Missing</strong> - Only SecurityPolicy=None available.
                                        <br>Certificate: <code>server_cert.der</code> | Private Key: <code>server_key.der</code>
                                        <div class="mt-2">
                                            <a href="certificates.php" class="btn btn-danger btn-sm">
                                                <i class="fas fa-upload"></i> <strong>Upload Server Certificates</strong>
                                            </a>
                                            <span class="text-muted ml-2">Required for security policies</span>
                                        </div>
                                    </div>
                                    <?php endif; ?>
                                    
                                    <!-- Trustlist Status -->
                                    <?php if($trustlist_has_certs == 1): ?>
                                    <div class="security-info-box mt-2" style="max-width: 600px;" id="trustlistStatusBox">
                                        <i class="fas fa-users"></i> 
                                        <strong>Trustlist has <?php echo $trustlist_count; ?> client certificate(s)</strong>
                                        <?php if($trustlist_count > 0): ?>
                                        <br><small>Client certificates: <?php 
                                            $files = glob($trustlist_dir . 'client_*.der');
                                            if ($files !== false) {
                                                $names = array_map('basename', $files);
                                                echo htmlspecialchars(implode(', ', array_slice($names, 0, 5)));
                                                if (count($names) > 5) echo ', ... and ' . (count($names) - 5) . ' more';
                                            }
                                        ?></small>
                                        <?php endif; ?>
                                        <div class="mt-2" style="max-width: 600px;">
                                            <a href="certificates.php" class="btn btn-info btn-sm">
                                                <i class="fas fa-edit"></i> Manage Trustlist
                                            </a>
                                            <span class="text-muted ml-2">Maximum <?php echo defined('MAX_CLIENT_CERTS') ? MAX_CLIENT_CERTS : '20'; ?> client certificates allowed</span>
                                        </div>
                                    </div>
                                    <?php else: ?>
                                    <div class="security-warning-box mt-2" style="max-width: 600px;" id="trustlistStatusBox">
                                        <i class="fas fa-exclamation-triangle"></i> 
                                        <strong>No Client Certificates in Trustlist</strong>
                                        <div class="mt-2">
                                            <a href="certificates.php" class="btn btn-warning btn-sm">
                                                <i class="fas fa-upload"></i> <strong>Upload Client Certificates</strong>
                                            </a>
                                            <span class="text-muted ml-2">Add client_*.der files to trustlist for client authentication</span>
                                        </div>
                                    </div>
                                    <?php endif; ?>
                                    
                                    <!-- Trustlist Management Table - COMPACT VERSION -->
                                    <?php if($trustlist_count > 0): ?>
                                    <div class="mt-3" id="trustlistTableContainer">
                                        <div class="card">
                                            <div class="card-header bg-white py-2">
                                                <h6 class="mb-0"><i class="fas fa-list"></i> Trustlist Certificates</h6>
                                                <small class="text-muted">Manage client certificates in trustlist</small>
                                            </div>
                                            <div class="card-body p-0">
                                                <div class="table-responsive">
                                                    <table class="trustlist-table" id="trustlistTable">
                                                        <thead>
                                                            <tr>
                                                                <th class="filename-cell">Filename</th>
                                                                <th class="size-cell">Size</th>
                                                                <th class="date-cell">Last Modified</th>
                                                                <th class="action-cell">Action</th>
                                                            </tr>
                                                        </thead>
                                                        <tbody id="trustlistBody">
                                                            <?php foreach($trustlist_files as $file): 
                                                                // Format file size
                                                                $size_display = '0 bytes';
                                                                if ($file['size'] > 0) {
                                                                    if ($file['size'] >= 1048576) {
                                                                        $size_display = number_format($file['size'] / 1048576, 2) . ' MB';
                                                                    } elseif ($file['size'] >= 1024) {
                                                                        $size_display = number_format($file['size'] / 1024, 2) . ' KB';
                                                                    } else {
                                                                        $size_display = number_format($file['size']) . ' bytes';
                                                                    }
                                                                }
                                                                
                                                                // Format date - more compact
                                                                $date_display = 'Unknown';
                                                                $year = date('Y', $file['modified']);
                                                                if ($file['modified'] > 0 && $year > 1970 && $year < date('Y') + 1) {
                                                                    $date_display = date('Y-m-d H:i', $file['modified']);
                                                                }
                                                                
                                                                $row_id = 'row-' . md5($file['name']);
                                                            ?>
                                                            <tr id="<?php echo $row_id; ?>" data-filename="<?php echo htmlspecialchars($file['name']); ?>">
                                                                <td class="filename-cell">
                                                                    <span class="cert-filename"><?php echo htmlspecialchars($file['name']); ?></span>
                                                                </td>
                                                                <td class="file-size"><?php echo $size_display; ?></td>
                                                                <td class="file-date"><?php echo $date_display; ?></td>
                                                                <td class="action-cell">
                                                                    <button class="btn-delete-cert" 
                                                                            onclick="deleteCertificate('<?php echo htmlspecialchars($file['name']); ?>', '<?php echo $row_id; ?>')" 
                                                                            <?php echo (isset($file['writable']) && $file['writable']) ? '' : 'disabled'; ?>
                                                                            title="<?php echo (isset($file['writable']) && $file['writable']) ? 'Delete this certificate' : 'File is not writable - check permissions'; ?>">
                                                                        <i class="fas fa-trash"></i> Delete
                                                                    </button>
                                                                </td>
                                                            </tr>
                                                            <?php endforeach; ?>
                                                        </tbody>
                                                    </table>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                    <?php endif; ?>
                                   
                            <!-- Certificate Requirements - Collapsible -->
                            <div class="mt-3">
                                <div class="cert-requirements-toggle" onclick="toggleCertRequirements()" style="cursor: pointer; color: #007bff; text-decoration: none; user-select: none;">
                                    <i class="fas fa-chevron-right" id="certChevron"></i> 
                                    <strong>View Certificate Requirements & Guidelines</strong>
                                </div>
                                <div id="certRequirementsContent" style="display: none; margin-top: 10px;">
                                    <div class="p-3 bg-light rounded border">
                                        <div class="row mb-3">
                                            <div class="col-md-6">
                                                <h6><i class="fas fa-server text-primary"></i> Server Certificate Requirements:</h6>
                                                <ul class="small" style="padding-left: 20px;">
                                                    <li><strong>Format:</strong> DER (Binary) format accepted</li>
                                                    <li><strong>Certificate:</strong> <code>server_cert.der</code> (must be valid X.509)</li>
                                                    <li><strong>Private Key:</strong> <code>server_key.der</code> (PKCS#8 or PKCS#1)</li>
                                                    <li><strong>Key Length:</strong> RSA 2048-bit or higher recommended</li>
                                                    <li><strong>Location:</strong> <code>/etc/ssl/opcua/certs/</code></li>
                                                </ul>
                                            </div>
                                            <div class="col-md-6">
                                                <h6><i class="fas fa-users text-info"></i> Trustlist Client Certificates:</h6>
                                                <ul class="small" style="padding-left: 20px;">
                                                    <li><strong>Format:</strong> DER (Binary) format accepted</li>
                                                    <li><strong>Naming:</strong> <code>client_*.der</code> (e.g., client_device1.der)</li>
                                                    <li><strong>Max Limit:</strong> <?php echo defined('MAX_CLIENT_CERTS') ? MAX_CLIENT_CERTS : '20'; ?> certificates</li>
                                                    <li><strong>Location:</strong> <code>/etc/ssl/opcua/trustlist/</code></li>
                                                </ul>
                                            </div>
                                        </div>
                                        
                                        <div class="mt-3 p-3 bg-white rounded border">
                                            <h6><i class="fas fa-upload text-success"></i> How to Upload Client Certificates (DER Format):</h6>
                                            <ol class="small" style="padding-left: 20px; margin-bottom: 8px;">
                                                <li><strong>Prepare your client certificate:</strong> Ensure it's in DER format with extension <code>.der</code></li>
                                                <li><strong>Name your certificate file:</strong> Use the format <code>client_*.der</code> (e.g., <code>client_plc1.der</code>, <code>client_pc.der</code>)</li>
                                                <li><strong>Use the web interface:</strong> Navigate to <a href="certificates.php">Certificates Management</a> page to upload your client certificates</li>
                                                <li><strong>Supported client types:</strong> All OPC UA clients (PLCs, SCADA systems, IoT devices, etc.)</li>
                                                <li><strong>Important:</strong> Each client must present a certificate that matches the thumbprint of a certificate in the trustlist</li>
                                            </ol>
                                            <div class="security-info-box mt-2" style="border-left-color: #17a2b8; background: #d1ecf1; padding: 8px 12px;">
                                                <i class="fas fa-info-circle"></i> 
                                                <small><strong>Note:</strong> All client certificates uploaded via the web interface to the trustlist directory <code>/etc/ssl/opcua/trustlist/</code> are automatically recognized by the server.</small>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            <!-- Security Summary -->
                            <div class="form-group row mt-3">
                                <label class="col-sm-2 col-form-label"><strong><i class="fas fa-shield-alt"></i> Security Summary</strong></label>
                                <div class="col-sm-10">
                                    <div class="card">
                                        <div class="card-body">
                                            <div class="row">
                                                <div class="col-md-4">
                                                    <strong>Security Policy:</strong><br>
                                                    <span class="badge <?php echo ($security_policy == 'None') ? 'badge-secondary' : 'badge-success'; ?>">
                                                        <?php echo htmlspecialchars($security_policy); ?>
                                                    </span>
                                                </div>
                                                <div class="col-md-4">
                                                    <strong>Security Mode:</strong><br>
                                                    <span class="badge <?php echo ($security_mode == 'None') ? 'badge-secondary' : (($security_mode == 'Sign') ? 'badge-warning' : 'badge-success'); ?>">
                                                        <?php echo htmlspecialchars($security_mode); ?>
                                                    </span>
                                                </div>
                                                <div class="col-md-4">
                                                    <strong>Authentication:</strong><br>
                                                    <span class="badge <?php echo ($auth_type == 'Anonymous') ? 'badge-secondary' : 'badge-info'; ?>">
                                                        <?php echo htmlspecialchars($auth_type); ?>
                                                    </span>
                                                </div>
                                            </div>
                                            <hr>
                                            <div class="row">
                                                <div class="col-md-4">
                                                    <strong>Server Certificate:</strong><br>
                                                    <span class="badge <?php echo ($cert_available == 1) ? 'badge-success' : 'badge-danger'; ?>">
                                                        <?php echo ($cert_available == 1) ? '✅ Available' : '❌ Missing'; ?>
                                                    </span>
                                                </div>
                                                <div class="col-md-4">
                                                    <strong>Trustlist:</strong><br>
                                                    <span class="badge <?php echo ($trustlist_has_certs == 1) ? 'badge-success' : 'badge-warning'; ?>">
                                                        <?php echo ($trustlist_has_certs == 1) ? '✅ ' . $trustlist_count . ' client(s)' : '⚠️ No clients'; ?>
                                                    </span>
                                                </div>
                                                <div class="col-md-4">
                                                    <strong>Max Client Certs:</strong><br>
                                                    <span class="badge badge-secondary">
                                                        <?php echo defined('MAX_CLIENT_CERTS') ? MAX_CLIENT_CERTS : '20'; ?>
                                                    </span>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                        </div>
                    </div>
                    <div class="card-footer bg-white">
                        <button type="submit" class="btn btn-primary" name="submit_server">
                            <i class="fas fa-save"></i> Save Server Configuration
                        </button>
                    </div>
                </form>
            </div>
           
                       <!-- ===== CHANNEL CONFIGURATION (SHARED) ===== -->
            <div id="channel-config" class="section-anchor">
                <div class="card config-card" id="channel_config_card">
                    <div class="card-header bg-white">
                        <h5 class="mb-0"><i class="fas fa-sliders-h"></i> Channel Configuration
                        <small class="text-muted">Configure the 8 digital input channels – used by both Server and Publisher modes. The "Publish" status is set in the INPUT configuration.</small>
                    </div>
                    <div class="card-body p-0">
                        <form action="_assets/admin/admin-opcua-server.php" method="post">
                            <input type="hidden" name="update_channels" value="1">
                            <div class="channels-table-container">
                                <table class="channels-table">
                                    <thead>
                                        <tr>
                                            <th width="6%">CH</th>
                                            <th width="14%">Channel Name</th>
                                            <th width="20%">Node ID</th>
                                            <th width="16%">Data Type</th>
                                            <th width="10%">Publish</th>
                                            <th width="28%">Description</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <?php for($i = 1; $i <= 4; $i++): 
                                            $channel_name = isset($channels[$i]['channel_name']) ? $channels[$i]['channel_name'] : "Channel $i";
                                            $node_id = isset($channels[$i]['node_id']) ? $channels[$i]['node_id'] : "ns=2;s=Channel$i";
                                            $data_type = isset($channels[$i]['data_type']) ? $channels[$i]['data_type'] : 'Boolean';
                                            $description = isset($channels[$i]['description']) ? $channels[$i]['description'] : "Digital Input Channel $i";
                                            $publish = isset($channels[$i]['publish']) ? $channels[$i]['publish'] : 0;
                                            
                                            $badge_class = 'badge-integer';
                                            if ($data_type == 'Boolean') $badge_class = 'badge-boolean';
                                            elseif ($data_type == 'String') $badge_class = 'badge-string';
                                            elseif (strpos($data_type, 'UInt') !== false) $badge_class = 'badge-integer';
                                        ?>
                                        <tr>
                                            <td class="channel-number"><?php echo sprintf('%02d', $i); ?></td>
                                            <td>
                                                <input type="text" class="form-control-sm-custom" name="channel_name[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($channel_name); ?>" required placeholder="Channel name">
                                            </td>
                                            <td>
                                                <input type="text" class="form-control-sm-custom" name="node_id[<?php echo $i; ?>]" value="<?php echo htmlspecialchars($node_id); ?>" placeholder="ns=2;s=Channel<?php echo $i; ?>">
                                                <small class="text-muted" style="font-size: 10px;">e.g., ns=2;s=Channel<?php echo $i; ?></small>
                                            </td>
                                            <td>
                                                <select class="select-sm-custom" name="data_type[<?php echo $i; ?>]" onchange="updateDataTypeInfo(this, <?php echo $i; ?>)">
                                                    <optgroup label="Boolean">
                                                        <option value="Boolean" <?php echo ($data_type == 'Boolean') ? 'selected' : ''; ?>>Boolean (True/False)</option>
                                                    </optgroup>
                                                    <optgroup label="Unsigned Integers">
                                                        <option value="Byte" <?php echo ($data_type == 'Byte') ? 'selected' : ''; ?>>Byte (UInt8) - 8-bit unsigned (0-255)</option>
                                                        <option value="UInt16" <?php echo ($data_type == 'UInt16') ? 'selected' : ''; ?>>UInt16 - 16-bit unsigned (0-65,535)</option>
                                                        <option value="UInt32" <?php echo ($data_type == 'UInt32') ? 'selected' : ''; ?>>UInt32 - 32-bit unsigned (0-4.29B)</option>
                                                        <option value="UInt64" <?php echo ($data_type == 'UInt64') ? 'selected' : ''; ?>>UInt64 - 64-bit unsigned (0-1.84E19)</option>
                                                    </optgroup>
                                                    <optgroup label="String">
                                                        <option value="String" <?php echo ($data_type == 'String') ? 'selected' : ''; ?>>String (Text)</option>
                                                    </optgroup>
                                                </select>
                                                <span class="data-type-badge <?php echo $badge_class; ?>" id="badge_<?php echo $i; ?>">
                                                    <?php echo $data_type; ?>
                                                </span>
                                            </td>
                                            <td class="publish-checkbox-cell" style="text-align: center; white-space: nowrap;">
                                                <span class="badge <?php echo ($publish == 1) ? 'badge-success' : 'badge-secondary'; ?>">
                                                    <?php echo ($publish == 1) ? 'Yes' : 'No'; ?>
                                                </span>
                                                <a href="input-config.php?ch=<?php echo $i; ?>" 
                                                   class="text-muted" 
                                                   style="font-size: 12px; margin-left: 4px; text-decoration: none;" 
                                                   title="Configure in INPUT Settings">
                                                    <i class="fas fa-edit"></i>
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
                            <div class="p-3 bg-white" style="border-top: 1px solid #dee2e6;">
                                <button type="submit" class="btn btn-primary" name="submit_channels">
                                    <i class="fas fa-save"></i> Save Channel Configuration
                                </button>
                                <button type="button" class="btn btn-secondary" onclick="resetChannels()">
                                    <i class="fas fa-undo"></i> Reset to Default
                                </button>
                            </div>
                        </form>
                    </div>
                </div>
            </div>
            <!-- END Channel Configuration -->
            
            <!-- Server Info Card -->
            <div id="server_info_card" class="card config-card">
                <div class="card-header bg-white">
                    <h5 class="mb-0"><i class="fas fa-info-circle"></i> OPC UA Server Information</h5>
                </div>
                <div class="card-body">
                    <div class="row">
                        <div class="col-md-6">
                            <h6>Server Details:</h6>
                            <ul class="list-unstyled">
                                <li><strong>Endpoint URL:</strong> <code><?php echo htmlspecialchars($server_endpoint); ?></code></li>
                                <li><strong>Server Name:</strong> <?php echo htmlspecialchars($server_name); ?></li>
                                <li><strong>Application URI:</strong> <code><?php echo htmlspecialchars($server_url); ?></code></li>
                                <li><strong>Available Channels:</strong> 8 Digital Inputs</li>
                                <li><strong>Supported Data Types:</strong> Boolean, UInt8, UInt16, UInt32, UInt64, String</li>
                                <li><strong>Scan Interval:</strong> <?php echo number_format($scan_interval_ms); ?> ms (<?php echo round($scan_interval_ms / 1000, 2); ?> seconds)</li>
                            </ul>
                        </div>
                        <div class="col-md-6">
                            <h6>Security Status:</h6>
                            <ul class="list-unstyled">
                                <li><strong>Security Policy:</strong> <?php echo htmlspecialchars($security_policy); ?></li>
                                <li><strong>Security Mode:</strong> <?php echo htmlspecialchars($security_mode); ?></li>
                                <li><strong>Authentication:</strong> <?php echo htmlspecialchars($auth_type); ?></li>
                                <li><strong>Server Certificate:</strong> <?php echo ($cert_available == 1) ? '✅ Available' : '❌ Missing'; ?></li>
                                <li><strong>Trustlist:</strong> <?php echo ($trustlist_has_certs == 1) ? '✅ ' . $trustlist_count . ' client(s)' : '⚠️ No clients'; ?></li>
                            </ul>
                            <h6 class="mt-3">Connection String for Clients:</h6>
                            <div class="code-block">
                                <span class="comment">// Replace SERVER_IP with actual gateway IP address</span><br>
                                <span class="string"><?php 
                                    $display_endpoint = str_replace('0.0.0.0', 'SERVER_IP', $server_endpoint);
                                    echo htmlspecialchars($display_endpoint); 
                                ?></span>
                            </div>
                            <small class="text-muted mt-2 d-block">
                                <i class="fas fa-info-circle"></i> 
                                Replace SERVER_IP with the actual IP address of this gateway
                            </small>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
    
<script>
    const enableCheckbox = document.getElementById('enable_opcua_server');
    const serverConfig = document.getElementById('server_config_section');
    const channelConfigCard = document.getElementById('channel_config_card');
    const serverInfoCard = document.getElementById('server_info_card');
    const authType = document.getElementById('auth_type');
    const usernameFields = document.getElementById('username_fields');
    const securityPolicy = document.getElementById('security_policy');
    const securityMode = document.getElementById('security_mode');
    const certAvailable = <?php echo $cert_available; ?>;
    
    function toggleConfig() {
        const isEnabled = enableCheckbox && enableCheckbox.checked;
        
        const serverInputs = document.querySelectorAll('#server_config_section input, #server_config_section select');
        const channelInputs = document.querySelectorAll('.channels-table input, .channels-table select');
        const allInputs = [...serverInputs, ...channelInputs];
        
        allInputs.forEach(input => {
            input.disabled = !isEnabled;
        });
        
        if (isEnabled) {
            serverConfig.style.display = 'block';
            channelConfigCard.style.display = 'block';
            serverInfoCard.style.display = 'block';
        } else {
            serverConfig.style.display = 'block';
            channelConfigCard.style.display = 'block';
            serverInfoCard.style.display = 'block';
        }
        
        if (authType && authType.value === 'UserName') {
            usernameFields.style.display = 'block';
            const usernameInputs = usernameFields.querySelectorAll('input');
            usernameInputs.forEach(input => {
                input.disabled = !isEnabled;
            });
        } else if (usernameFields) {
            usernameFields.style.display = 'none';
        }
    }
    
    function toggleAuthFields() {
        const isEnabled = enableCheckbox && enableCheckbox.checked;
        if (authType && authType.value === 'UserName') {
            usernameFields.style.display = 'block';
            const inputs = usernameFields.querySelectorAll('input');
            inputs.forEach(input => {
                input.disabled = !isEnabled;
            });
        } else if (usernameFields) {
            usernameFields.style.display = 'none';
            const inputs = usernameFields.querySelectorAll('input');
            inputs.forEach(input => {
                input.disabled = true;
            });
        }
    }
    
    function updateSecurityOptions() {
        const policy = securityPolicy.value;
        const isNone = (policy === 'None');
        
        const modeOptions = securityMode.querySelectorAll('option');
        modeOptions.forEach(opt => {
            if (opt.value === 'None') {
                opt.disabled = false;
            } else {
                opt.disabled = (isNone || !certAvailable);
            }
        });
        
        if (isNone) {
            securityMode.value = 'None';
        } else if (securityMode.value === 'None' && certAvailable) {
            securityMode.value = 'SignAndEncrypt';
        }
        
        const warningBoxes = document.querySelectorAll('.security-warning-box, .security-danger-box');
        warningBoxes.forEach(box => {
            if (!isNone && certAvailable) {
                box.style.display = 'none';
            } else {
                box.style.display = 'block';
            }
        });
    }
    
    function updateDataTypeInfo(select, channel) {
        const dataType = select.value;
        const badge = document.getElementById(`badge_${channel}`);
        
        if (badge) {
            badge.textContent = dataType;
            badge.className = 'data-type-badge';
            if (dataType === 'Boolean') {
                badge.classList.add('badge-boolean');
            } else if (dataType === 'String') {
                badge.classList.add('badge-string');
            } else {
                badge.classList.add('badge-integer');
            }
        }
    }
    
    function resetChannels() {
        if (confirm('Are you sure you want to reset all channels to default values?')) {
            for (let i = 1; i <= 8; i++) {
                const nameInput = document.querySelector(`input[name="channel_name[${i}]"]`);
                const nodeIdInput = document.querySelector(`input[name="node_id[${i}]"]`);
                const dataTypeSelect = document.querySelector(`select[name="data_type[${i}]"]`);
                const descriptionInput = document.querySelector(`input[name="description[${i}]"]`);
                
                if (nameInput) nameInput.value = `Channel ${i}`;
                if (nodeIdInput) nodeIdInput.value = `ns=2;s=Channel${i}`;
                if (dataTypeSelect) dataTypeSelect.value = 'Boolean';
                if (descriptionInput) descriptionInput.value = `Digital Input Channel ${i}`;
                
                if (dataTypeSelect) updateDataTypeInfo(dataTypeSelect, i);
            }
        }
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

    function togglePasswordVisibility() {
        const passwordInput = document.getElementById('server_password');
        const icon = document.getElementById('passwordToggleIcon');
        
        if (passwordInput.type === 'password') {
            passwordInput.type = 'text';
            icon.className = 'fas fa-eye-slash';
        } else {
            passwordInput.type = 'password';
            icon.className = 'fas fa-eye';
        }
    }
    
    // DELETE CERTIFICATE FUNCTIONALITY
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
            headers: {
                'X-Requested-With': 'XMLHttpRequest'
            }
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
                    <div class="security-warning-box mt-2" style="max-width: 600px;" id="trustlistStatusBox">
                        <i class="fas fa-exclamation-triangle"></i> 
                        <strong>No Client Certificates in Trustlist</strong>
                        <div class="mt-2">
                            <a href="certificates.php" class="btn btn-warning btn-sm">
                                <i class="fas fa-upload"></i> <strong>Upload Client Certificates</strong>
                            </a>
                            <span class="text-muted ml-2">Add client_*.der files to trustlist for client authentication</span>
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
                const currentHtml = statusBox.innerHTML;
                const updatedHtml = currentHtml.replace(
                    /<strong>Trustlist has \d+ client certificate\(s\)<\/strong>/,
                    `<strong>Trustlist has ${count} client certificate(s)</strong>`
                );
                if (updatedHtml !== currentHtml) {
                    statusBox.innerHTML = updatedHtml;
                }
            }
        }
    }
    
    function md5(string) {
        let hash = 0;
        for (let i = 0; i < string.length; i++) {
            const char = string.charCodeAt(i);
            hash = ((hash << 5) - hash) + char;
            hash = hash & hash;
        }
        return Math.abs(hash).toString(36);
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
    
    document.addEventListener('DOMContentLoaded', function() {
        toggleConfig();
        toggleAuthFields();
        updateSecurityOptions();
    });
    
    if (enableCheckbox) enableCheckbox.addEventListener('change', toggleConfig);
    if (authType) authType.addEventListener('change', toggleAuthFields);
    if (securityPolicy) securityPolicy.addEventListener('change', updateSecurityOptions);
    if (securityMode) securityMode.addEventListener('change', updateSecurityOptions);
    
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