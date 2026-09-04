<?php 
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

// Get device type for hardware limits
$device_sql = "SELECT device_type FROM device LIMIT 1";
$device_result = $con->query($device_sql);
$device_type = $device_result ? (int)$device_result->fetch_assoc()['device_type'] : 0;

// Set hardware limits based on device type
if ($device_type == 0) {
    $hardware_max = 20;  // 4-20mA mode
    $hardware_min = 0;
    $hardware_unit = 'mA';
} else {
    $hardware_max = 10;  // 0-10V mode
    $hardware_min = 0;
    $hardware_unit = 'V';
}

require '_assets/includes/head-include.php'; 
?>

<title>Conditional Logic Engine (CLE) - Analog Rules</title>
<style>
    .info-message { font-size: 0.85rem; background-color: #f4f6f9; border-left: 3px solid #6c86a3; padding: 0.75rem; margin-bottom: 1rem; border-radius: 0.375rem; color: #2c3e4e; }
    .info-message.blue { background-color: #eef2fa; border-left-color: #4a6fa5; }
    .info-message.green { background-color: #e8f5e9; border-left-color: #4c9f70; }
    .info-message.orange { background-color: #fff3e0; border-left-color: #e65100; }
    .protocol-tabs { display: flex; gap: 8px; margin-bottom: 20px; flex-wrap: wrap; }
    .protocol-tab { padding: 8px 20px; background: #ffffff; border: 1px solid #dce3ec; border-radius: 30px; cursor: pointer; transition: all 0.2s ease; font-weight: 500; font-size: 0.85rem; color: #4a5b6e; }
    .protocol-tab:hover { background: #eef2f7; border-color: #cbd5e1; }
    .protocol-tab.active { background: #2c3e4e; color: white; border-color: #2c3e4e; }
    .protocol-tab i { margin-right: 8px; }
    .output-group { background: white; border-radius: 10px; margin-bottom: 20px; overflow: hidden; border: 1px solid #e5eaef; box-shadow: 0 1px 2px rgba(0,0,0,0.03); }
    .output-header { background: #f0f3f8; padding: 12px 20px; display: flex; justify-content: space-between; align-items: center; border-bottom: 1px solid #e5eaef; }
    .output-title { font-size: 16px; font-weight: 600; color: #1e2f3e; }
    .output-title i { margin-right: 10px; color: #5c6f87; }
    .rule-card { background: #ffffff; border-radius: 8px; padding: 16px; margin-bottom: 12px; border: 1px solid #edf1f7; transition: all 0.1s ease; position: relative; }
    .rule-card.enabled { border-left: 4px solid #4c9f70; background: #fefefe; }
    .rule-card.disabled { border-left: 4px solid #a0aaba; background: #fbfdfe; opacity: 0.7; }
    .rule-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; flex-wrap: wrap; gap: 10px; }
    .rule-name { font-size: 14px; font-weight: 600; color: #1a2c3e; }
    .rule-actions-buttons { display: flex; gap: 8px; }
    .rule-actions-buttons button { padding: 4px 8px; font-size: 11px; border-radius: 4px; }
    .protocol-badge { display: inline-block; padding: 3px 10px; border-radius: 30px; font-size: 10px; font-weight: 500; margin-left: 8px; background: #eef2f6; color: #2c3e4e; }
    .rule-conditions { background: #f8fafd; padding: 10px 12px; border-radius: 6px; margin: 10px 0; font-size: 12px; border: 1px solid #eef2f8; }
    .condition-item { background: #ffffff; border-radius: 6px; padding: 8px 12px; margin-bottom: 8px; border: 1px solid #e2e8f0; display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 10px; }
    .condition-item:last-child { margin-bottom: 0; }
    .condition-content { flex: 1; }
    .logic-separator { text-align: center; padding: 4px; font-size: 11px; font-weight: bold; color: #6c86a3; background: #f1f5f9; border-radius: 4px; margin: 5px 0; }
    .rule-action { background: #f0f4f9; padding: 5px 12px; border-radius: 30px; margin: 8px 0; font-size: 12px; display: inline-block; color: #2c3e4e; }
    .rule-action-detail { background: #eef2f7; padding: 8px 12px; border-radius: 6px; margin: 6px 0; font-size: 12px; border: 1px dashed #dce3ec; }
    .rule-action-detail strong { color: #2c3e4e; }
    .status-badge { display: inline-block; padding: 3px 10px; border-radius: 30px; font-size: 10px; font-weight: 500; }
    .status-enabled { background: #e3f5ec; color: #2a6e47; }
    .status-disabled { background: #edf1f5; color: #6c7e94; }
    .messages-container { max-height: 400px; overflow-y: auto; }
    .message-item { background: #f8fafd; border: 1px solid #eef2f8; border-radius: 8px; padding: 12px; margin-bottom: 12px; font-family: monospace; font-size: 12px; position: relative; transition: all 0.2s ease; }
    .message-item:hover { border-color: #cbd5e1; }
    .message-item .delete-btn { opacity: 0; transition: opacity 0.2s ease; }
    .message-item:hover .delete-btn { opacity: 1; }
    .message-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; padding-bottom: 6px; border-bottom: 1px solid #e2e8f0; }
    .message-protocol { font-weight: 600; padding: 2px 8px; border-radius: 4px; font-size: 10px; }
    .protocol-mqtt { background: #e3f2fd; color: #1565c0; }
    .protocol-dds { background: #f3e5f5; color: #6a1b9a; }
    .protocol-opcua { background: #fff3e0; color: #e65100; }
    .protocol-rest-api { background: #e8f5e9; color: #2e7d32; }
    .message-time { font-size: 10px; color: #7a8aa0; }
    .message-payload { background: #1e2a3a; color: #e2e8f0; padding: 10px; border-radius: 6px; overflow-x: auto; font-size: 11px; margin-top: 8px; }
    .message-payload pre { margin: 0; white-space: pre-wrap; word-wrap: break-word; }
    .refresh-btn { float: right; margin-top: -5px; }
    .btn-sm { padding: 5px 12px; font-size: 12px; border-radius: 6px; }
    .btn-xs { padding: 2px 6px; font-size: 10px; border-radius: 3px; line-height: 1.5; }
    .btn-primary { background: #2c3e4e; border-color: #2c3e4e; }
    .btn-primary:hover { background: #1f2f3e; border-color: #1f2f3e; }
    .btn-success { background: #4c6a5e; border-color: #4c6a5e; }
    .btn-success:hover { background: #3d5a4e; border-color: #3d5a4e; }
    .btn-info { background: #5c7a8c; border-color: #5c7a8c; }
    .btn-info:hover { background: #4c6a7c; border-color: #4c6a7c; }
    .btn-warning { background: #b66d3a; border-color: #b66d3a; color: white; }
    .btn-warning:hover { background: #a55d2a; border-color: #a55d2a; color: white; }
    .btn-danger { background: #aa5a5a; border-color: #aa5a5a; }
    .btn-danger:hover { background: #8a4a4a; border-color: #8a4a4a; }
    .btn-secondary { background: #8a9bb0; border-color: #8a9bb0; }
    .btn-secondary:hover { background: #7a8ba0; border-color: #7a8ba0; }
    .btn-danger.btn-xs { background: #dc3545; border-color: #dc3545; color: white; }
    .btn-danger.btn-xs:hover { background: #c82333; border-color: #bd2130; }
    .modal-header { background: #2c3e4e; color: white; border-radius: 10px 10px 0 0; border-bottom: none; }
    .modal-header .close { color: white; opacity: 0.8; }
    .success_message, .error_message { display: none; padding: 12px 16px; margin-bottom: 20px; border-radius: 8px; }
    .success_message { background-color: #e6f4ea; color: #2a6e47; border: 1px solid #c8e0d4; }
    .error_message { background-color: #fdf0f0; color: #aa5a5a; border: 1px solid #f0dcdc; }
    .empty-rules { text-align: center; padding: 40px; color: #8a9bb0; }
    .card-header.bg-gradient { background: #eef2f7; color: #1e2f3e; border-bottom: 1px solid #e2e8f0; font-weight: 600; }
    .badge-light { background-color: #eef2f6; color: #2c3e4e; font-weight: normal; padding: 3px 10px; border-radius: 30px; }
    .form-control { border-radius: 6px; border-color: #dce3ec; }
    .form-control:focus { border-color: #8a9bb0; box-shadow: none; }
    .card { border: 1px solid #e5eaef; border-radius: 12px; box-shadow: 0 1px 2px rgba(0,0,0,0.03); }
    .card-body { background: white; }
    .modal-body { max-height: 70vh; overflow-y: auto; }
    hr { border-color: #eef2f6; }
    .json-key { color: #f59e0b; }
    .json-string { color: #10b981; }
    .json-number { color: #3b82f6; }
    .json-boolean { color: #ef4444; }
    .condition-row { background: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; padding: 15px; margin-bottom: 15px; }
    .condition-fields { display: flex; flex-wrap: wrap; gap: 12px; align-items: flex-end; }
    .condition-field { flex: 1; min-width: 120px; }
    .condition-field label { display: block; font-size: 0.7rem; font-weight: 600; margin-bottom: 4px; color: #4a5568; text-transform: uppercase; letter-spacing: 0.5px; }
    .condition-field select, .condition-field input { width: 100%; padding: 6px 10px; font-size: 0.85rem; }
    .condition-delete { display: flex; align-items: center; margin-bottom: 0; }
    .condition-delete button { margin-top: 20px; }
    select.condition-protocol:disabled { background-color: #f0f3f8; cursor: not-allowed; opacity: 0.7; }
    @media (max-width: 768px) { .condition-field { min-width: 100%; } .condition-delete { width: 100%; justify-content: flex-end; } }
    button[onclick="addConditionField()"]:disabled, button[onclick*="openAddRuleModal"]:disabled { opacity: 0.6; cursor: not-allowed; }
    .action-value-group { margin-top: 10px; margin-bottom: 15px; padding: 12px; background: #f8fafc; border-radius: 8px; border-left: 3px solid #4c9f70; }
    .action-param-group { margin-top: 10px; margin-bottom: 15px; padding: 12px; background: #fafbfd; border-radius: 8px; border-left: 3px solid #6c86a3; display: none; }
    .action-param-group label { font-weight: 500; }
    .help-text { font-size: 0.75rem; color: #6c7e94; margin-top: 4px; }
    .badge-info { background-color: #5c7a8c; color: white; padding: 2px 6px; border-radius: 4px; font-size: 10px; margin-left: 6px; }
    /* Clamp/Limit Section - Always Visible */
    .clamp-section {
        margin-top: 15px;
        margin-bottom: 15px;
        padding: 15px 18px;
        background: #f0f7ff;
        border-radius: 8px;
        border: 1px solid #d4e2f0;
        border-left: 4px solid #4a6fa5;
    }
    .clamp-section .section-title {
        font-weight: 600;
        color: #1e2f3e;
        font-size: 14px;
        margin-bottom: 8px;
    }
    .clamp-section .section-title i {
        color: #4a6fa5;
        margin-right: 8px;
    }
    .clamp-section .help-text {
        font-size: 0.75rem;
        color: #4a6fa5;
        margin-top: 4px;
    }
    .hardware-limit-info {
        font-size: 0.75rem;
        padding: 8px 12px;
        background: #e8f0fe;
        border-radius: 6px;
        border-left: 3px solid #4a6fa5;
        margin-top: 8px;
    }
    .hardware-limit-info i {
        color: #4a6fa5;
    }
    .message-id-badge {
        font-size: 9px;
        background: #eef2f6;
        color: #6c7e94;
        padding: 1px 6px;
        border-radius: 10px;
        margin-left: 6px;
    }
    .processed-badge {
        font-size: 9px;
        padding: 2px 8px;
        border-radius: 10px;
        margin-left: 6px;
    }
    .processed-badge.yes {
        background: #d4edda;
        color: #155724;
    }
    .processed-badge.no {
        background: #f8d7da;
        color: #721c24;
    }
    .messages-toolbar {
        display: flex;
        gap: 8px;
        flex-wrap: wrap;
        margin-bottom: 12px;
    }
    /* Collapsible Help Text */
    .help-toggle {
        cursor: pointer;
        color: #4a6fa5;
        font-weight: 600;
        font-size: 0.85rem;
        display: inline-block;
        margin-bottom: 8px;
        user-select: none;
    }
    .help-toggle:hover {
        color: #2c4a7a;
        text-decoration: underline;
    }
    .help-toggle .fa-chevron-down {
        transition: transform 0.3s ease;
    }
    .help-toggle.collapsed .fa-chevron-down {
        transform: rotate(-90deg);
    }
    .help-content {
        max-height: 0;
        overflow: hidden;
        transition: max-height 0.4s ease, opacity 0.3s ease, padding 0.3s ease;
        opacity: 0;
        padding: 0 0 0 0;
    }
    .help-content.open {
        max-height: 5000px;
        opacity: 1;
        padding: 10px 0 0 0;
    }
    .help-content-inner {
        padding: 15px;
        background: #f8fafd;
        border-radius: 8px;
        border: 1px solid #eef2f8;
        font-size: 0.85rem;
        line-height: 1.7;
    }
    .help-content-inner code {
        background: #eef2f7;
        padding: 1px 6px;
        border-radius: 4px;
        font-size: 0.8rem;
        color: #2c3e4e;
        font-weight: 500;
    }
    .help-content-inner .section-title {
        font-weight: 600;
        color: #1e2f3e;
        margin-top: 12px;
        margin-bottom: 6px;
        font-size: 0.9rem;
    }
    .help-content-inner .section-title:first-child {
        margin-top: 0;
    }
    /* Modal width */
    #ruleModal .modal-dialog {
        max-width: 95%;
        width: 95%;
        margin: 0.5rem auto;
    }
    @media (min-width: 1400px) {
        #ruleModal .modal-dialog {
            max-width: 92%;
            width: 92%;
        }
    }
    @media (min-width: 1600px) {
        #ruleModal .modal-dialog {
            max-width: 88%;
            width: 88%;
        }
    }
    @media (min-width: 1920px) {
        #ruleModal .modal-dialog {
            max-width: 85%;
            width: 85%;
        }
    }
    #ruleModal .modal-content {
        max-height: 95vh;
        border-radius: 12px;
    }
    #ruleModal .modal-body {
        max-height: calc(95vh - 140px);
        overflow-y: auto;
        padding: 20px 30px;
    }
    #ruleModal .form-group {
        margin-bottom: 0.75rem;
    }
    #ruleModal .row {
        margin-bottom: 0.25rem;
    }
    #ruleModal .action-param-group,
    #ruleModal .action-value-group {
        padding: 12px 18px;
        margin-bottom: 10px;
    }
    #rule_formula {
        font-size: 14px;
        font-family: 'Courier New', monospace;
    }
    #ruleModal .condition-row {
        padding: 12px 15px;
        margin-bottom: 10px;
    }
    #ruleModal .condition-fields {
        gap: 10px;
    }
    #ruleModal .condition-field {
        min-width: 110px;
    }
    #ruleModal .condition-field label {
        font-size: 0.65rem;
        letter-spacing: 0.3px;
    }
    #ruleModal .modal-header {
        padding: 12px 30px;
    }
    #ruleModal .modal-footer {
        padding: 12px 30px;
    }
    #ruleModal .clamp-section {
        padding: 12px 16px;
        margin-top: 10px;
        margin-bottom: 10px;
    }
    #ruleModal .help-toggle {
        font-size: 0.8rem;
    }
    #ruleModal .help-content-inner {
        font-size: 0.8rem;
        max-height: 400px;
        overflow-y: auto;
    }
</style>
</head>
<body class="bg-light">

<?php require '_assets/includes/topnav-include.php'; ?>

<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    
    <div class="content p-4">
        <div class="container-fluid">
            <h2 class="mb-3" style="font-weight: 500; color: #1e2f3e;">Conditional Logic Engine (CLE)
                <a href="manual.php?page=cle.html" class="btn btn-sm btn-outline-info ml-2"><i class="fas fa-question-circle"></i> Help</a>
            </h2>
            <p class="mb-3 text-muted" style="color: #6c7e94 !important;">Multi-Protocol Rules Engine for Analog Output Control</p>
            
            <div class="protocol-tabs">
                <div class="protocol-tab active" data-protocol="all"><i class="fas fa-globe"></i> All Protocols</div>
                <div class="protocol-tab" data-protocol="mqtt"><i class="fas fa-share-alt"></i> MQTT</div>
                <div class="protocol-tab" data-protocol="dds"><i class="fas fa-project-diagram"></i> DDS</div>
                <div class="protocol-tab" data-protocol="opcua"><i class="fas fa-industry"></i> OPC-UA</div>
                <div class="protocol-tab" data-protocol="rest-api"><i class="fas fa-code"></i> REST-API</div>
            </div>
            
            <div id="success_message" class="success_message"><p>✅ Operation completed successfully!</p></div>
            <div id="error_message" class="error_message"><p>❌ Error performing operation.</p></div>
            
            <div class="card mb-4">
                <div class="card-header bg-gradient">
                    <h5 class="mb-0"><i class="fas fa-inbox"></i> Recent Incoming Messages
                        <button class="btn btn-sm btn-info refresh-btn" onclick="loadIncomingMessages()"><i class="fas fa-sync-alt"></i> Refresh</button>
                        <button class="btn btn-sm btn-danger refresh-btn mr-2" onclick="clearAllMessages()" title="Delete all messages">
                            <i class="fas fa-trash-alt"></i> Clear All
                        </button>
                        <button class="btn btn-sm btn-warning refresh-btn mr-2" onclick="deleteProcessedMessages()" title="Delete processed messages only">
                            <i class="fas fa-check-double"></i> Clear Processed
                        </button>
                    </h5>
                </div>
                <div class="card-body">
                    <div class="info-message"><strong>📡 Real-time Data:</strong> Below are the latest messages received from MQTT, DDS, OPC-UA, and REST-API publishers.</div>
                    <div id="incomingMessagesContainer" class="messages-container"><div class="text-center text-muted py-4"><i class="fas fa-spinner fa-spin"></i> Loading messages...</div></div>
                </div>
            </div>
            
            <div class="card mb-4">
                <div class="card-body">
                    <button class="btn btn-sm btn-success" onclick="exportRules()"><i class="fas fa-download"></i> Export Rules</button>
                    <button class="btn btn-sm btn-info" onclick="importRules()"><i class="fas fa-upload"></i> Import Rules</button>
                </div>
            </div>

            
            <div class="card">
                <div class="card-header bg-gradient"><h5 class="mb-0"><i class="fas fa-list"></i> CLE Rules (Analog Outputs)</h5></div>
                <div class="card-body">
                    <div class="info-message blue">
                        • <strong>Analog Output 1-4</strong> can have multiple Rules (max <strong>5 rules per output</strong>)<br>
                        • <strong>Each Rule</strong> can have multiple Conditions (max <strong>5 conditions per rule</strong>) combined with AND/OR/XOR logic<br>
                        • <strong>Actions Supported:</strong> Set Value, Set with Delay, Ramp, Increment, Decrement, Calculate, Scale<br>
                        • <strong>Clamp/Limit:</strong> Each rule can define Min/Max limits that apply to ALL actions for safety<br>
                        <strong>Hardware Limits:</strong> Values are automatically clamped to <?php echo $hardware_min; ?>-<?php echo $hardware_max; ?> <?php echo $hardware_unit; ?> (device type: <?php echo $device_type == 0 ? '4-20mA' : '0-10V'; ?>)
                    </div>
                    <div id="rulesContainer"></div>
                </div>
            </div>
        </div>
    </div>
</div>

<!-- ================ RULE MODAL ================ -->
<div id="ruleModal" class="modal fade" tabindex="-1" role="dialog">
    <div class="modal-dialog modal-xl" role="document">
        <div class="modal-content">
            <div class="modal-header">
                <h5 class="modal-title" id="ruleModalTitle">Add New Rule</h5>
                <button type="button" class="close" data-dismiss="modal">&times;</button>
            </div>
            <div class="modal-body">
                <input type="hidden" id="edit_rule_id" value="0">
                
                <!-- Basic Settings Row -->
                <div class="row">
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Analog Output</strong></label>
                            <select id="rule_output_id" class="form-control">
                                <option value="1">Analog Output 1</option>
                                <option value="2">Analog Output 2</option>
                                <option value="3">Analog Output 3</option>
                                <option value="4">Analog Output 4</option>
                            </select>
                        </div>
                    </div>
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Source Protocol</strong></label>
                            <select id="rule_source_protocol" class="form-control">
                                <option value="mqtt">MQTT</option>
                                <option value="dds">DDS</option>
                                <option value="opcua">OPC-UA</option>
                                <option value="rest-api">REST-API</option>
                            </select>
                        </div>
                    </div>
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Logic Operator</strong></label>
                            <select id="rule_logic_operator" class="form-control">
                                <option value="AND">AND - All conditions true</option>
                                <option value="OR">OR - Any condition true</option>
                                <option value="XOR">XOR - Exactly one true</option>
                            </select>
                        </div>
                    </div>
                </div>
                
                <!-- Action Selection -->
                <div class="row">
                    <div class="col-md-6">
                        <div class="form-group">
                            <label><strong>Action</strong></label>
                            <select id="rule_action" class="form-control">
                                <optgroup label="📊 Basic Actions">
                                    <option value="set_value">Set Value</option>
                                    <option value="set_with_delay">Set with Delay</option>
                                    <option value="ramp">Ramp to Value</option>
                                    <option value="increment">Increment</option>
                                    <option value="decrement">Decrement</option>
                                </optgroup>
                                <optgroup label="🧮 Math & Scaling">
                                    <option value="calculate">Calculate (Expression)</option>
                                    <option value="scale">Scale (Map Range)</option>
                                </optgroup>
                            </select>
                        </div>
                    </div>
                    <div class="col-md-6">
                        <div class="form-group">
                            <label><strong>Status</strong></label>
                            <select id="rule_is_enabled" class="form-control">
                                <option value="1">Enabled</option>
                                <option value="0">Disabled</option>
                            </select>
                        </div>
                    </div>
                </div>
                
                <!-- ===== ACTION PARAMETERS (Dynamic) ===== -->
                
                <!-- 1. Action Value (Base) -->
                <div class="form-group action-value-group" id="actionValueGroup">
                    <label><strong id="actionValueLabel">Target Value</strong> <small class="text-muted" id="actionValueUnit">- Floating point</small></label>
                    <input type="number" id="rule_action_value" class="form-control" placeholder="e.g., 5.0" step="0.01" min="0">
                    <div class="help-text" id="actionValueHelp">
                        <i class="fas fa-info-circle"></i> 
                        <span id="actionValueHelpText">The numeric value to set on the analog output (e.g., 5.0).</span>
                    </div>
                </div>
                
                <!-- 2. Delay (set_with_delay) -->
                <div class="action-param-group" id="delayGroup">
                    <label for="rule_delay_seconds"><strong>Delay (seconds)</strong></label>
                    <input type="number" id="rule_delay_seconds" class="form-control" placeholder="e.g., 3.5" step="0.1" min="0">
                    <div class="help-text">Wait this many seconds before setting the value.</div>
                </div>
                
                <!-- 3. Ramp Duration (ramp) -->
                <div class="action-param-group" id="rampGroup">
                    <label for="rule_ramp_duration"><strong>Ramp Duration (seconds)</strong></label>
                    <input type="number" id="rule_ramp_duration" class="form-control" placeholder="e.g., 5.0" step="0.1" min="0.1">
                    <div class="help-text">Time taken to smoothly transition from current value to target.</div>
                </div>
                
                <!-- 4. Calculate / Formula -->
                <div class="action-param-group" id="calculateGroup">
                    <label for="rule_formula"><strong>Formula / Expression</strong></label>
                    <input type="text" id="rule_formula" class="form-control" 
                           placeholder="e.g., (temperature * 1.8) + 32" 
                           style="font-family: monospace;">
                    
                    <!-- ===== COLLAPSIBLE HELP TEXT ===== -->
                    <div class="help-text">
                        <div class="help-toggle" onclick="toggleHelp()">
                            <i class="fas fa-chevron-down"></i> 
                            <i class="fas fa-info-circle"></i> 
                            <strong>Show Expression Language Reference</strong>
                            <span class="text-muted">(click to expand/collapse)</span>
                        </div>
                        <div id="helpContent" class="help-content">
                            <div class="help-content-inner">
                                <strong>📊 Expression Language Reference</strong><br><br>
                                
                                <div class="section-title">📌 Accessing JSON Data:</div>
                                • <strong>Simple fields:</strong> <code>temperature</code>, <code>humidity</code>, <code>pressure</code><br>
                                • <strong>Nested objects (dot notation):</strong> <code>sensor.temperature</code>, <code>data.values.current</code><br>
                                • <strong>Array indexing (0-based):</strong> <code>readings[0]</code>, <code>sensor.data[2]</code><br>
                                • <strong>Nested arrays:</strong> <code>sensors[0].temperature</code>, <code>data[1].values[2]</code><br>
                                • <strong>Deep nesting:</strong> <code>system.sensors.temperature[0].value</code><br>
                                • <strong>Array with object:</strong> <code>readings[0].temp</code>, <code>devices[2].status</code><br>
                                <br>
                                
                                <div class="section-title">📌 Built-in Variables:</div>
                                • <code>current</code> — The current analog output value<br>
                                • <code>value</code> — Alias for <code>current</code><br>
                                <br>
                                
                                <div class="section-title">📌 Supported Operators:</div>
                                • <strong>Arithmetic:</strong> <code>+</code> (add), <code>-</code> (subtract), <code>*</code> (multiply), <code>/</code> (divide)<br>
                                • <strong>Power/Modulo:</strong> <code>^</code> (power/exponent), <code>%</code> (modulo/remainder)<br>
                                • <strong>Logical:</strong> <code>and</code> (&&), <code>or</code> (||), <code>not</code> (!)<br>
                                • <strong>Comparison:</strong> <code>&lt;</code> (less), <code>&gt;</code> (greater), <code>=</code> (equals), <code>!=</code> (not equals), <code>&lt;=</code> (less/equal), <code>&gt;=</code> (greater/equal)<br>
                                <br>
                                
                                <div class="section-title">📌 Conditional Expressions:</div>
                                • <strong>If function:</strong> <code>if(condition, true_value, false_value)</code><br>
                                • <strong>Ternary operator:</strong> <code>condition ? true_value : false_value</code><br>
                                • <strong>Example:</strong> <code>temperature > 30 ? 1 : 0</code><br>
                                <br>
                                
                                <div class="section-title">📌 Mathematical Functions:</div>
                                • <strong>Basic:</strong> <code>abs(x)</code>, <code>round(x)</code>, <code>floor(x)</code>, <code>ceil(x)</code>, <code>sign(x)</code><br>
                                • <strong>Power/Log:</strong> <code>sqrt(x)</code>, <code>pow(x,y)</code>, <code>exp(x)</code>, <code>log(x)</code>, <code>log10(x)</code><br>
                                • <strong>Trigonometric (radians):</strong> <code>sin(x)</code>, <code>cos(x)</code>, <code>tan(x)</code><br>
                                • <strong>Statistics:</strong> <code>min(x,y,...)</code>, <code>max(x,y,...)</code>, <code>avg(x,y,...)</code>, <code>sum(x,y,...)</code><br>
                                • <strong>Utility:</strong> <code>clamp(x,low,high)</code> — Clamp value between low and high<br>
                                • <strong>Example:</strong> <code>clamp(temperature, 0, 100)</code><br>
                                <br>
                                
                                <div class="section-title">📌 Constants:</div>
                                • <code>pi</code> (3.14159), <code>PI</code> (3.14159)<br>
                                • <code>e</code> (2.71828), <code>E</code> (2.71828)<br>
                                • <code>TRUE</code> (1.0), <code>FALSE</code> (0.0)<br>
                                <br>
                                
                                <div class="section-title">📌 Advanced Examples:</div>
                                <br>
                                <strong>🔹 Simple Calculations:</strong><br>
                                <code>temperature * 1.8 + 32</code> — Convert Celsius to Fahrenheit<br>
                                <code>(humidity / 100) * 10</code> — Convert humidity percentage to voltage (0-10V)<br>
                                <code>pressure / 100 + 4.0</code> — Convert pressure to 4-20mA signal<br>
                                <br>
                                <strong>🔹 Array Operations:</strong><br>
                                <code>readings[0] + readings[1] + readings[2]</code> — Sum first 3 array elements<br>
                                <code>(readings[0] + readings[1] + readings[2]) / 3</code> — Average of first 3 readings<br>
                                <code>sensors[0].temp + sensors[1].temp</code> — Sum temperatures from two sensors<br>
                                <code>data.values[2] * 1.5 + 10</code> — Scale array element 2 by 1.5 and add offset<br>
                                <br>
                                <strong>🔹 Conditional Logic:</strong><br>
                                <code>temperature > 100 ? temperature * 0.9 : temperature</code> — Apply 10% discount above 100<br>
                                <code>if(temperature > 30, 1, 0)</code> — Alert flag for high temperature (1=alert, 0=normal)<br>
                                <code>pressure &lt; 50 ? 4.0 : 20.0</code> — Output 4mA if pressure &lt; 50, else 20mA<br>
                                <code>if(humidity > 80, 10.0, humidity * 0.1)</code> — Clamp humidity output at 10V<br>
                                <br>
                                <strong>🔹 Clamping and Limits:</strong><br>
                                <code>clamp(temperature, 0, 100)</code> — Ensure temperature stays between 0-100<br>
                                <code>clamp(current + offset, 4.0, 20.0)</code> — Add offset and clamp to 4-20mA range<br>
                                <code>clamp(pressure * 0.2, 0, 10)</code> — Scale pressure and clamp to 0-10V<br>
                                <br>
                                <strong>🔹 Advanced Math:</strong><br>
                                <code>sqrt(pow(current, 2) + pow(offset, 2))</code> — RMS calculation<br>
                                <code>sin(temp) * 10 + 10</code> — Generate sine wave output from temperature<br>
                                <code>log(pressure) * 5 + 10</code> — Logarithmic scaling of pressure<br>
                                <code>round(temperature * 100) / 100</code> — Round to 2 decimal places<br>
                                <br>
                                <strong>🔹 Nested JSON Access:</strong><br>
                                <code>sensor.temperature + sensor.humidity</code> — Access nested JSON fields<br>
                                <code>system.sensors[0].value</code> — Access array element inside nested object<br>
                                <code>data.readings[2].temperature</code> — Access temperature from 3rd reading in data object<br>
                                <code>devices[1].status == "active" ? 1 : 0</code> — Check if device 1 is active (note: string comparison)<br>
                                <br>
                                <strong>🔹 Complex Expressions:</strong><br>
                                <code>(temperature * 9/5 + 32) > 100 ? 20.0 : 4.0</code> — Output 20mA if F > 100, else 4mA<br>
                                <code>clamp((humidity / 100) * 10 + offset, 0, 10)</code> — Scale humidity to voltage with offset<br>
                                <code>avg(readings[0], readings[1], readings[2])</code> — Average multiple readings<br>
                                <code>max(temperature, current) * 0.5 + min(temperature, current) * 0.5</code> — Blend two values<br>
                                <br>
                                <div class="section-title">📌 Important Notes:</div>
                                • All trigonometric functions (<code>sin</code>, <code>cos</code>, <code>tan</code>) use <strong>radians</strong>, not degrees<br>
                                • To convert degrees to radians: <code>sin(temp * pi / 180)</code><br>
                                • String comparisons are case-sensitive: <code>"active"</code> vs <code>"Active"</code><br>
                                • Division by zero will return <code>INF</code> (infinity)<br>
                                • The <code>current</code> variable contains the current analog output value before the action<br>
                            </div>
                        </div>
                    </div>
                </div>
                
                <!-- 5. Scale / Map Range -->
                <div class="action-param-group" id="scaleGroup">
                    <div class="row">
                        <div class="col-md-6">
                            <label><strong>Input Range</strong></label>
                            <div class="row">
                                <div class="col-md-6">
                                    <input type="number" id="rule_scale_input_min" class="form-control" placeholder="Min" step="0.1">
                                </div>
                                <div class="col-md-6">
                                    <input type="number" id="rule_scale_input_max" class="form-control" placeholder="Max" step="0.1">
                                </div>
                            </div>
                            <div class="help-text">Expected input range from the payload.</div>
                        </div>
                        <div class="col-md-6">
                            <label><strong>Output Range</strong></label>
                            <div class="row">
                                <div class="col-md-6">
                                    <input type="number" id="rule_scale_output_min" class="form-control" placeholder="Min" step="0.1">
                                </div>
                                <div class="col-md-6">
                                    <input type="number" id="rule_scale_output_max" class="form-control" placeholder="Max" step="0.1">
                                </div>
                            </div>
                            <div class="help-text">Target output range for the analog output.</div>
                        </div>
                    </div>
                    <div class="help-text mt-2">
                        <i class="fas fa-info-circle"></i> 
                        Maps an input value from the Input Range to the Output Range. Example: 0-100 → 4-20.
                    </div>
                </div>
                
                <!-- ===== CLAMP / LIMIT SECTION - ALWAYS VISIBLE ===== -->
                <div class="clamp-section">
                    <div class="section-title">Clamp / Limit</div>
                    <div class="row">
                        <div class="col-md-6">
                            <label for="rule_min_value"><strong>Minimum Value</strong></label>
                            <input type="number" id="rule_min_value" class="form-control" placeholder="e.g., 4.0" step="0.1" value="<?php echo $hardware_min; ?>">
                            <div class="help-text">Lower bound - value cannot go below this. Default: <?php echo $hardware_min; ?> <?php echo $hardware_unit; ?></div>
                        </div>
                        <div class="col-md-6">
                            <label for="rule_max_value"><strong>Maximum Value</strong></label>
                            <input type="number" id="rule_max_value" class="form-control" placeholder="e.g., 20.0" step="0.1" value="<?php echo $hardware_max; ?>">
                            <div class="help-text">Upper bound - value cannot exceed this. Default: <?php echo $hardware_max; ?> <?php echo $hardware_unit; ?></div>
                        </div>
                    </div>
                    <div class="help-text mt-2">
                        <i class="fas fa-info-circle"></i> 
                        <strong>Note:</strong> These limits apply to ALL actions (Set Value, Ramp, Increment, Decrement, Calculate, Scale).
                        If a value exceeds these limits, it will be automatically clamped.
                    </div>
                </div>
                
                <!-- Conditions Section -->
                <hr>
                <div class="form-group">
                    <label><strong>Conditions</strong> <small class="text-muted">(Max 5 per rule)</small></label>
                    <div id="conditionsEditorContainer"></div>
                    <button type="button" class="btn btn-sm btn-secondary mt-2" onclick="addConditionField()"><i class="fas fa-plus"></i> Add Condition</button>
                </div>
            </div>
            <div class="modal-footer">
                <button type="button" class="btn btn-secondary" data-dismiss="modal">Cancel</button>
                <button type="button" class="btn btn-primary" onclick="saveRule()">Save Rule</button>
            </div>
        </div>
    </div>
</div>

<script src="_assets/js/jquery.min.js"></script>
<script src="_assets/js/bootstrap.bundle.min.js"></script>

<script>
// PHP variables passed to JavaScript
const hardwareMin = <?php echo $hardware_min; ?>;
const hardwareMax = <?php echo $hardware_max; ?>;
const hardwareUnit = '<?php echo $hardware_unit; ?>';
const deviceType = <?php echo $device_type; ?>;

let currentProtocolFilter = 'all';
let incomingMessages = [];
let conditionsList = [];
const MAX_CONDITIONS = 5;
const MAX_RULES_PER_OUTPUT = 5;

// ===== COLLAPSIBLE HELP TEXT =====
function toggleHelp() {
    const content = document.getElementById('helpContent');
    const toggle = document.querySelector('.help-toggle');
    
    if (content.classList.contains('open')) {
        content.classList.remove('open');
        toggle.classList.add('collapsed');
    } else {
        content.classList.add('open');
        toggle.classList.remove('collapsed');
    }
}

// ===== UPDATE ACTION UI =====
function updateActionUI() {
    const action = document.getElementById('rule_action').value;
    const label = document.getElementById('actionValueLabel');
    const unit = document.getElementById('actionValueUnit');
    const helpText = document.getElementById('actionValueHelpText');
    const input = document.getElementById('rule_action_value');
    const valueGroup = document.getElementById('actionValueGroup');
    
    // All parameter groups
    const delayGroup = document.getElementById('delayGroup');
    const rampGroup = document.getElementById('rampGroup');
    const calculateGroup = document.getElementById('calculateGroup');
    const scaleGroup = document.getElementById('scaleGroup');
    
    // Reset all
    const allGroups = [delayGroup, rampGroup, calculateGroup, scaleGroup];
    allGroups.forEach(g => { if(g) g.style.display = 'none'; });
    
    // Show/hide based on action
    switch (action) {
        case 'set_value':
            label.innerHTML = 'Target Value';
            unit.innerHTML = '- Floating point';
            helpText.innerHTML = 'The exact value to set on the analog output.';
            input.placeholder = 'e.g., 5.0';
            valueGroup.style.display = 'block';
            break;
            
        case 'set_with_delay':
            label.innerHTML = 'Target Value';
            unit.innerHTML = '- Floating point';
            helpText.innerHTML = 'The value to set after the specified delay.';
            input.placeholder = 'e.g., 10.0';
            valueGroup.style.display = 'block';
            delayGroup.style.display = 'block';
            break;
            
        case 'ramp':
            label.innerHTML = 'Target Value';
            unit.innerHTML = '- Floating point';
            helpText.innerHTML = 'The final value to reach after the ramp duration.';
            input.placeholder = 'e.g., 8.0';
            valueGroup.style.display = 'block';
            rampGroup.style.display = 'block';
            break;
            
        case 'increment':
            label.innerHTML = 'Step Value';
            unit.innerHTML = '- Increment amount';
            helpText.innerHTML = 'Amount to add to the current output value.';
            input.placeholder = 'e.g., 0.5';
            valueGroup.style.display = 'block';
            break;
            
        case 'decrement':
            label.innerHTML = 'Step Value';
            unit.innerHTML = '- Decrement amount';
            helpText.innerHTML = 'Amount to subtract from the current output value.';
            input.placeholder = 'e.g., 0.3';
            valueGroup.style.display = 'block';
            break;
            
        case 'calculate':
            label.innerHTML = 'Fallback Value';
            unit.innerHTML = '- Default';
            helpText.innerHTML = 'Value to use if formula evaluation fails.';
            input.placeholder = 'e.g., 0';
            valueGroup.style.display = 'block';
            calculateGroup.style.display = 'block';
            break;
            
        case 'scale':
            label.innerHTML = 'Input Value';
            unit.innerHTML = '- Source';
            helpText.innerHTML = 'The value to be scaled/mapped from input to output range.';
            input.placeholder = 'e.g., 50';
            valueGroup.style.display = 'block';
            scaleGroup.style.display = 'block';
            break;
            
        default:
            valueGroup.style.display = 'block';
    }
}

// ===== SYNC CONDITION PROTOCOLS =====
function syncConditionProtocols() {
    const sourceProtocol = document.getElementById('rule_source_protocol').value;
    const protocolSelects = document.querySelectorAll('.condition-protocol');
    protocolSelects.forEach(select => {
        select.value = sourceProtocol;
        select.disabled = true;
        const index = select.id.replace('condition-protocol-', '');
        if (conditionsList[index]) conditionsList[index].protocol = sourceProtocol;
    });
}

// ===== LOAD RULES =====
async function loadRules() {
    try {
        let url = 'fetch-rules-api.php';
        if (currentProtocolFilter !== 'all') url += '?protocol=' + currentProtocolFilter;
        const response = await fetch(url);
        const data = await response.json();
        if (!data.success) { showErrorMessage('Failed to load rules'); return; }
        renderRules(data.outputs);
    } catch(err) { showErrorMessage('API Error'); }
}

function renderRules(outputs) {
    const container = document.getElementById('rulesContainer');
    if (!container) return;
    container.innerHTML = '';
    if (!outputs || outputs.length === 0) {
        container.innerHTML = `<div class="empty-rules"><i class="fas fa-cogs fa-3x mb-3"></i><p>No CLE rules configured for analog outputs.</p><button class="btn btn-primary btn-sm" onclick="openAddRuleModal(1)">Add your first rule</button></div>`;
        return;
    }
    window.outputRuleCounts = {};
    outputs.forEach(output => {
        const ruleCount = output.rules ? output.rules.length : 0;
        window.outputRuleCounts[output.output_id] = ruleCount;
    });
    
    outputs.forEach(output => {
        let rulesHtml = '';
        const ruleCount = output.rules ? output.rules.length : 0;
        const maxRulesReached = ruleCount >= MAX_RULES_PER_OUTPUT;
        
        if (!output.rules || output.rules.length === 0) {
            rulesHtml = `<div class="text-center text-muted py-3">No rules configured.</div>`;
        } else {
            output.rules.forEach(rule => {
                let conditionsHtml = '';
                if (!rule.conditions || rule.conditions.length === 0) {
                    conditionsHtml = `<div class="text-muted text-center py-2">No conditions (rule always triggers)</div>`;
                } else {
                    rule.conditions.forEach((condition, idx) => {
                        let protocolDisplay = condition.protocol.toUpperCase();
                        if (protocolDisplay === 'REST-API') protocolDisplay = 'REST-API';
                        conditionsHtml += `<div class="condition-item"><div class="condition-content"><span class="badge badge-primary">${escapeHtml(protocolDisplay)}</span> <strong>${escapeHtml(condition.field_path)}</strong> <span>${escapeHtml(condition.operator)}</span> <code>${escapeHtml(condition.value)}</code> <small>(${escapeHtml(condition.data_type)})</small></div></div>`;
                        if (idx < rule.conditions.length - 1) conditionsHtml += `<div class="logic-separator">${escapeHtml(rule.logic_operator)}</div>`;
                    });
                }
                const enabledBadge = rule.is_enabled ? '<span class="status-badge status-enabled">Enabled</span>' : '<span class="status-badge status-disabled">Disabled</span>';
                
                let actionDisplay = rule.action;
                let extraInfo = '';
                let detailHtml = '';
                
                switch(rule.action) {
                    case 'set_value':
                        extraInfo = ` → ${rule.action_value}`;
                        break;
                    case 'set_with_delay':
                        extraInfo = ` → ${rule.action_value} (delay ${rule.delay_seconds}s)`;
                        break;
                    case 'ramp':
                        extraInfo = ` → ${rule.action_value} (ramp ${rule.ramp_duration}s)`;
                        break;
                    case 'increment':
                    case 'decrement':
                        extraInfo = ` (step ${rule.action_value})`;
                        break;
                    case 'calculate':
                        extraInfo = `: ${rule.formula}`;
                        break;
                    case 'scale':
                        // ✅ FIX: Handle 0 values properly with !== null check
                        const scaleMin = rule.scale_input_min !== null && rule.scale_input_min !== undefined ? rule.scale_input_min : '?';
                        const scaleMax = rule.scale_input_max !== null && rule.scale_input_max !== undefined ? rule.scale_input_max : '?';
                        const outMin = rule.scale_output_min !== null && rule.scale_output_min !== undefined ? rule.scale_output_min : '?';
                        const outMax = rule.scale_output_max !== null && rule.scale_output_max !== undefined ? rule.scale_output_max : '?';
                        extraInfo = ` (${scaleMin}→${scaleMax}) → (${outMin}→${outMax})`;
                        break;
                }
                
                const actionStr = `<span class="rule-action"><strong>${rule.action}${extraInfo}</strong></span>`;
                let sourceProtocolDisplay = rule.source_protocol.toUpperCase();
                if (sourceProtocolDisplay === 'REST-API') sourceProtocolDisplay = 'REST-API';
                
                // Show clamp limits if set
                let clampInfo = '';
                if (rule.min_value !== null && rule.max_value !== null) {
                    clampInfo = ` <span class="badge badge-info" style="font-size:10px;">Clamped: ${rule.min_value} - ${rule.max_value} ${hardwareUnit}</span>`;
                }
                
                rulesHtml += `<div class="rule-card ${rule.is_enabled ? 'enabled' : 'disabled'}">
                    <div class="rule-header">
                        <div class="rule-name">
                            <strong><i class="fas fa-gavel"></i> Rule #${rule.rule_id}</strong> 
                            ${enabledBadge}
                            <span class="protocol-badge"><i class="fas fa-exchange-alt"></i> ${escapeHtml(sourceProtocolDisplay)}</span>
                            ${clampInfo}
                        </div>
                        <div class="rule-actions-buttons">
                            <button class="btn btn-secondary btn-sm" onclick="toggleRuleStatus(${rule.rule_id}, ${rule.is_enabled ? 0 : 1})">
                                <i class="fas ${rule.is_enabled ? 'fa-pause' : 'fa-play'}"></i> ${rule.is_enabled ? 'Disable' : 'Enable'}
                            </button>
                            <button class="btn btn-info btn-sm" onclick="editRule(${rule.rule_id})"><i class="fas fa-edit"></i> Edit</button>
                            <button class="btn btn-danger btn-sm" onclick="deleteRule(${rule.rule_id})"><i class="fas fa-trash"></i> Delete</button>
                        </div>
                    </div>
                    <div>${actionStr}</div>
                    <div class="rule-conditions">
                        <strong>📥 Conditions (${escapeHtml(rule.logic_operator)})</strong>
                        <div style="margin-top:8px;">${conditionsHtml}</div>
                    </div>
                </div>`;
            });
        }
        
        const addButtonDisabled = maxRulesReached ? 'disabled' : '';
        const addButtonTitle = maxRulesReached ? `Maximum ${MAX_RULES_PER_OUTPUT} rules per output reached` : 'Add new rule';
        
        const outputHtml = `<div class="output-group">
            <div class="output-header">
                <div class="output-title">
                    <i class="fas fa-chart-line"></i> Analog Output ${escapeHtml(output.output_id)} 
                    <span class="badge-light ml-2">${ruleCount} / ${MAX_RULES_PER_OUTPUT} rule(s)</span>
                </div>
                <div>
                    <button class="btn btn-primary btn-sm" onclick="openAddRuleModal(${output.output_id})" ${addButtonDisabled} title="${addButtonTitle}">
                        <i class="fas fa-plus"></i> Add Rule
                    </button>
                </div>
            </div>
            <div style="padding:15px;">${rulesHtml}</div>
        </div>`;
        container.insertAdjacentHTML('beforeend', outputHtml);
    });
}

// ===== OPEN MODAL FOR NEW RULE =====
function openAddRuleModal(outputId) {
    const currentCount = window.outputRuleCounts ? (window.outputRuleCounts[outputId] || 0) : 0;
    if (currentCount >= MAX_RULES_PER_OUTPUT) {
        showErrorMessage(`Analog Output ${outputId} already has maximum ${MAX_RULES_PER_OUTPUT} rules. Delete some rules first.`);
        return;
    }
    document.getElementById('edit_rule_id').value = '0';
    document.getElementById('rule_output_id').value = outputId;
    document.getElementById('rule_source_protocol').value = 'mqtt';
    document.getElementById('rule_logic_operator').value = 'AND';
    document.getElementById('rule_action').value = 'set_value';
    document.getElementById('rule_is_enabled').value = '1';
    document.getElementById('rule_action_value').value = '';
    document.getElementById('rule_delay_seconds').value = '';
    document.getElementById('rule_ramp_duration').value = '';
    document.getElementById('rule_formula').value = '';
    document.getElementById('rule_scale_input_min').value = '';
    document.getElementById('rule_scale_input_max').value = '';
    document.getElementById('rule_scale_output_min').value = '';
    document.getElementById('rule_scale_output_max').value = '';
    
    // Set default clamp values based on hardware limits
    document.getElementById('rule_min_value').value = hardwareMin;
    document.getElementById('rule_max_value').value = hardwareMax;
    
    conditionsList = [];
    renderConditionsEditor();
    document.getElementById('ruleModalTitle').innerHTML = 'Add New Rule';
    updateActionUI();
    syncConditionProtocols();
    $('#ruleModal').modal('show');
}

// ===== EDIT EXISTING RULE =====
async function editRule(ruleId) {
    try {
        const response = await fetch(`rule-crud-api.php?action=get_rule&rule_id=${ruleId}`);
        const data = await response.json();
        if (!data.success) { showErrorMessage('Failed to load rule data'); return; }
        const rule = data.rule;
        document.getElementById('edit_rule_id').value = rule.id;
        document.getElementById('rule_output_id').value = rule.output_id;
        document.getElementById('rule_source_protocol').value = rule.source_protocol;
        document.getElementById('rule_logic_operator').value = rule.logic_operator;
        document.getElementById('rule_action').value = rule.action;
        document.getElementById('rule_is_enabled').value = rule.is_enabled;
        document.getElementById('rule_action_value').value = rule.action_value || 0;
        document.getElementById('rule_delay_seconds').value = rule.delay_seconds || 0;
        document.getElementById('rule_ramp_duration').value = rule.ramp_duration || 0;
        document.getElementById('rule_formula').value = rule.formula || '';
        document.getElementById('rule_scale_input_min').value = rule.scale_input_min || '';
        document.getElementById('rule_scale_input_max').value = rule.scale_input_max || '';
        document.getElementById('rule_scale_output_min').value = rule.scale_output_min || '';
        document.getElementById('rule_scale_output_max').value = rule.scale_output_max || '';
        document.getElementById('rule_min_value').value = rule.min_value || hardwareMin;
        document.getElementById('rule_max_value').value = rule.max_value || hardwareMax;
        conditionsList = rule.conditions || [];
        renderConditionsEditor();
        updateActionUI();
        syncConditionProtocols();
        document.getElementById('ruleModalTitle').innerHTML = 'Edit Rule';
        $('#ruleModal').modal('show');
    } catch(err) { showErrorMessage('Error loading rule data'); }
}

// ===== SAVE RULE =====
async function saveRule() {
    const ruleId = document.getElementById('edit_rule_id').value;
    const action = document.getElementById('rule_action').value;
    
    // Helper function - properly handles 0 values
    function safeParseFloat(value) {
        if (value === '' || value === null || value === undefined) return null;
        const parsed = parseFloat(value);
        return isNaN(parsed) ? null : parsed;
    }
    
    let actionValue = safeParseFloat(document.getElementById('rule_action_value').value);
    if (actionValue === null) actionValue = 0;
    
    let delaySeconds = safeParseFloat(document.getElementById('rule_delay_seconds').value);
    if (delaySeconds === null) delaySeconds = 0;
    
    let rampDuration = safeParseFloat(document.getElementById('rule_ramp_duration').value);
    if (rampDuration === null) rampDuration = 0;
    
    let formula = document.getElementById('rule_formula').value.trim();
    
    // Scale values - properly handle 0
    let scaleInputMin = safeParseFloat(document.getElementById('rule_scale_input_min').value);
    let scaleInputMax = safeParseFloat(document.getElementById('rule_scale_input_max').value);
    let scaleOutputMin = safeParseFloat(document.getElementById('rule_scale_output_min').value);
    let scaleOutputMax = safeParseFloat(document.getElementById('rule_scale_output_max').value);
    
    let minValue = safeParseFloat(document.getElementById('rule_min_value').value);
    let maxValue = safeParseFloat(document.getElementById('rule_max_value').value);
    
    // DEBUG: Log all values
    console.log('=== SAVE RULE DEBUG ===');
    console.log('action:', action);
    console.log('scaleInputMin:', scaleInputMin, 'type:', typeof scaleInputMin);
    console.log('scaleInputMax:', scaleInputMax, 'type:', typeof scaleInputMax);
    console.log('scaleOutputMin:', scaleOutputMin, 'type:', typeof scaleOutputMin);
    console.log('scaleOutputMax:', scaleOutputMax, 'type:', typeof scaleOutputMax);
    console.log('formula:', formula);
    
    // Validation
    if (action === 'ramp' && rampDuration <= 0) {
        showErrorMessage('Ramp duration must be greater than 0 seconds.');
        return;
    }
    if ((action === 'increment' || action === 'decrement') && actionValue === 0) {
        showErrorMessage('Step value must be non-zero.');
        return;
    }
    if (action === 'calculate' && !formula) {
        showErrorMessage('Please enter a formula for the calculate action.');
        return;
    }
    if (action === 'scale') {
        // Check if any scale value is null (including 0 which is valid)
        if (scaleInputMin === null || scaleInputMax === null || scaleOutputMin === null || scaleOutputMax === null) {
            showErrorMessage('For scale, all range values are required (including 0).');
            return;
        }
        if (scaleInputMin >= scaleInputMax) {
            showErrorMessage('Input min must be less than input max.');
            return;
        }
        if (scaleOutputMin >= scaleOutputMax) {
            showErrorMessage('Output min must be less than output max.');
            return;
        }
        // ✅ FIX: Clear formula when using scale
        formula = null;
    }
    if (minValue !== null && maxValue !== null && minValue >= maxValue) {
        showErrorMessage('Min value must be less than max value.');
        return;
    }
    
    const data = {
        output_id: parseInt(document.getElementById('rule_output_id').value),
        source_protocol: document.getElementById('rule_source_protocol').value,
        logic_operator: document.getElementById('rule_logic_operator').value,
        action: action,
        action_value: actionValue,
        delay_seconds: delaySeconds || 0,
        ramp_duration: rampDuration || 0,
        step_value: 0,
        priority: 1,
        is_enabled: parseInt(document.getElementById('rule_is_enabled').value),
        cooldown_seconds: 0,
        min_value: minValue,
        max_value: maxValue,
        formula: formula || null,  // Will be null for scale action
        scheduled_values: null,
        scale_input_min: scaleInputMin,
        scale_input_max: scaleInputMax,
        scale_output_min: scaleOutputMin,
        scale_output_max: scaleOutputMax
    };
    
    if (ruleId != 0) data.rule_id = parseInt(ruleId);
    
    // DEBUG: Log final data
    console.log('=== FINAL DATA ===');
    console.log(JSON.stringify(data, null, 2));
    
    try {
        const action_type = (ruleId == 0) ? 'create_rule' : 'update_rule';
        const response = await fetch(`rule-crud-api.php?action=${action_type}`, { 
            method: 'POST', 
            headers: { 'Content-Type': 'application/json' }, 
            body: JSON.stringify(data) 
        });
        
        const result = await response.json();
        console.log('=== SERVER RESPONSE ===');
        console.log(JSON.stringify(result, null, 2));  // ✅ Show full response
        
        if (!result.success) { 
            showErrorMessage(result.error || 'Failed to save rule'); 
            return; 
        }
        
        if (ruleId != 0) {
            const conditionsResponse = await fetch(`rule-crud-api.php?action=get_rule&rule_id=${ruleId}`);
            const conditionsData = await conditionsResponse.json();
            if (conditionsData.success && conditionsData.rule.conditions) {
                for (const condition of conditionsData.rule.conditions) {
                    await fetch(`rule-crud-api.php?action=delete_condition`, { 
                        method: 'POST', 
                        headers: { 'Content-Type': 'application/json' }, 
                        body: JSON.stringify({ condition_id: condition.id }) 
                    });
                }
            }
        }
        
        const newRuleId = (ruleId == 0) ? result.rule_id : parseInt(ruleId);
        const conditionsToSave = conditionsList.slice(0, MAX_CONDITIONS);
        for (const condition of conditionsToSave) {
            if (condition.field_path && condition.value) {
                await fetch(`rule-crud-api.php?action=create_condition`, { 
                    method: 'POST', 
                    headers: { 'Content-Type': 'application/json' }, 
                    body: JSON.stringify({ 
                        rule_id: newRuleId, 
                        protocol: condition.protocol, 
                        field_path: condition.field_path, 
                        operator: condition.operator, 
                        value: condition.value, 
                        data_type: condition.data_type 
                    }) 
                });
            }
        }
        
        $('#ruleModal').modal('hide');
        showSuccessMessage('Rule saved successfully');
        loadRules();
    } catch(err) { 
        console.error('ERROR:', err);
        showErrorMessage('Error saving rule: ' + err.message); 
    }
}

// ===== DELETE, TOGGLE =====
async function deleteRule(ruleId) {
    if (!confirm('Delete this rule and all its conditions?')) return;
    try {
        const response = await fetch(`rule-crud-api.php?action=delete_rule`, { 
            method: 'POST', 
            headers: { 'Content-Type': 'application/json' }, 
            body: JSON.stringify({ rule_id: ruleId }) 
        });
        const result = await response.json();
        if (result.success) { showSuccessMessage('Rule deleted'); loadRules(); }
        else showErrorMessage(result.error);
    } catch(err) { showErrorMessage('Error deleting rule'); }
}

async function toggleRuleStatus(ruleId, enabled) {
    try {
        const response = await fetch(`rule-crud-api.php?action=toggle_rule`, { 
            method: 'POST', 
            headers: { 'Content-Type': 'application/json' }, 
            body: JSON.stringify({ rule_id: ruleId, is_enabled: enabled }) 
        });
        const result = await response.json();
        if (result.success) { showSuccessMessage(`Rule ${enabled ? 'enabled' : 'disabled'}`); loadRules(); }
        else showErrorMessage(result.error);
    } catch(err) { showErrorMessage('Error toggling rule'); }
}

// ===== CONDITION EDITOR =====
function renderConditionsEditor() {
    const container = document.getElementById('conditionsEditorContainer');
    if (!container) return;
    if (conditionsList.length === 0) {
        container.innerHTML = '<div class="text-muted text-center py-3">No conditions added. Click "Add Condition" to create one.</div>';
        updateConditionCounter();
        return;
    }
    const sourceProtocol = document.getElementById('rule_source_protocol').value;
    let html = '';
    conditionsList.forEach((condition, index) => {
        if (condition.protocol !== sourceProtocol) {
            condition.protocol = sourceProtocol;
            conditionsList[index].protocol = sourceProtocol;
        }
        html += `
        <div class="condition-row" id="condition-row-${index}">
            <div class="condition-fields">
                <div class="condition-field">
                    <label>Protocol</label>
                    <select class="form-control condition-protocol" id="condition-protocol-${index}" disabled>
                        <option value="mqtt" ${sourceProtocol === 'mqtt' ? 'selected' : ''}>MQTT</option>
                        <option value="dds" ${sourceProtocol === 'dds' ? 'selected' : ''}>DDS</option>
                        <option value="opcua" ${sourceProtocol === 'opcua' ? 'selected' : ''}>OPC-UA</option>
                        <option value="rest-api" ${sourceProtocol === 'rest-api' ? 'selected' : ''}>REST-API</option>
                    </select>
                </div>
                <div class="condition-field">
                    <label>Field Path</label>
                    <input type="text" class="form-control condition-field-path" id="condition-field-${index}" value="${escapeHtml(condition.field_path || '')}" placeholder="e.g., temperature">
                </div>
                <div class="condition-field">
                    <label>Operator</label>
                    <select class="form-control condition-operator" id="condition-operator-${index}">
                        <option value="==" ${condition.operator === '==' ? 'selected' : ''}>== (equals)</option>
                        <option value="!=" ${condition.operator === '!=' ? 'selected' : ''}>!= (not equals)</option>
                        <option value=">" ${condition.operator === '>' ? 'selected' : ''}>> (greater)</option>
                        <option value="<" ${condition.operator === '<' ? 'selected' : ''}>< (less)</option>
                        <option value=">=" ${condition.operator === '>=' ? 'selected' : ''}>>= (greater/equal)</option>
                        <option value="<=" ${condition.operator === '<=' ? 'selected' : ''}><= (less/equal)</option>
                        <option value="contains" ${condition.operator === 'contains' ? 'selected' : ''}>contains</option>
                        <option value="starts_with" ${condition.operator === 'starts_with' ? 'selected' : ''}>starts with</option>
                        <option value="ends_with" ${condition.operator === 'ends_with' ? 'selected' : ''}>ends with</option>
                    </select>
                </div>
                <div class="condition-field">
                    <label>Value</label>
                    <input type="text" class="form-control condition-value" id="condition-value-${index}" value="${escapeHtml(condition.value || '')}" placeholder="e.g., 25">
                </div>
                <div class="condition-field">
                    <label>Data Type</label>
                    <select class="form-control condition-data-type" id="condition-datatype-${index}">
                        <option value="string" ${condition.data_type === 'string' ? 'selected' : ''}>String</option>
                        <option value="number" ${condition.data_type === 'number' ? 'selected' : ''}>Number</option>
                        <option value="boolean" ${condition.data_type === 'boolean' ? 'selected' : ''}>Boolean</option>
                    </select>
                </div>
                <div class="condition-delete">
                    <button type="button" class="btn btn-danger btn-sm" onclick="removeConditionField(${index})"><i class="fas fa-trash"></i></button>
                </div>
            </div>
        </div>`;
    });
    container.innerHTML = html;
    for (let i = 0; i < conditionsList.length; i++) attachConditionEventListeners(i);
    updateConditionCounter();
}

function attachConditionEventListeners(index) {
    const fieldPath = document.getElementById(`condition-field-${index}`);
    const operator = document.getElementById(`condition-operator-${index}`);
    const value = document.getElementById(`condition-value-${index}`);
    const dataType = document.getElementById(`condition-datatype-${index}`);
    if (fieldPath) fieldPath.oninput = (e) => { conditionsList[index].field_path = e.target.value; };
    if (operator) operator.onchange = (e) => { conditionsList[index].operator = e.target.value; };
    if (value) value.oninput = (e) => { conditionsList[index].value = e.target.value; };
    if (dataType) dataType.onchange = (e) => { conditionsList[index].data_type = e.target.value; };
}

function addConditionField() {
    if (conditionsList.length >= MAX_CONDITIONS) {
        showErrorMessage(`Maximum ${MAX_CONDITIONS} conditions allowed per rule.`);
        return;
    }
    const sourceProtocol = document.getElementById('rule_source_protocol').value;
    conditionsList.push({ condition_id: 0, protocol: sourceProtocol, field_path: '', operator: '==', value: '', data_type: 'string' });
    renderConditionsEditor();
}

function removeConditionField(index) {
    if (confirm('Remove this condition?')) { conditionsList.splice(index,1); renderConditionsEditor(); }
}

function updateConditionCounter() {
    let counterSpan = document.getElementById('conditionCounter');
    const addButton = document.querySelector('button[onclick="addConditionField()"]');
    if (!counterSpan && addButton && addButton.parentNode) {
        counterSpan = document.createElement('span');
        counterSpan.id = 'conditionCounter';
        counterSpan.className = 'ml-2 text-muted small';
        addButton.parentNode.insertBefore(counterSpan, addButton.nextSibling);
    }
    if (counterSpan) {
        const remaining = MAX_CONDITIONS - conditionsList.length;
        if (remaining <= 0) {
            counterSpan.innerHTML = ` <i class="fas fa-exclamation-triangle"></i> Maximum ${MAX_CONDITIONS} conditions reached.`;
            counterSpan.style.color = '#dc2626';
        } else {
            counterSpan.innerHTML = ` ${conditionsList.length} / ${MAX_CONDITIONS} conditions used. ${remaining} remaining.`;
            counterSpan.style.color = '#6c7e94';
        }
    }
    if (addButton) {
        if (conditionsList.length >= MAX_CONDITIONS) { addButton.disabled = true; addButton.title = `Maximum ${MAX_CONDITIONS} conditions allowed`; }
        else { addButton.disabled = false; addButton.title = ''; }
    }
}

// ===== IMPORT/EXPORT/RESET =====
async function exportRules() {
    try {
        const response = await fetch('rule-crud-api.php?action=export_rules');
        const data = await response.json();
        if (data.success) {
            const dataStr = JSON.stringify(data.rules, null, 2);
            const dataUri = 'data:application/json;charset=utf-8,'+ encodeURIComponent(dataStr);
            const link = document.createElement('a');
            link.setAttribute('href', dataUri);
            link.setAttribute('download', `cle_analog_rules_${new Date().toISOString().slice(0,19)}.json`);
            link.click();
            showSuccessMessage('Rules exported');
        } else showErrorMessage('Export failed');
    } catch(err) { showErrorMessage('Export error'); }
}

function importRules() {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = 'application/json';
    input.onchange = async (e) => {
        const file = e.target.files[0];
        const reader = new FileReader();
        reader.onload = async (event) => {
            try {
                const rules = JSON.parse(event.target.result);
                const response = await fetch('rule-crud-api.php?action=import_rules', { 
                    method: 'POST', 
                    headers: { 'Content-Type': 'application/json' }, 
                    body: JSON.stringify({ rules: rules }) 
                });
                const result = await response.json();
                if (result.success) { showSuccessMessage('Rules imported'); loadRules(); }
                else showErrorMessage('Import failed: ' + (result.error || 'Unknown'));
            } catch(err) { showErrorMessage('Invalid JSON file'); }
        };
        reader.readAsText(file);
    };
    input.click();
}

async function resetToDefaultRules() {
    if (!confirm('Reset all rules to default? This will delete all existing rules.')) return;
    try {
        const response = await fetch('rule-crud-api.php?action=reset_defaults', { 
            method: 'POST', 
            headers: { 'Content-Type': 'application/json' } 
        });
        const result = await response.json();
        if (result.success) { showSuccessMessage('Reset to defaults'); loadRules(); }
        else showErrorMessage('Reset failed');
    } catch(err) { showErrorMessage('Reset error'); }
}

// ===== INCOMING MESSAGES =====
function loadIncomingMessages() {
    $.ajax({
        url: 'cle-incoming-message-api.php?action=get_messages',
        method: 'GET',
        dataType: 'json',
        success: function(response) {
            if (response.success) { incomingMessages = response.messages; filterMessages(); }
            else $('#incomingMessagesContainer').html('<div class="text-center text-muted py-4">Failed to load messages</div>');
        },
        error: function() { $('#incomingMessagesContainer').html('<div class="text-center text-muted py-4">Error loading messages</div>'); }
    });
}

function filterMessages() {
    let filtered = incomingMessages;
    if (currentProtocolFilter !== 'all') filtered = incomingMessages.filter(m => m.protocol === currentProtocolFilter);
    renderMessages(filtered);
}

function renderMessages(messages) {
    const container = document.getElementById('incomingMessagesContainer');
    if (!container) return;
    if (messages.length === 0) { 
        container.innerHTML = '<div class="text-center text-muted py-4"><i class="fas fa-inbox"></i> No messages received yet</div>'; 
        return; 
    }
    let html = '';
    messages.forEach(msg => {
        let protocolDisplay = msg.protocol.toUpperCase();
        let protocolIcon = '';
        let protocolClass = `protocol-${msg.protocol}`;
        if (msg.protocol === 'mqtt') { protocolIcon = 'fa-share-alt'; protocolDisplay = 'MQTT'; }
        else if (msg.protocol === 'dds') { protocolIcon = 'fa-project-diagram'; protocolDisplay = 'DDS'; }
        else if (msg.protocol === 'opcua') { protocolIcon = 'fa-industry'; protocolDisplay = 'OPC-UA'; }
        else if (msg.protocol === 'rest-api') { protocolIcon = 'fa-code'; protocolDisplay = 'REST-API'; }
        else { protocolIcon = 'fa-exchange-alt'; }
        let formattedPayload = '';
        try { formattedPayload = syntaxHighlightJson(JSON.stringify(msg.payload, null, 2)); } catch(e) { formattedPayload = '{}'; }
        
        let processedBadge = msg.processed 
            ? '<span class="processed-badge yes">✓ Processed</span>' 
            : '<span class="processed-badge no">⏳ Pending</span>';
        
        html += `<div class="message-item" id="msg-${msg.id}">
            <div class="message-header">
                <div>
                    <span class="message-protocol ${protocolClass}"><i class="fas ${protocolIcon}"></i> ${escapeHtml(protocolDisplay)}</span>
                    <span class="message-id-badge">ID: ${msg.id}</span>
                    ${processedBadge}
                </div>
                <div>
                    <span class="message-time"><i class="far fa-clock"></i> ${escapeHtml(msg.received_at)}</span>
                    <button class="btn btn-danger btn-xs ml-2 delete-btn" onclick="deleteMessage(${msg.id})" title="Delete this message">
                        <i class="fas fa-trash"></i>
                    </button>
                </div>
            </div>
            <div class="message-payload"><pre>${formattedPayload}</pre></div>
        </div>`;
    });
    container.innerHTML = html;
}

// ===== DELETE MESSAGE FUNCTIONS =====

// Delete single message
async function deleteMessage(messageId) {
    if (!confirm('Delete this message?')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=delete_message', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ message_id: messageId })
        });
        const result = await response.json();
        if (result.success) {
            showSuccessMessage('Message deleted');
            loadIncomingMessages();
        } else {
            showErrorMessage('Failed to delete message: ' + (result.error || 'Unknown error'));
        }
    } catch(err) {
        showErrorMessage('Error deleting message');
        console.error(err);
    }
}

// Clear all messages
async function clearAllMessages() {
    if (!confirm('Delete ALL incoming messages? This cannot be undone.')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=clear_all', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ confirm: true })
        });
        const result = await response.json();
        if (result.success) {
            showSuccessMessage('All messages cleared');
            loadIncomingMessages();
        } else {
            showErrorMessage('Failed to clear messages: ' + (result.error || 'Unknown error'));
        }
    } catch(err) {
        showErrorMessage('Error clearing messages');
        console.error(err);
    }
}

// Delete processed messages
async function deleteProcessedMessages() {
    if (!confirm('Delete all processed messages? (Unprocessed messages will be kept)')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=delete_processed', {
            method: 'POST'
        });
        const result = await response.json();
        if (result.success) {
            showSuccessMessage(result.message || 'Processed messages deleted');
            loadIncomingMessages();
        } else {
            showErrorMessage('Failed to delete processed messages: ' + (result.error || 'Unknown error'));
        }
    } catch(err) {
        showErrorMessage('Error deleting processed messages');
        console.error(err);
    }
}

// ===== UTILITY FUNCTIONS =====

function syntaxHighlightJson(json) {
    json = json.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
    return json.replace(/("(\\u[a-zA-Z0-9]{4}|\\[^u]|[^\\"])*"(\s*:)?|\b(true|false|null)\b|-?\d+(?:\.\d*)?(?:[eE][+\-]?\d+)?)/g, function(match) {
        let cls = 'json-number';
        if (/^"/.test(match)) { if (/:$/.test(match)) cls = 'json-key'; else cls = 'json-string'; }
        else if (/true|false/.test(match)) cls = 'json-boolean';
        return '<span class="' + cls + '">' + match + '</span>';
    });
}

function escapeHtml(s) { 
    if (!s) return ''; 
    return String(s).replace(/[&<>]/g, m => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;' }[m])); 
}

function showSuccessMessage(msg) { 
    const d = document.getElementById('success_message'); 
    d.querySelector('p').innerHTML = '✅ ' + msg; 
    d.style.display = 'block'; 
    setTimeout(() => d.style.display = 'none', 3000); 
}

function showErrorMessage(msg) { 
    const d = document.getElementById('error_message'); 
    d.querySelector('p').innerHTML = '❌ ' + msg; 
    d.style.display = 'block'; 
    setTimeout(() => d.style.display = 'none', 3000); 
}

$(document).ready(function() {
    document.getElementById('rule_action').addEventListener('change', updateActionUI);
    document.getElementById('rule_source_protocol').addEventListener('change', syncConditionProtocols);
    
    loadRules();
    loadIncomingMessages();
    setInterval(loadIncomingMessages, 10000);
    $('.protocol-tab').on('click', function() {
        $('.protocol-tab').removeClass('active');
        $(this).addClass('active');
        currentProtocolFilter = $(this).data('protocol');
        loadRules();
        filterMessages();
    });
});
</script>

<?php require '_assets/includes/foot-include.php'; ?>