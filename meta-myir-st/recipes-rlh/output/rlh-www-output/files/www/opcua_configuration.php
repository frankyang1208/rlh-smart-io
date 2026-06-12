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

// Checkbox checked state
$checked = ($enabled == 1) ? 'checked="checked"' : '';

// Security Policy options
$security_none = ($client_security == 'None') ? 'selected="selected"' : '';
$security_basic128 = ($client_security == 'Basic128Rsa15') ? 'selected="selected"' : '';
$security_basic256 = ($client_security == 'Basic256') ? 'selected="selected"' : '';
$security_basic256sha256 = ($client_security == 'Basic256Sha256') ? 'selected="selected"' : '';

// Security Mode options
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
            
            <div class="card mb-4">    
                <form action="_assets/admin/admin-opcua.php" method="post">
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
                    <div id="client_config_section" style="<?php echo ($enabled == 1) ? 'display: block;' : 'display: none;'; ?>">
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
                                <input type="text" class="form-control" id="client_appname" name="client_appname" value="<?php echo htmlspecialchars($client_appname); ?>" placeholder="GatewayClient">
                                <small class="text-muted">Client application identifier shown to the server</small>
                            </div>
                        </div>
                        
                        <!-- Security Policy -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"><strong>Security Policy</strong></label>
                        </div>
                        <div class="form-group row">
                            <label for="client_security" class="col-sm-2 col-form-label">Security Policy:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_security" name="client_security">
                                    <option value="None" <?php echo $security_none; ?>>None (No encryption)</option>
                                    <option value="Basic128Rsa15" <?php echo $security_basic128; ?>>Basic128Rsa15</option>
                                    <option value="Basic256" <?php echo $security_basic256; ?>>Basic256</option>
                                    <option value="Basic256Sha256" <?php echo $security_basic256sha256; ?>>Basic256Sha256 (Recommended)</option>
                                </select>
                                <small class="text-muted">Encryption algorithm for secure communication</small>
                            </div>
                        </div>
                        <div class="form-group row">
                            <label for="client_security_mode" class="col-sm-2 col-form-label">Security Mode:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="client_security_mode" name="client_security_mode">
                                    <option value="None" <?php echo $mode_none; ?>>None <span class="security-badge badge-none">No security</span></option>
                                    <option value="Sign" <?php echo $mode_sign; ?>>Sign <span class="security-badge badge-sign">Message signing only</span></option>
                                    <option value="SignAndEncrypt" <?php echo $mode_sign_encrypt; ?>>Sign and Encrypt <span class="security-badge badge-encrypt">Full encryption</span></option>
                                </select>
                                <small class="text-muted">Message signing and encryption level</small>
                            </div>
                        </div>
                        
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
                                    <input type="password" class="form-control" id="client_password" name="client_password" value="<?php echo htmlspecialchars($client_password); ?>" placeholder="Enter password">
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
                                                        <option value="Int16" <?php echo ($data_type == 'Int16') ? 'selected' : ''; ?>>Int16</option>
                                                        <option value="Int32" <?php echo ($data_type == 'Int32') ? 'selected' : ''; ?>>Int32</option>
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
        
        function toggleConfig() {
            if (enableCheckbox.checked) {
                clientConfig.style.display = 'block';
                document.querySelectorAll('#client_config_section input, #client_config_section select').forEach(el => {
                    el.disabled = false;
                });
            } else {
                clientConfig.style.display = 'none';
                document.querySelectorAll('#client_config_section input, #client_config_section select').forEach(el => {
                    el.disabled = true;
                });
            }
        }
        
        function toggleAuthFields() {
            if (authType && authType.value === 'UserName') {
                usernameFields.style.display = 'block';
            } else if (usernameFields) {
                usernameFields.style.display = 'none';
            }
        }
        
        if (enableCheckbox) enableCheckbox.addEventListener('change', toggleConfig);
        if (authType) authType.addEventListener('change', toggleAuthFields);
        
        document.addEventListener('DOMContentLoaded', () => {
            toggleConfig();
            if (authType) toggleAuthFields();
        });
    </script>
    
    <?php $con->close(); ?>
    
    <?php require '_assets/includes/foot-include.php'; ?>
    
    </body>
    </html>