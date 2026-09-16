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

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fetch relays that use control method 8 (CLE) — informational only
$eligibleRelays = [];
$query = "SELECT id FROM output WHERE control = 8 ORDER BY id";
$result = mysqli_query($con, $query);
if ($result) {
    while ($row = mysqli_fetch_assoc($result)) {
        $eligibleRelays[] = $row['id'];  // 0-based output id
    }
}

require '_assets/includes/head-include.php'; 
?>

<title>Conditional Logic Engine (CLE) - Digital Relay Rules</title>
<style>
    /* ================================
       General
       ================================ */
    .info-message {
        font-size: 0.85rem;
        background-color: #f4f6f9;
        border-left: 3px solid #6c86a3;
        padding: 0.75rem;
        margin-bottom: 1rem;
        border-radius: 0.375rem;
        color: #2c3e4e;
    }
    .info-message.blue   { background-color: #eef2fa; border-left-color: #4a6fa5; }
    .info-message.green  { background-color: #e8f5e9; border-left-color: #4c9f70; }
    .info-message.orange { background-color: #fff3e0; border-left-color: #e65100; }

    /* ================================
       Protocol tabs
       ================================ */
    .protocol-tabs {
        display: flex;
        gap: 8px;
        margin-bottom: 20px;
        flex-wrap: wrap;
    }
    .protocol-tab {
        padding: 8px 20px;
        background: #ffffff;
        border: 1px solid #dce3ec;
        border-radius: 30px;
        cursor: pointer;
        transition: all 0.2s ease;
        font-weight: 500;
        font-size: 0.85rem;
        color: #4a5b6e;
    }
    .protocol-tab:hover { background: #eef2f7; border-color: #cbd5e1; }
    .protocol-tab.active { background: #2c3e4e; color: white; border-color: #2c3e4e; }
    .protocol-tab i { margin-right: 8px; }

    /* ================================
       Relay group & rule cards
       ================================ */
    .relay-group {
        background: white;
        border-radius: 10px;
        margin-bottom: 20px;
        overflow: hidden;
        border: 1px solid #e5eaef;
        box-shadow: 0 1px 2px rgba(0,0,0,0.03);
    }
    .relay-header {
        background: #f0f3f8;
        padding: 12px 20px;
        display: flex;
        justify-content: space-between;
        align-items: center;
        border-bottom: 1px solid #e5eaef;
    }
    .relay-title {
        font-size: 16px;
        font-weight: 600;
        color: #1e2f3e;
    }
    .relay-title i { margin-right: 10px; color: #5c6f87; }

    .rule-card {
        background: #ffffff;
        border-radius: 8px;
        padding: 16px;
        margin-bottom: 12px;
        border: 1px solid #edf1f7;
        transition: all 0.1s ease;
        position: relative;
    }
    .rule-card.enabled  { border-left: 4px solid #4c9f70; background: #fefefe; }
    .rule-card.disabled { border-left: 4px solid #a0aaba; background: #fbfdfe; opacity: 0.7; }

    .rule-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
        margin-bottom: 12px;
        flex-wrap: wrap;
        gap: 10px;
    }
    .rule-name { font-size: 14px; font-weight: 600; color: #1a2c3e; }
    .rule-actions-buttons { display: flex; gap: 8px; }
    .rule-actions-buttons button { padding: 4px 8px; font-size: 11px; border-radius: 4px; }

    .protocol-badge {
        display: inline-block;
        padding: 3px 10px;
        border-radius: 30px;
        font-size: 10px;
        font-weight: 500;
        margin-left: 8px;
        background: #eef2f6;
        color: #2c3e4e;
    }

    .rule-conditions {
        background: #f8fafd;
        padding: 10px 12px;
        border-radius: 6px;
        margin: 10px 0;
        font-size: 12px;
        border: 1px solid #eef2f8;
    }
    .condition-item {
        background: #ffffff;
        border-radius: 6px;
        padding: 8px 12px;
        margin-bottom: 8px;
        border: 1px solid #e2e8f0;
        display: flex;
        justify-content: space-between;
        align-items: center;
        flex-wrap: wrap;
        gap: 10px;
    }
    .condition-item:last-child { margin-bottom: 0; }
    .condition-content { flex: 1; }

    .logic-separator {
        text-align: center;
        padding: 4px;
        font-size: 11px;
        font-weight: bold;
        color: #6c86a3;
        background: #f1f5f9;
        border-radius: 4px;
        margin: 5px 0;
    }

    .rule-action {
        background: #f0f4f9;
        padding: 5px 12px;
        border-radius: 30px;
        margin: 8px 0;
        font-size: 12px;
        display: inline-block;
        color: #2c3e4e;
    }

    .status-badge {
        display: inline-block;
        padding: 3px 10px;
        border-radius: 30px;
        font-size: 10px;
        font-weight: 500;
    }
    .status-enabled  { background: #e3f5ec; color: #2a6e47; }
    .status-disabled { background: #edf1f5; color: #6c7e94; }

    /* ================================
       Incoming messages
       ================================ */
    .messages-container { max-height: 400px; overflow-y: auto; }

    .message-item {
        background: #f8fafd;
        border: 1px solid #eef2f8;
        border-radius: 8px;
        padding: 12px;
        margin-bottom: 12px;
        font-family: monospace;
        font-size: 12px;
        position: relative;
        transition: all 0.2s ease;
    }
    .message-item:hover { border-color: #cbd5e1; }
    .message-item .delete-btn { opacity: 0; transition: opacity 0.2s ease; }
    .message-item:hover .delete-btn { opacity: 1; }

    .message-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
        margin-bottom: 8px;
        padding-bottom: 6px;
        border-bottom: 1px solid #e2e8f0;
    }
    .message-protocol {
        font-weight: 600;
        padding: 2px 8px;
        border-radius: 4px;
        font-size: 10px;
    }
    .protocol-mqtt     { background: #e3f2fd; color: #1565c0; }
    .protocol-dds      { background: #f3e5f5; color: #6a1b9a; }
    .protocol-opcua    { background: #fff3e0; color: #e65100; }
    .protocol-rest-api { background: #e8f5e9; color: #2e7d32; }
    .message-time      { font-size: 10px; color: #7a8aa0; }

    .message-payload {
        background: #1e2a3a;
        color: #e2e8f0;
        padding: 10px;
        border-radius: 6px;
        overflow-x: auto;
        font-size: 11px;
        margin-top: 8px;
    }
    .message-payload pre { margin: 0; white-space: pre-wrap; word-wrap: break-word; }

    .message-id-badge {
        font-size: 9px;
        background: #eef2f6;
        color: #6c7e94;
        padding: 1px 6px;
        border-radius: 10px;
        margin-left: 6px;
    }
    .processed-badge { font-size: 9px; padding: 2px 8px; border-radius: 10px; margin-left: 6px; }
    .processed-badge.yes { background: #d4edda; color: #155724; }
    .processed-badge.no  { background: #f8d7da; color: #721c24; }

    /* ================================
       Buttons (theme)
       ================================ */
    .refresh-btn { float: right; margin-top: -5px; }
    .btn-sm { padding: 5px 12px; font-size: 12px; border-radius: 6px; }
    .btn-xs { padding: 2px 6px; font-size: 10px; border-radius: 3px; line-height: 1.5; }
    .btn-primary   { background: #2c3e4e; border-color: #2c3e4e; }
    .btn-primary:hover { background: #1f2f3e; border-color: #1f2f3e; }
    .btn-success   { background: #4c6a5e; border-color: #4c6a5e; }
    .btn-success:hover { background: #3d5a4e; border-color: #3d5a4e; }
    .btn-info      { background: #5c7a8c; border-color: #5c7a8c; }
    .btn-info:hover { background: #4c6a7c; border-color: #4c6a7c; }
    .btn-warning   { background: #b66d3a; border-color: #b66d3a; color: white; }
    .btn-warning:hover { background: #a55d2a; border-color: #a55d2a; color: white; }
    .btn-danger    { background: #aa5a5a; border-color: #aa5a5a; }
    .btn-danger:hover { background: #8a4a4a; border-color: #8a4a4a; }
    .btn-secondary { background: #8a9bb0; border-color: #8a9bb0; }
    .btn-secondary:hover { background: #7a8ba0; border-color: #7a8ba0; }
    .btn-danger.btn-xs { background: #dc3545; border-color: #dc3545; color: white; }
    .btn-danger.btn-xs:hover { background: #c82333; border-color: #bd2130; }

    /* ================================
       Modal
       ================================ */
    .modal-header {
        background: #2c3e4e;
        color: white;
        border-radius: 10px 10px 0 0;
        border-bottom: none;
    }
    .modal-header .close { color: white; opacity: 0.8; }
    #ruleModal .modal-dialog {
        max-width: 95%;
        width: 95%;
        margin: 0.5rem auto;
    }
    @media (min-width: 1400px) { #ruleModal .modal-dialog { max-width: 90%; width: 90%; } }
    @media (min-width: 1600px) { #ruleModal .modal-dialog { max-width: 85%; width: 85%; } }
    #ruleModal .modal-content { max-height: 95vh; border-radius: 12px; }
    #ruleModal .modal-body {
        max-height: calc(95vh - 140px);
        overflow-y: auto;
        padding: 20px 30px;
    }
    #ruleModal .form-group { margin-bottom: 0.75rem; }
    #ruleModal .row { margin-bottom: 0.25rem; }

    /* ================================
       Feedback messages
       ================================ */
    .success_message, .error_message {
        display: none;
        padding: 12px 16px;
        margin-bottom: 20px;
        border-radius: 8px;
    }
    .success_message { background-color: #e6f4ea; color: #2a6e47; border: 1px solid #c8e0d4; }
    .error_message   { background-color: #fdf0f0; color: #aa5a5a; border: 1px solid #f0dcdc; }

    .empty-rules { text-align: center; padding: 40px; color: #8a9bb0; }
    .card-header.bg-gradient {
        background: #eef2f7;
        color: #1e2f3e;
        border-bottom: 1px solid #e2e8f0;
        font-weight: 600;
    }
    .badge-light {
        background-color: #eef2f6;
        color: #2c3e4e;
        font-weight: normal;
        padding: 3px 10px;
        border-radius: 30px;
    }

    .form-control { border-radius: 6px; border-color: #dce3ec; }
    .form-control:focus { border-color: #8a9bb0; box-shadow: none; }

    .card { border: 1px solid #e5eaef; border-radius: 12px; box-shadow: 0 1px 2px rgba(0,0,0,0.03); }
    .card-body { background: white; }
    hr { border-color: #eef2f6; }

    /* JSON syntax highlight */
    .json-key    { color: #f59e0b; }
    .json-string { color: #10b981; }
    .json-number { color: #3b82f6; }
    .json-boolean{ color: #ef4444; }

    /* ================================
       Condition editor — single-line rows
       ================================ */
    .condition-row {
        background: #f8fafc;
        border: 1px solid #e2e8f0;
        border-radius: 8px;
        padding: 12px 15px;
        margin-bottom: 10px;
    }
    .condition-fields {
        display: flex;
        flex-wrap: nowrap;
        gap: 10px;
        align-items: flex-end;
    }
    .condition-field {
        flex: 1 1 0;
        min-width: 110px;
    }
    .condition-field label {
        display: block;
        font-size: 0.65rem;
        font-weight: 600;
        margin-bottom: 4px;
        color: #4a5568;
        text-transform: uppercase;
        letter-spacing: 0.3px;
    }
    .condition-field select,
    .condition-field input {
        width: 100%;
        padding: 6px 10px;
        font-size: 0.85rem;
    }
    .condition-delete {
        flex: 0 0 auto;
        display: flex;
        align-items: center;
        padding-bottom: 2px;
    }
    .condition-delete button {
        width: 32px;
        height: 32px;
        padding: 0;
        display: inline-flex;
        align-items: center;
        justify-content: center;
    }
    select.condition-protocol:disabled {
        background-color: #f0f3f8;
        cursor: not-allowed;
        opacity: 0.7;
    }

    /* Action value group */
    .action-value-group {
        margin-top: 10px;
        margin-bottom: 15px;
        padding: 12px 18px;
        background: #f8fafc;
        border-radius: 8px;
        border-left: 3px solid #4c9f70;
    }
    .help-text { font-size: 0.75rem; color: #6c7e94; margin-top: 4px; }
    .badge-info {
        background-color: #5c7a8c;
        color: white;
        padding: 2px 6px;
        border-radius: 4px;
        font-size: 10px;
        margin-left: 6px;
    }

    button[onclick="addConditionField()"]:disabled,
    button[onclick*="openAddRuleModal"]:disabled {
        opacity: 0.6;
        cursor: not-allowed;
    }

    @media (max-width: 768px) {
        .condition-fields { flex-wrap: wrap; }
        .condition-field { min-width: 100%; }
        .condition-delete { width: 100%; justify-content: flex-end; }
    }
</style>
</head>
<body class="bg-light">

<?php require '_assets/includes/topnav-include.php'; ?>

<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    
    <div class="content p-4">
        <div class="container-fluid">
            <h2 class="mb-3" style="font-weight: 500; color: #1e2f3e;">Conditional Logic Engine (CLE) — Digital Relays
                <a href="manual.php?page=cle.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            <p class="mb-3 text-muted" style="color: #6c7e94 !important;">Multi-Protocol Rules Engine for Digital Relay Control (MQTT · DDS · OPC-UA · REST-API)</p>
            
            <div class="protocol-tabs">
                <div class="protocol-tab active" data-protocol="all"><i class="fas fa-globe"></i> All Protocols</div>
                <div class="protocol-tab" data-protocol="mqtt"><i class="fas fa-share-alt"></i> MQTT</div>
                <div class="protocol-tab" data-protocol="dds"><i class="fas fa-project-diagram"></i> DDS</div>
                <div class="protocol-tab" data-protocol="opcua"><i class="fas fa-industry"></i> OPC-UA</div>
                <div class="protocol-tab" data-protocol="rest-api"><i class="fas fa-code"></i> REST-API</div>
            </div>
            
            <div id="success_message" class="success_message"><p>✅ Operation completed successfully!</p></div>
            <div id="error_message" class="error_message"><p>❌ Error performing operation.</p></div>
            
            <!-- ============ INCOMING MESSAGES ============ -->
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
                    <div class="info-message"><strong>📡 Real-time Data:</strong> Latest messages received from MQTT, DDS, OPC-UA, and REST-API publishers.</div>
                    <div id="incomingMessagesContainer" class="messages-container">
                        <div class="text-center text-muted py-4"><i class="fas fa-spinner fa-spin"></i> Loading messages...</div>
                    </div>
                </div>
            </div>
            
            <!-- ============ IMPORT / EXPORT ============ -->
            <div class="card mb-4">
                <div class="card-body">
                    <button class="btn btn-sm btn-success" onclick="exportRules()"><i class="fas fa-download"></i> Export Rules</button>
                    <button class="btn btn-sm btn-info" onclick="importRules()"><i class="fas fa-upload"></i> Import Rules</button>
                </div>
            </div>
            
            <!-- ============ CLE RULES ============ -->
            <div class="card">
                <div class="card-header bg-gradient"><h5 class="mb-0"><i class="fas fa-list"></i> CLE Rules (Digital Relays)</h5></div>
                <div class="card-body">
                    <div class="info-message blue">
                        <strong>📌 Structure:</strong><br>
                        • <strong>Relay 1–8</strong> can have multiple Rules (max <strong>5 rules per relay</strong>)<br>
                        • <strong>Each Rule</strong> can have multiple Conditions (max <strong>5 conditions per rule</strong>) combined with AND / OR / XOR logic<br>
                        • <strong>Each Condition</strong> automatically uses the same protocol as the Rule<br>
                        • <strong>Actions:</strong> Activate, Deactivate, Toggle, Pulse On, Pulse Off<br>
                        • Selected relay must have control method <strong>8 (Conditional Logic Engine)</strong> configured in Relay settings.
                    </div>
                    <div id="rulesContainer">
                        <div class="text-center text-muted py-4">
                            <i class="fas fa-spinner fa-spin"></i> Loading rules...
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
</div>

<!-- ================ RULE MODAL ================ -->
<div id="ruleModal" class="modal fade" tabindex="-1" role="dialog">
    <div class="modal-dialog" role="document">
        <div class="modal-content">
            <div class="modal-header">
                <h5 class="modal-title" id="ruleModalTitle">Add New Rule</h5>
                <button type="button" class="close" data-dismiss="modal">&times;</button>
            </div>
            <div class="modal-body">
                <input type="hidden" id="edit_rule_id" value="0">
                
                <!-- Basic Settings -->
                <div class="row">
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Relay</strong></label>
                            <select id="rule_output_id" class="form-control">
                                <option value="1">Relay 1</option>
                                <option value="2">Relay 2</option>
                                <option value="3">Relay 3</option>
                                <option value="4">Relay 4</option>
                                <option value="5">Relay 5</option>
                                <option value="6">Relay 6</option>
                                <option value="7">Relay 7</option>
                                <option value="8">Relay 8</option>
                            </select>
                            <div class="alert alert-warning mt-2 p-2" style="font-size: 0.8rem; margin-bottom: 0;">
                                <i class="fas fa-info-circle"></i>
                                Relay must have control method <strong>8 (CLE)</strong>.
                            </div>
                        </div>
                    </div>
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Source Protocol</strong></label>
                            <select id="rule_source_protocol" class="form-control">
                                <option value="mqtt">MQTT Only</option>
                                <option value="dds">DDS Only</option>
                                <option value="opcua">OPC-UA Only</option>
                                <option value="rest-api">REST-API Only</option>
                            </select>
                        </div>
                    </div>
                    <div class="col-md-4">
                        <div class="form-group">
                            <label><strong>Logic Operator</strong></label>
                            <select id="rule_logic_operator" class="form-control">
                                <option value="AND">AND — All conditions true</option>
                                <option value="OR">OR — Any condition true</option>
                                <option value="XOR">XOR — Exactly one true</option>
                            </select>
                        </div>
                    </div>
                </div>
                
                <!-- Action & Status -->
                <div class="row">
                    <div class="col-md-6">
                        <div class="form-group">
                            <label><strong>Action</strong></label>
                            <select id="rule_action" class="form-control">
                                <optgroup label="🔌 Relay Actions">
                                    <option value="activate">Activate Relay (ON)</option>
                                    <option value="deactivate">Deactivate Relay (OFF)</option>
                                    <option value="toggle">Toggle Relay</option>
                                    <option value="pulse_on">Pulse ON (then OFF)</option>
                                    <option value="pulse_off">Pulse OFF (then ON)</option>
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
                
                <!-- Action Value -->
                <div class="form-group action-value-group">
                    <label><strong id="actionValueLabel">Delay before Activate (seconds)</strong> <small class="text-muted" id="actionValueUnit">- Wait time</small></label>
                    <input type="number" id="rule_action_value" class="form-control" placeholder="e.g., 5" step="0.1" min="0">
                    <div class="help-text">
                        <i class="fas fa-info-circle"></i>
                        <span id="actionValueHelpText">Wait this many seconds BEFORE activating the relay. Use 0 for immediate activation.</span>
                    </div>
                </div>
                
                <hr>
                
                <!-- Conditions -->
                <div class="form-group">
                    <label><strong>Conditions</strong> <small class="text-muted">(Max 5 per rule)</small></label>
                    <div id="conditionsEditorContainer"></div>
                    <button type="button" class="btn btn-sm btn-secondary mt-2" onclick="addConditionField()">
                        <i class="fas fa-plus"></i> Add Condition
                    </button>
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
let currentProtocolFilter = 'all';
let incomingMessages = [];
let conditionsList = [];
const MAX_CONDITIONS = 5;
const MAX_RULES_PER_RELAY = 5;

// ============================================================
// ACTION UI
// ============================================================
function updateActionUI() {
    const action = document.getElementById('rule_action').value;
    const label  = document.getElementById('actionValueLabel');
    const unit   = document.getElementById('actionValueUnit');
    const help   = document.getElementById('actionValueHelpText');
    const input  = document.getElementById('rule_action_value');

    switch (action) {
        case 'activate':
            label.innerHTML = 'Delay before Activate (seconds)';
            unit.innerHTML  = '- Wait time';
            help.innerHTML  = 'Wait this many seconds BEFORE activating the relay. Use 0 for immediate activation.';
            input.placeholder = 'e.g., 5 (wait 5 seconds then activate)';
            break;
        case 'deactivate':
            label.innerHTML = 'Delay before Deactivate (seconds)';
            unit.innerHTML  = '- Wait time';
            help.innerHTML  = 'Wait this many seconds BEFORE deactivating the relay. Use 0 for immediate deactivation.';
            input.placeholder = 'e.g., 5 (wait 5 seconds then deactivate)';
            break;
        case 'toggle':
            label.innerHTML = 'Delay before Toggle (seconds)';
            unit.innerHTML  = '- Wait time';
            help.innerHTML  = 'Wait this many seconds BEFORE toggling the relay. Use 0 for immediate toggle.';
            input.placeholder = 'e.g., 5 (wait 5 seconds then toggle)';
            break;
        case 'pulse_on':
            label.innerHTML = 'Pulse Duration (seconds)';
            unit.innerHTML  = '- Pulse length';
            help.innerHTML  = 'Duration of the ON pulse. The relay turns ON for this many seconds, then OFF automatically.';
            input.placeholder = 'e.g., 3 (turn ON for 3 seconds)';
            break;
        case 'pulse_off':
            label.innerHTML = 'Pulse Duration (seconds)';
            unit.innerHTML  = '- Pulse length';
            help.innerHTML  = 'Duration of the OFF pulse. The relay turns OFF for this many seconds, then ON automatically.';
            input.placeholder = 'e.g., 3 (turn OFF for 3 seconds)';
            break;
        default:
            label.innerHTML = 'Action Value (seconds)';
            unit.innerHTML  = '- Time value';
            help.innerHTML  = 'Specify the time value in seconds for this action.';
            input.placeholder = 'Enter value in seconds';
    }
}

// ============================================================
// CONDITION PROTOCOL SYNC
// ============================================================
function syncConditionProtocols() {
    const sourceProtocol = document.getElementById('rule_source_protocol').value;
    document.querySelectorAll('.condition-protocol').forEach(select => {
        select.value = sourceProtocol;
        select.disabled = true;
        const index = select.id.replace('condition-protocol-', '');
        if (conditionsList[index]) conditionsList[index].protocol = sourceProtocol;
    });
}

// ============================================================
// RULES: LOAD & RENDER
// ============================================================
async function loadRules() {
    const container = document.getElementById('rulesContainer');
    if (container) {
        container.innerHTML = '<div class="text-center text-muted py-4"><i class="fas fa-spinner fa-spin"></i> Loading rules...</div>';
    }

    try {
        let url = 'fetch-rules-api.php';
        if (currentProtocolFilter !== 'all') url += '?protocol=' + encodeURIComponent(currentProtocolFilter);

        const response = await fetch(url);
        const text     = await response.text();

        // --- Guard: non-JSON response (e.g. PHP warning before JSON) ---
        let data;
        try {
            data = JSON.parse(text);
        } catch (parseErr) {
            console.error('fetch-rules-api.php returned non-JSON:', text);
            showErrorMessage('Server returned invalid JSON. Check the PHP error log.');
            renderRules([]);   // <-- ensures "Add your first rule" button appears
            return;
        }

        if (!data.success) {
            showErrorMessage(data.error || 'Failed to load rules');
            renderRules([]);   // <-- same
            return;
        }

        renderRules(Array.isArray(data.outputs) ? data.outputs : []);
    } catch (err) {
        console.error(err);
        showErrorMessage('API Error: ' + err.message);
        renderRules([]);       // <-- ensures button appears even on hard failure
    }
}

function renderRules(outputs) {
    const container = document.getElementById('rulesContainer');
    if (!container) return;
    container.innerHTML = '';

    // Normalise + build rule counts
    outputs = Array.isArray(outputs) ? outputs : [];
    window.relayRuleCounts = {};
    outputs.forEach(output => {
        window.relayRuleCounts[output.output_id] = output.rules ? output.rules.length : 0;
    });

    // ---- Empty state: no relays at all -> show "Add your first rule" ----
    if (outputs.length === 0) {
        container.innerHTML = `
            <div class="empty-rules">
                <i class="fas fa-cogs fa-3x mb-3"></i>
                <p>No CLE rules configured.</p>
                <button class="btn btn-primary btn-sm" onclick="openAddRuleModal(1)">
                    <i class="fas fa-plus"></i> Add your first rule
                </button>
            </div>`;
        return;
    }

    outputs.forEach(output => {
        let rulesHtml = '';
        const ruleCount = output.rules ? output.rules.length : 0;
        const maxRulesReached = ruleCount >= MAX_RULES_PER_RELAY;

        if (!output.rules || output.rules.length === 0) {
            rulesHtml = `<div class="text-center text-muted py-3">No rules configured.</div>`;
        } else {
            output.rules.forEach(rule => {
                let conditionsHtml = '';
                if (!rule.conditions || rule.conditions.length === 0) {
                    conditionsHtml = `<div class="text-muted text-center py-2">No conditions (rule always triggers)</div>`;
                } else {
                    rule.conditions.forEach((condition, idx) => {
                        let protocolDisplay = condition.protocol;
                        if (protocolDisplay === 'rest-api') protocolDisplay = 'REST-API';
                        conditionsHtml += `<div class="condition-item"><div class="condition-content"><span class="badge badge-primary">${escapeHtml(protocolDisplay.toUpperCase())}</span> <strong>${escapeHtml(condition.field_path)}</strong> <span>${escapeHtml(condition.operator)}</span> <code>${escapeHtml(condition.value)}</code> <small>(${escapeHtml(condition.data_type)})</small></div></div>`;
                        if (idx < rule.conditions.length - 1) conditionsHtml += `<div class="logic-separator">${escapeHtml(rule.logic_operator)}</div>`;
                    });
                }
                const enabledBadge = rule.is_enabled
                    ? '<span class="status-badge status-enabled">Enabled</span>'
                    : '<span class="status-badge status-disabled">Disabled</span>';

                let actionDisplay = '';
                let actionValueDisplay = '';

                switch(rule.action) {
                    case 'activate':
                        actionDisplay = 'Activate Relay (ON)';
                        actionValueDisplay = rule.action_value == 0 ? ' (Immediate)' : ` (After ${rule.action_value}s delay)`;
                        break;
                    case 'deactivate':
                        actionDisplay = 'Deactivate Relay (OFF)';
                        actionValueDisplay = rule.action_value == 0 ? ' (Immediate)' : ` (After ${rule.action_value}s delay)`;
                        break;
                    case 'toggle':
                        actionDisplay = 'Toggle Relay';
                        actionValueDisplay = rule.action_value == 0 ? ' (Immediate)' : ` (After ${rule.action_value}s delay)`;
                        break;
                    case 'pulse_on':
                        actionDisplay = 'Pulse ON (then OFF)';
                        actionValueDisplay = ` (Duration: ${rule.action_value}s)`;
                        break;
                    case 'pulse_off':
                        actionDisplay = 'Pulse OFF (then ON)';
                        actionValueDisplay = ` (Duration: ${rule.action_value}s)`;
                        break;
                    default:
                        actionDisplay = rule.action;
                        actionValueDisplay = rule.action_value ? ` (${rule.action_value}s)` : '';
                }

                let sourceProtocolDisplay = rule.source_protocol;
                if (sourceProtocolDisplay === 'rest-api') sourceProtocolDisplay = 'REST-API';

                rulesHtml += `<div class="rule-card ${rule.is_enabled ? 'enabled' : 'disabled'}">
                    <div class="rule-header">
                        <div class="rule-name">
                            <strong><i class="fas fa-gavel"></i> Rule #${rule.rule_id}</strong>
                            ${enabledBadge}
                            <span class="protocol-badge"><i class="fas fa-exchange-alt"></i> ${escapeHtml(sourceProtocolDisplay)}</span>
                        </div>
                        <div class="rule-actions-buttons">
                            <button class="btn btn-secondary btn-sm" onclick="toggleRuleStatus(${rule.rule_id}, ${rule.is_enabled ? 0 : 1})">
                                <i class="fas ${rule.is_enabled ? 'fa-pause' : 'fa-play'}"></i> ${rule.is_enabled ? 'Disable' : 'Enable'}
                            </button>
                            <button class="btn btn-info btn-sm" onclick="editRule(${rule.rule_id})">
                                <i class="fas fa-edit"></i> Edit
                            </button>
                            <button class="btn btn-danger btn-sm" onclick="deleteRule(${rule.rule_id})">
                                <i class="fas fa-trash"></i> Delete
                            </button>
                        </div>
                    </div>
                    <div><span class="rule-action">Action: <strong>${actionDisplay}${actionValueDisplay}</strong></span></div>
                    <div class="rule-conditions">
                        <strong>📥 Conditions (${escapeHtml(rule.logic_operator)})</strong>
                        <div style="margin-top:8px;">${conditionsHtml}</div>
                    </div>
                </div>`;
            });
        }

        const addButtonDisabled = maxRulesReached ? 'disabled' : '';
        const addButtonTitle    = maxRulesReached ? `Maximum ${MAX_RULES_PER_RELAY} rules per relay reached` : 'Add new rule';

        const relayHtml = `<div class="relay-group">
            <div class="relay-header">
                <div class="relay-title">
                    <i class="fas fa-plug"></i> Relay ${escapeHtml(output.output_id)}
                    <span class="badge-light ml-2">${ruleCount} / ${MAX_RULES_PER_RELAY} rule(s)</span>
                </div>
                <div>
                    <button class="btn btn-primary btn-sm" onclick="openAddRuleModal(${output.output_id})" ${addButtonDisabled} title="${addButtonTitle}">
                        <i class="fas fa-plus"></i> Add Rule
                    </button>
                </div>
            </div>
            <div style="padding:15px;">${rulesHtml}</div>
        </div>`;
        container.insertAdjacentHTML('beforeend', relayHtml);
    });
}

// ============================================================
// ADD / EDIT RULE
// ============================================================
function openAddRuleModal(relayId) {
    const currentCount = window.relayRuleCounts ? (window.relayRuleCounts[relayId] || 0) : 0;
    if (currentCount >= MAX_RULES_PER_RELAY) {
        showErrorMessage(`Relay ${relayId} already has maximum ${MAX_RULES_PER_RELAY} rules. Delete some rules first.`);
        return;
    }
    document.getElementById('edit_rule_id').value = '0';
    document.getElementById('rule_output_id').value = relayId;
    document.getElementById('rule_source_protocol').value = 'mqtt';
    document.getElementById('rule_logic_operator').value = 'AND';
    document.getElementById('rule_action').value = 'activate';
    document.getElementById('rule_is_enabled').value = '1';
    document.getElementById('rule_action_value').value = '0';

    conditionsList = [];
    renderConditionsEditor();
    document.getElementById('ruleModalTitle').innerHTML = 'Add New Rule';

    updateActionUI();
    syncConditionProtocols();
    $('#ruleModal').modal('show');
}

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

        updateActionUI();

        conditionsList = rule.conditions || [];
        renderConditionsEditor();
        syncConditionProtocols();

        document.getElementById('ruleModalTitle').innerHTML = 'Edit Rule';
        $('#ruleModal').modal('show');
    } catch(err) { showErrorMessage('Error loading rule data'); }
}

async function saveRule() {
    const ruleId = document.getElementById('edit_rule_id').value;
    const action = document.getElementById('rule_action').value;
    let actionValue = document.getElementById('rule_action_value').value;

    if (actionValue === '' || actionValue === null) actionValue = 0;

    if ((action === 'pulse_on' || action === 'pulse_off') && parseFloat(actionValue) <= 0) {
        showErrorMessage('For Pulse actions, the duration must be greater than 0 seconds');
        return;
    }
    if ((action === 'activate' || action === 'deactivate' || action === 'toggle') && parseFloat(actionValue) < 0) {
        showErrorMessage('Delay value cannot be negative');
        return;
    }

    const data = {
        output_id:       parseInt(document.getElementById('rule_output_id').value),
        source_protocol: document.getElementById('rule_source_protocol').value,
        logic_operator:  document.getElementById('rule_logic_operator').value,
        action:          action,
        action_value:    parseFloat(actionValue),
        priority:        1,
        is_enabled:      parseInt(document.getElementById('rule_is_enabled').value),
        cooldown_seconds: 0
    };
    if (ruleId != 0) data.rule_id = parseInt(ruleId);

    try {
        const action_type = (ruleId == 0) ? 'create_rule' : 'update_rule';
        const response = await fetch(`rule-crud-api.php?action=${action_type}`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(data)
        });
        const result = await response.json();
        if (!result.success) { showErrorMessage(result.error || 'Failed to save rule'); return; }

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

        const rule_id = (ruleId == 0) ? result.rule_id : parseInt(ruleId);
        const conditionsToSave = conditionsList.slice(0, MAX_CONDITIONS);
        for (const condition of conditionsToSave) {
            if (condition.field_path && condition.value) {
                await fetch(`rule-crud-api.php?action=create_condition`, {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({
                        rule_id:    rule_id,
                        protocol:   condition.protocol,
                        field_path: condition.field_path,
                        operator:   condition.operator,
                        value:      condition.value,
                        data_type:  condition.data_type
                    })
                });
            }
        }

        $('#ruleModal').modal('hide');
        showSuccessMessage('Rule saved successfully');
        loadRules();
    } catch(err) { showErrorMessage('Error saving rule'); }
}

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

// ============================================================
// CONDITION EDITOR
// ============================================================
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
                        <option value="mqtt"     ${sourceProtocol === 'mqtt'     ? 'selected' : ''}>MQTT</option>
                        <option value="dds"      ${sourceProtocol === 'dds'      ? 'selected' : ''}>DDS</option>
                        <option value="opcua"    ${sourceProtocol === 'opcua'    ? 'selected' : ''}>OPC-UA</option>
                        <option value="rest-api" ${sourceProtocol === 'rest-api' ? 'selected' : ''}>REST-API</option>
                    </select>
                </div>
                <div class="condition-field">
                    <label>Field Path</label>
                    <input type="text" class="form-control condition-field-path" id="condition-field-${index}"
                           value="${escapeHtml(condition.field_path || '')}" placeholder="e.g., temperature">
                </div>
                <div class="condition-field">
                    <label>Operator</label>
                    <select class="form-control condition-operator" id="condition-operator-${index}">
                        <option value="=="          ${condition.operator === '=='          ? 'selected' : ''}>== (equals)</option>
                        <option value="!="          ${condition.operator === '!='          ? 'selected' : ''}>!= (not equals)</option>
                        <option value=">"           ${condition.operator === '>'           ? 'selected' : ''}>> (greater)</option>
                        <option value="<"           ${condition.operator === '<'           ? 'selected' : ''}>< (less)</option>
                        <option value=">="          ${condition.operator === '>='          ? 'selected' : ''}>>= (greater/equal)</option>
                        <option value="<="          ${condition.operator === '<='          ? 'selected' : ''}><= (less/equal)</option>
                        <option value="contains"    ${condition.operator === 'contains'    ? 'selected' : ''}>contains</option>
                        <option value="starts_with" ${condition.operator === 'starts_with' ? 'selected' : ''}>starts with</option>
                        <option value="ends_with"   ${condition.operator === 'ends_with'   ? 'selected' : ''}>ends with</option>
                    </select>
                </div>
                <div class="condition-field">
                    <label>Value</label>
                    <input type="text" class="form-control condition-value" id="condition-value-${index}"
                           value="${escapeHtml(condition.value || '')}" placeholder="e.g., 25">
                </div>
                <div class="condition-field">
                    <label>Data Type</label>
                    <select class="form-control condition-data-type" id="condition-datatype-${index}">
                        <option value="string"  ${condition.data_type === 'string'  ? 'selected' : ''}>String</option>
                        <option value="number"  ${condition.data_type === 'number'  ? 'selected' : ''}>Number</option>
                        <option value="boolean" ${condition.data_type === 'boolean' ? 'selected' : ''}>Boolean</option>
                    </select>
                </div>
                <div class="condition-delete">
                    <button type="button" class="btn btn-danger btn-sm" onclick="removeConditionField(${index})">
                        <i class="fas fa-trash"></i>
                    </button>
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
    const operator  = document.getElementById(`condition-operator-${index}`);
    const value     = document.getElementById(`condition-value-${index}`);
    const dataType  = document.getElementById(`condition-datatype-${index}`);
    if (fieldPath) fieldPath.oninput = (e) => { conditionsList[index].field_path = e.target.value; };
    if (operator)  operator.onchange = (e) => { conditionsList[index].operator   = e.target.value; };
    if (value)     value.oninput     = (e) => { conditionsList[index].value      = e.target.value; };
    if (dataType)  dataType.onchange = (e) => { conditionsList[index].data_type  = e.target.value; };
}

function addConditionField() {
    if (conditionsList.length >= MAX_CONDITIONS) {
        showErrorMessage(`Maximum ${MAX_CONDITIONS} conditions allowed per rule.`);
        return;
    }
    const sourceProtocol = document.getElementById('rule_source_protocol').value;
    conditionsList.push({
        condition_id: 0,
        protocol:     sourceProtocol,
        field_path:   '',
        operator:     '==',
        value:        '',
        data_type:    'string'
    });
    renderConditionsEditor();
    setTimeout(() => {
        const lastRow = document.getElementById(`condition-row-${conditionsList.length-1}`);
        if (lastRow) lastRow.scrollIntoView({ behavior: 'smooth', block: 'center' });
    }, 100);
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
        if (conditionsList.length >= MAX_CONDITIONS) {
            addButton.disabled = true;
            addButton.title = `Maximum ${MAX_CONDITIONS} conditions allowed`;
        } else {
            addButton.disabled = false;
            addButton.title = '';
        }
    }
}

// ============================================================
// IMPORT / EXPORT / RESET
// ============================================================
async function exportRules() {
    try {
        const response = await fetch('rule-crud-api.php?action=export_rules');
        const data = await response.json();
        if (data.success) {
            const dataStr = JSON.stringify(data.rules, null, 2);
            const dataUri = 'data:application/json;charset=utf-8,' + encodeURIComponent(dataStr);
            const link = document.createElement('a');
            link.setAttribute('href', dataUri);
            link.setAttribute('download', `cle_rules_export_${new Date().toISOString().slice(0,19)}.json`);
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

// ============================================================
// INCOMING MESSAGES
// ============================================================
function loadIncomingMessages() {
    $.ajax({
        url: 'cle-incoming-message-api.php?action=get_messages',
        method: 'GET',
        dataType: 'json',
        success: function(response) {
            if (response.success) { incomingMessages = response.messages; filterMessages(); }
            else $('#incomingMessagesContainer').html('<div class="text-center text-muted py-4">Failed to load messages</div>');
        },
        error: function() {
            $('#incomingMessagesContainer').html('<div class="text-center text-muted py-4">Error loading messages</div>');
        }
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
        if (msg.protocol === 'mqtt')      { protocolIcon = 'fa-share-alt';       protocolDisplay = 'MQTT';     }
        else if (msg.protocol === 'dds')  { protocolIcon = 'fa-project-diagram'; protocolDisplay = 'DDS';      }
        else if (msg.protocol === 'opcua'){ protocolIcon = 'fa-industry';        protocolDisplay = 'OPC-UA';   }
        else if (msg.protocol === 'rest-api') { protocolIcon = 'fa-code';        protocolDisplay = 'REST-API'; }
        else { protocolIcon = 'fa-exchange-alt'; }

        let formattedPayload = '';
        try { formattedPayload = syntaxHighlightJson(JSON.stringify(msg.payload, null, 2)); } catch(e) { formattedPayload = '{}'; }

        const processedBadge = msg.processed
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

// ============================================================
// DELETE MESSAGE FUNCTIONS
// ============================================================
async function deleteMessage(messageId) {
    if (!confirm('Delete this message?')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=delete_message', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ message_id: messageId })
        });
        const result = await response.json();
        if (result.success) { showSuccessMessage('Message deleted'); loadIncomingMessages(); }
        else showErrorMessage('Failed to delete message: ' + (result.error || 'Unknown error'));
    } catch(err) { showErrorMessage('Error deleting message'); console.error(err); }
}

async function clearAllMessages() {
    if (!confirm('Delete ALL incoming messages? This cannot be undone.')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=clear_all', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ confirm: true })
        });
        const result = await response.json();
        if (result.success) { showSuccessMessage('All messages cleared'); loadIncomingMessages(); }
        else showErrorMessage('Failed to clear messages: ' + (result.error || 'Unknown error'));
    } catch(err) { showErrorMessage('Error clearing messages'); console.error(err); }
}

async function deleteProcessedMessages() {
    if (!confirm('Delete all processed messages? (Unprocessed messages will be kept)')) return;
    try {
        const response = await fetch('cle-incoming-message-api.php?action=delete_processed', { method: 'POST' });
        const result = await response.json();
        if (result.success) { showSuccessMessage(result.message || 'Processed messages deleted'); loadIncomingMessages(); }
        else showErrorMessage('Failed to delete processed messages: ' + (result.error || 'Unknown error'));
    } catch(err) { showErrorMessage('Error deleting processed messages'); console.error(err); }
}

// ============================================================
// UTILITIES
// ============================================================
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

// ============================================================
// INIT
// ============================================================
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