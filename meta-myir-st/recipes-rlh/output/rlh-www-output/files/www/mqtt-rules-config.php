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

require '_assets/includes/head-include.php'; 
?>

<title>Conditional Logic Engine (CLE) - Rules Configuration</title>
<style>
    /* Additional styles for CLE */
    .info-message {
        font-size: 0.85rem;
        color: #856404;
        background-color: #fff3cd;
        border-left: 4px solid #ffc107;
        padding: 0.75rem;
        margin-bottom: 1rem;
        border-radius: 0.25rem;
    }
    
    .info-message.blue {
        background-color: #d1ecf1;
        color: #0c5460;
        border-left-color: #17a2b8;
    }
    
    .info-message.green {
        background-color: #d4edda;
        color: #155724;
        border-left-color: #28a745;
    }
    
    .info-message.purple {
        background-color: #e8d5f5;
        color: #4a235a;
        border-left-color: #8e44ad;
    }
    
    .info-message.orange {
        background-color: #ffe5cc;
        color: #cc7000;
        border-left-color: #ff8c00;
    }
    
    /* Protocol Tabs */
    .protocol-tabs {
        display: flex;
        gap: 10px;
        margin-bottom: 20px;
        flex-wrap: wrap;
    }
    
    .protocol-tab {
        padding: 10px 20px;
        background: #f8f9fc;
        border: 1px solid #e3e6f0;
        border-radius: 8px;
        cursor: pointer;
        transition: all 0.3s ease;
        font-weight: 500;
    }
    
    .protocol-tab:hover {
        background: #e3e6f0;
    }
    
    .protocol-tab.active {
        background: linear-gradient(135deg, #2c3e50 0%, #1a1a2e 100%);
        color: white;
        border-color: #2c3e50;
    }
    
    .protocol-tab i {
        margin-right: 8px;
    }
    
    /* Relay Group Styles */
    .relay-group {
        background: white;
        border-radius: 8px;
        margin-bottom: 20px;
        overflow: hidden;
        box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        border: 1px solid #e3e6f0;
    }
    
    .relay-header {
        background: linear-gradient(135deg, #2c3e50 0%, #1a1a2e 100%);
        color: white;
        padding: 12px 20px;
        display: flex;
        justify-content: space-between;
        align-items: center;
    }
    
    .relay-title {
        font-size: 18px;
        font-weight: 600;
    }
    
    .relay-title i {
        margin-right: 10px;
    }
    
    /* Rule Card Styles */
    .rule-card {
        background: #f8f9fa;
        border-radius: 6px;
        padding: 15px;
        margin-bottom: 12px;
        border-left: 4px solid #2196F3;
    }
    
    .rule-card.enabled {
        border-left-color: #28a745;
    }
    
    .rule-card.disabled {
        border-left-color: #dc3545;
        opacity: 0.7;
    }
    
    .rule-card.mqtt {
        border-left-color: #00a8ff;
    }
    
    .rule-card.dds {
        border-left-color: #9b59b6;
    }
    
    .rule-card.opcua {
        border-left-color: #f39c12;
    }
    
    .rule-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
        margin-bottom: 10px;
        flex-wrap: wrap;
        gap: 10px;
    }
    
    .rule-name {
        font-size: 14px;
        font-weight: 600;
    }
    
    .protocol-badge {
        display: inline-block;
        padding: 2px 8px;
        border-radius: 12px;
        font-size: 9px;
        font-weight: 600;
        margin-left: 8px;
    }
    
    .protocol-badge.mqtt {
        background: #00a8ff;
        color: white;
    }
    
    .protocol-badge.dds {
        background: #9b59b6;
        color: white;
    }
    
    .protocol-badge.opcua {
        background: #f39c12;
        color: white;
    }
    
    .rule-conditions {
        background: white;
        padding: 10px;
        border-radius: 4px;
        margin: 8px 0;
        font-size: 12px;
    }
    
    .rule-action {
        background: white;
        padding: 6px 12px;
        border-radius: 4px;
        margin: 8px 0;
        font-size: 12px;
        display: inline-block;
    }
    
    /* Badges */
    .status-badge {
        display: inline-block;
        padding: 2px 8px;
        border-radius: 12px;
        font-size: 10px;
        font-weight: 500;
    }
    
    .status-enabled {
        background: #28a745;
        color: white;
    }
    
    .status-disabled {
        background: #dc3545;
        color: white;
    }
    
    .field-badge {
        display: inline-block;
        padding: 4px 10px;
        background: #e3f2fd;
        border-radius: 12px;
        margin: 3px;
        font-family: monospace;
        font-size: 11px;
        cursor: pointer;
        transition: all 0.2s;
    }
    
    .field-badge.mqtt-field {
        background: #e3f2fd;
    }
    
    .field-badge.dds-field {
        background: #f3e5f5;
    }
    
    .field-badge.opcua-field {
        background: #fff3e0;
    }
    
    .field-badge:hover {
        background: #2196F3;
        color: white;
    }
    
    .condition-badge {
        display: inline-block;
        padding: 2px 8px;
        background: #e8f5e9;
        border-radius: 12px;
        margin: 2px;
        font-family: monospace;
        font-size: 11px;
    }
    
    /* Buttons */
    .btn-sm {
        padding: 4px 8px;
        font-size: 11px;
    }
    
    /* Modal Styles */
    .modal-header {
        background: linear-gradient(135deg, #2c3e50 0%, #1a1a2e 100%);
        color: white;
        border-radius: 8px 8px 0 0;
    }
    
    .modal-header .close {
        color: white;
        opacity: 1;
    }
    
    /* Messages */
    .success_message, .error_message {
        display: none;
        padding: 12px 15px;
        margin-bottom: 20px;
        border-radius: 6px;
    }
    
    .success_message {
        background-color: #d4edda;
        color: #155724;
        border: 1px solid #c3e6cb;
    }
    
    .error_message {
        background-color: #f8d7da;
        color: #721c24;
        border: 1px solid #f5c6cb;
    }
    
    /* Condition Item */
    .condition-item {
        background: #f8f9fa;
        border-radius: 6px;
        padding: 10px;
        margin-bottom: 10px;
        border-left: 3px solid #2196F3;
    }
    
    .condition-remove {
        color: #dc3545;
        cursor: pointer;
        float: right;
        font-size: 12px;
    }
    
    .condition-remove:hover {
        text-decoration: underline;
    }
    
    .add-condition-btn {
        margin-top: 10px;
    }
    
    .empty-rules {
        text-align: center;
        padding: 40px;
        color: #999;
    }
    
    .small-help {
        font-size: 0.75rem;
        color: #6c757d;
        margin-top: 0.25rem;
    }
    
    .card-header.bg-gradient {
        background: linear-gradient(135deg, #2c3e50 0%, #1a1a2e 100%);
        color: white;
    }
    
    .badge-light {
        background-color: rgba(255,255,255,0.2);
        color: white;
    }
    
    /* Fix for condition inputs */
    .condition-item .form-row {
        margin: 0;
        display: flex;
        flex-wrap: wrap;
    }
    
    .condition-item .form-row > div {
        padding: 0 5px;
    }
    
    .condition-item select,
    .condition-item input {
        width: 100%;
    }
    
    #conditionsContainer {
        max-height: 400px;
        overflow-y: auto;
        padding: 5px;
    }
    
    .modal-body {
        max-height: 70vh;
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
            <h2 class="mb-4">🧠 Conditional Logic Engine (CLE)</h2>
            <p class="mb-3 text-muted">Multi-Protocol Rules Engine supporting MQTT, DDS, and OPC-UA Publishers</p>
            
            <!-- Protocol Tabs -->
            <div class="protocol-tabs">
                <div class="protocol-tab active" data-protocol="all">
                    <i class="fas fa-globe"></i> All Protocols
                </div>
                <div class="protocol-tab" data-protocol="mqtt">
                    <i class="fas fa-share-alt"></i> MQTT
                </div>
                <div class="protocol-tab" data-protocol="dds">
                    <i class="fas fa-project-diagram"></i> DDS
                </div>
                <div class="protocol-tab" data-protocol="opcua">
                    <i class="fas fa-industry"></i> OPC-UA
                </div>
            </div>
            
            <!-- Success/Error Messages -->
            <div id="success_message" class="success_message">
                <p>✅ Rule saved successfully!</p>
            </div>
            <div id="error_message" class="error_message">
                <p>❌ Error saving rule. Please check your inputs.</p>
            </div>
            
            <!-- Available Fields Panel -->
            <div class="card mb-4">
                <div class="card-header bg-gradient">
                    <h5 class="mb-0"><i class="fas fa-database"></i> Available Variables from Publishers</h5>
                </div>
                <div class="card-body">
                    <div class="info-message">
                        <strong>📡 Dynamic Fields:</strong> These fields are automatically detected from incoming messages from MQTT, DDS, and OPC-UA publishers. Click any field to quickly add it to a condition.
                    </div>
                    
                    <!-- MQTT Fields -->
                    <div class="protocol-fields" id="mqtt-fields" style="margin-top: 15px;">
                        <h6><i class="fas fa-share-alt text-info"></i> MQTT Fields</h6>
                        <div id="mqttFieldsContainer"></div>
                    </div>
                    
                    <!-- DDS Fields -->
                    <div class="protocol-fields" id="dds-fields" style="margin-top: 15px;">
                        <h6><i class="fas fa-project-diagram text-purple"></i> DDS Fields</h6>
                        <div id="ddsFieldsContainer"></div>
                    </div>
                    
                    <!-- OPC-UA Fields -->
                    <div class="protocol-fields" id="opcua-fields" style="margin-top: 15px;">
                        <h6><i class="fas fa-industry text-warning"></i> OPC-UA Fields</h6>
                        <div id="opcuaFieldsContainer"></div>
                    </div>
                </div>
            </div>
            
            <!-- Action Buttons -->
            <div class="card mb-4">
                <div class="card-body">
                    <button class="btn btn-sm btn-success" onclick="exportRules()">
                        <i class="fas fa-download"></i> Export Rules
                    </button>
                    <button class="btn btn-sm btn-info" onclick="importRules()">
                        <i class="fas fa-upload"></i> Import Rules
                    </button>
                    <button class="btn btn-sm btn-warning" onclick="resetToDefaultRules()">
                        <i class="fas fa-undo"></i> Reset to Defaults
                    </button>
                </div>
            </div>
            
            <!-- Rules List - Grouped by Relay -->
            <div class="card">
                <div class="card-header bg-gradient">
                    <h5 class="mb-0"><i class="fas fa-list"></i> CLE Rules</h5>
                </div>
                <div class="card-body">
                    <div class="info-message blue">
                        <strong>📌 Structure:</strong><br>
                        • <strong>Relay 1-8</strong> can have multiple Rules<br>
                        • <strong>Each Rule</strong> can have multiple Conditions combined with AND/OR/XOR logic<br>
                        • <strong>Each Condition</strong> can use data from MQTT, DDS, or OPC-UA publishers<br>
                        • All rules run independently when messages arrive from any protocol<br>
                        • <strong>Priority:</strong> Higher priority rules execute first
                    </div>
                    <div id="rulesContainer">
                        <!-- Rules will be populated here grouped by relay -->
                    </div>
                </div>
            </div>
        </div>
    </div>
</div>

<!-- Rule Modal - Hidden by default, will be created dynamically -->
<div id="modalPlaceholder"></div>

<script src="_assets/js/jquery.min.js"></script>
<script src="_assets/js/bootstrap.bundle.min.js"></script>

<script>
    $(document).ready(function() {
        // Load rules on page load
        loadRules();
        renderDetectedFields();
        
        // Protocol filter tabs
        $('.protocol-tab').on('click', function() {
            $('.protocol-tab').removeClass('active');
            $(this).addClass('active');
            currentProtocolFilter = $(this).data('protocol');
            
            // Show/hide protocol sections
            $('.protocol-fields').each(function() {
                if (currentProtocolFilter === 'all' || $(this).attr('id') === currentProtocolFilter + '-fields') {
                    $(this).show();
                } else {
                    $(this).hide();
                }
            });
            
            renderRules();
        });
        
        // Use event delegation for dynamically created buttons
        $(document).on('click', '.add-rule-btn', function(e) {
            e.preventDefault();
            var relay = $(this).data('relay');
            addRuleForRelay(relay);
        });
        
        $(document).on('click', '.edit-rule-btn', function(e) {
            e.preventDefault();
            var ruleId = $(this).data('ruleid');
            editRule(ruleId);
        });
        
        $(document).on('click', '.delete-rule-btn', function(e) {
            e.preventDefault();
            var ruleId = $(this).data('ruleid');
            deleteRule(ruleId);
        });
        
        $(document).on('click', '.toggle-rule-btn', function(e) {
            e.preventDefault();
            var ruleId = $(this).data('ruleid');
            toggleRule(ruleId);
        });
    });
    
    // ==================== Data Structure ====================
    let rules = [];
    let nextRuleId = 6;
    let editingRuleId = null;
    let conditionCounter = 0;
    let currentProtocolFilter = 'all';
    
    // Protocol-specific fields
    let mqttFields = ['temperature', 'humidity', 'pressure', 'motor_status', 'alarm', 'motion_detected', 'fan_speed'];
    let ddsFields = ['dds_temperature', 'dds_pressure', 'dds_vibration', 'dds_current', 'dds_voltage', 'dds_power', 'dds_speed'];
    let opcuaFields = ['opcua_temp', 'opcua_pressure', 'opcua_flow_rate', 'opcua_valve_position', 'opcua_motor_rpm', 'opcua_energy_consumption', 'opcua_status'];
    
    const operators = [
        { value: '>', label: 'Greater than (>)' },
        { value: '>=', label: 'Greater or equal (>=)' },
        { value: '<', label: 'Less than (<)' },
        { value: '<=', label: 'Less or equal (<=)' },
        { value: '==', label: 'Equals (==)' },
        { value: '!=', label: 'Not equals (!=)' },
        { value: 'contains', label: 'Contains (string)' },
        { value: 'changed', label: 'Changed since last message' }
    ];
    
    // Default rules with protocol support
    const defaultRules = [
        { id: "rule_1", name: "Turn ON when high temperature", enabled: true, priority: 10, target_relay: 1, source_protocol: "mqtt", conditions: [{ field: "temperature", op: ">", value: 35, protocol: "mqtt" }], logic: "AND", action: "set_on", created_at: "2024-01-15 10:30:00", last_triggered_at: null },
        { id: "rule_2", name: "Turn OFF when low temperature", enabled: true, priority: 8, target_relay: 1, source_protocol: "mqtt", conditions: [{ field: "temperature", op: "<", value: 20, protocol: "mqtt" }], logic: "AND", action: "set_off", created_at: "2024-01-15 10:35:00", last_triggered_at: null },
        { id: "rule_3", name: "Toggle when motion detected", enabled: true, priority: 9, target_relay: 1, source_protocol: "mqtt", conditions: [{ field: "motion_detected", op: "==", value: 1, protocol: "mqtt" }], logic: "AND", action: "toggle", created_at: "2024-01-15 10:40:00", last_triggered_at: "2024-01-15 15:20:00" },
        { id: "rule_4", name: "DDS: High vibration alert", enabled: true, priority: 7, target_relay: 2, source_protocol: "dds", conditions: [{ field: "dds_vibration", op: ">", value: 5.0, protocol: "dds" }], logic: "AND", action: "set_on", created_at: "2024-01-15 10:45:00", last_triggered_at: null },
        { id: "rule_5", name: "OPC-UA: High pressure shutdown", enabled: true, priority: 10, target_relay: 3, source_protocol: "opcua", conditions: [{ field: "opcua_pressure", op: ">", value: 800, protocol: "opcua" }], logic: "AND", action: "set_off", created_at: "2024-01-15 10:50:00", last_triggered_at: null }
    ];
    
    function loadRules() {
        const saved = localStorage.getItem('cle_rules');
        rules = saved ? JSON.parse(saved) : JSON.parse(JSON.stringify(defaultRules));
        renderRules();
    }
    
    function renderRules() {
        const container = document.getElementById('rulesContainer');
        if (!container) return;
        
        let filteredRules = rules;
        
        if (currentProtocolFilter !== 'all') {
            filteredRules = rules.filter(r => r.source_protocol === currentProtocolFilter);
        }
        
        if (filteredRules.length === 0) {
            container.innerHTML = `<div class="empty-rules"><i class="fas fa-cogs fa-3x mb-3"></i><p>No rules defined for ${currentProtocolFilter === 'all' ? 'any protocol' : currentProtocolFilter.toUpperCase()}.</p><button class="btn btn-primary add-rule-btn" data-relay="1">Create First Rule</button></div>`;
            return;
        }
        
        let html = '';
        for (let relay = 1; relay <= 8; relay++) {
            const relayRules = filteredRules.filter(r => r.target_relay == relay).sort((a, b) => b.priority - a.priority);
            if (relayRules.length === 0 && currentProtocolFilter !== 'all') continue;
            
            html += `
                <div class="relay-group">
                    <div class="relay-header">
                        <div class="relay-title"><i class="fas fa-plug"></i> Relay ${relay} <span class="badge badge-light ml-2">${relayRules.length} rule(s)</span></div>
                        <button class="btn btn-sm btn-primary add-rule-btn" data-relay="${relay}"><i class="fas fa-plus"></i> Add Rule</button>
                    </div>
                    <div style="padding: 15px;">
            `;
            if (relayRules.length === 0) {
                html += `<div class="text-center text-muted py-3">No rules configured for this relay. Click "Add Rule" to create one.</div>`;
            } else {
                relayRules.forEach(rule => {
                    const conditionsHtml = rule.conditions.map(c => `<span class="condition-badge">${escapeHtml(c.protocol)}:${escapeHtml(c.field)} ${escapeHtml(c.op)} ${escapeHtml(String(c.value))}</span>`).join(' ');
                    const logicText = rule.logic === 'AND' ? 'ALL conditions' : (rule.logic === 'OR' ? 'ANY condition' : 'Exactly ONE condition');
                    const protocolClass = rule.source_protocol === 'mqtt' ? 'mqtt' : (rule.source_protocol === 'dds' ? 'dds' : 'opcua');
                    const protocolIcon = rule.source_protocol === 'mqtt' ? 'fa-share-alt' : (rule.source_protocol === 'dds' ? 'fa-project-diagram' : 'fa-industry');
                    const protocolName = rule.source_protocol === 'mqtt' ? 'MQTT' : (rule.source_protocol === 'dds' ? 'DDS' : 'OPC-UA');
                    
                    html += `
                        <div class="rule-card ${rule.enabled ? 'enabled' : 'disabled'} ${protocolClass}">
                            <div class="rule-header">
                                <div class="rule-name">
                                    <strong><i class="fas fa-gavel"></i> ${escapeHtml(rule.name)}</strong>
                                    <span class="protocol-badge ${protocolClass}"><i class="fas ${protocolIcon}"></i> ${protocolName}</span>
                                    <span class="status-badge ${rule.enabled ? 'status-enabled' : 'status-disabled'} ml-2">${rule.enabled ? 'Active' : 'Disabled'}</span>
                                    <span class="badge badge-secondary ml-1">Priority: ${rule.priority}</span>
                                </div>
                                <div>
                                    <button class="btn btn-sm btn-info toggle-rule-btn" data-ruleid="${rule.id}" title="${rule.enabled ? 'Disable' : 'Enable'}"><i class="fas ${rule.enabled ? 'fa-pause' : 'fa-play'}"></i></button>
                                    <button class="btn btn-sm btn-warning edit-rule-btn" data-ruleid="${rule.id}" title="Edit"><i class="fas fa-edit"></i></button>
                                    <button class="btn btn-sm btn-danger delete-rule-btn" data-ruleid="${rule.id}" title="Delete"><i class="fas fa-trash"></i></button>
                                </div>
                            </div>
                            <div class="rule-conditions"><strong>📥 IF (${rule.logic} - ${logicText} must be true):</strong><br>${conditionsHtml || '<em>No conditions</em>'}</div>
                            <div><span class="rule-action"><strong>🎯 THEN:</strong> → ${getActionText(rule.action)}</span></div>
                            <div class="small text-muted mt-2"><i class="far fa-calendar-alt"></i> Created: ${rule.created_at} | <i class="fas fa-bolt"></i> Last triggered: ${rule.last_triggered_at || 'Never'}</div>
                        </div>
                    `;
                });
            }
            html += `</div></div>`;
        }
        container.innerHTML = html;
    }
    
    function renderDetectedFields() {
        // MQTT Fields
        const mqttContainer = document.getElementById('mqttFieldsContainer');
        if (mqttContainer) {
            mqttContainer.innerHTML = mqttFields.map(f => `<span class="field-badge mqtt-field" onclick="quickAddField('${escapeHtml(f)}', 'mqtt')">📡 ${escapeHtml(f)}</span>`).join('');
        }
        
        // DDS Fields
        const ddsContainer = document.getElementById('ddsFieldsContainer');
        if (ddsContainer) {
            ddsContainer.innerHTML = ddsFields.map(f => `<span class="field-badge dds-field" onclick="quickAddField('${escapeHtml(f)}', 'dds')">🟣 ${escapeHtml(f)}</span>`).join('');
        }
        
        // OPC-UA Fields
        const opcuaContainer = document.getElementById('opcuaFieldsContainer');
        if (opcuaContainer) {
            opcuaContainer.innerHTML = opcuaFields.map(f => `<span class="field-badge opcua-field" onclick="quickAddField('${escapeHtml(f)}', 'opcua')">⚙️ ${escapeHtml(f)}</span>`).join('');
        }
    }
    
    function quickAddField(fieldName, protocol) { 
        addCondition(fieldName, '>', '', protocol); 
    }
    
    function addCondition(field = 'temperature', operator = '>', value = '', protocol = 'mqtt') {
        const container = document.getElementById('conditionsContainer');
        const id = 'condition_' + Date.now() + '_' + conditionCounter++;
        
        let fieldOptions = '';
        if (protocol === 'mqtt') {
            fieldOptions = mqttFields.map(f => `<option value="${f}" ${f === field ? 'selected' : ''}>${escapeHtml(f)}</option>`).join('');
        } else if (protocol === 'dds') {
            fieldOptions = ddsFields.map(f => `<option value="${f}" ${f === field ? 'selected' : ''}>${escapeHtml(f)}</option>`).join('');
        } else {
            fieldOptions = opcuaFields.map(f => `<option value="${f}" ${f === field ? 'selected' : ''}>${escapeHtml(f)}</option>`).join('');
        }
        
        const operatorOptions = operators.map(op => `<option value="${op.value}" ${op.value === operator ? 'selected' : ''}>${op.label}</option>`).join('');
        
        const conditionHtml = `
            <div id="${id}" class="condition-item">
                <span class="condition-remove" onclick="removeCondition('${id}')"><i class="fas fa-trash"></i> Remove</span>
                <div class="form-row">
                    <div class="col-md-3" style="margin-bottom: 8px;">
                        <select class="form-control condition-protocol" onchange="updateFieldOptions(this)">
                            <option value="mqtt" ${protocol === 'mqtt' ? 'selected' : ''}>MQTT</option>
                            <option value="dds" ${protocol === 'dds' ? 'selected' : ''}>DDS</option>
                            <option value="opcua" ${protocol === 'opcua' ? 'selected' : ''}>OPC-UA</option>
                        </select>
                    </div>
                    <div class="col-md-4" style="margin-bottom: 8px;">
                        <select class="form-control condition-field">${fieldOptions}</select>
                    </div>
                    <div class="col-md-3" style="margin-bottom: 8px;">
                        <select class="form-control condition-operator">${operatorOptions}</select>
                    </div>
                    <div class="col-md-2" style="margin-bottom: 8px;">
                        <input type="text" class="form-control condition-value" placeholder="Value" value="${escapeHtml(String(value))}">
                    </div>
                </div>
            </div>
        `;
        
        container.insertAdjacentHTML('beforeend', conditionHtml);
    }
    
    function updateFieldOptions(selectElement) {
        const conditionItem = selectElement.closest('.condition-item');
        const protocol = selectElement.value;
        const fieldSelect = conditionItem.querySelector('.condition-field');
        
        let options = '';
        if (protocol === 'mqtt') {
            options = mqttFields.map(f => `<option value="${f}">${escapeHtml(f)}</option>`).join('');
        } else if (protocol === 'dds') {
            options = ddsFields.map(f => `<option value="${f}">${escapeHtml(f)}</option>`).join('');
        } else {
            options = opcuaFields.map(f => `<option value="${f}">${escapeHtml(f)}</option>`).join('');
        }
        
        fieldSelect.innerHTML = options;
    }
    
    function removeCondition(id) { 
        const element = document.getElementById(id);
        if (element) {
            element.remove();
        }
    }
    
    function getConditions() {
        const conditions = [];
        document.querySelectorAll('.condition-item').forEach(item => {
            const protocol = item.querySelector('.condition-protocol').value;
            const field = item.querySelector('.condition-field').value;
            const op = item.querySelector('.condition-operator').value;
            const val = item.querySelector('.condition-value').value;
            if (field && op && val) {
                conditions.push({ protocol, field, op, value: parseValue(val) });
            }
        });
        return conditions;
    }
    
    function parseValue(v) {
        if (v.toLowerCase() === 'true') return true;
        if (v.toLowerCase() === 'false') return false;
        if (!isNaN(parseFloat(v)) && isFinite(v)) return parseFloat(v);
        return v;
    }
    
    // Function to create modal dynamically
    function createModal(relay, isEdit, ruleData = null) {
        // Remove existing modal if any
        $('#ruleModal').remove();
        $('.modal-backdrop').remove();
        $('body').removeClass('modal-open');
        
        // Build modal HTML
        var modalHtml = `
        <div class="modal fade" id="ruleModal" tabindex="-1" role="dialog" aria-labelledby="ruleModalLabel" aria-hidden="true">
            <div class="modal-dialog modal-lg" role="document">
                <div class="modal-content">
                    <div class="modal-header">
                        <h5 class="modal-title" id="ruleModalLabel">${isEdit ? 'Edit Rule for Relay ' + relay : 'Add Rule for Relay ' + relay}</h5>
                        <button type="button" class="close" data-dismiss="modal" aria-label="Close">
                            <span aria-hidden="true">&times;</span>
                        </button>
                    </div>
                    <div class="modal-body">
                        <form id="ruleForm">
                            <input type="hidden" id="rule_id" value="${isEdit && ruleData ? ruleData.id : ''}">
                            <input type="hidden" id="target_relay" value="${relay}">
                            
                            <div class="form-group">
                                <label>Rule Name:</label>
                                <input type="text" class="form-control" id="rule_name" required placeholder="e.g., Turn ON when high temperature" value="${isEdit && ruleData ? escapeHtml(ruleData.name) : ''}">
                                <div class="small-help">Give your rule a descriptive name</div>
                            </div>
                            
                            <div class="form-group">
                                <label>Source Protocol:</label>
                                <select class="form-control" id="source_protocol">
                                    <option value="mqtt" ${isEdit && ruleData && ruleData.source_protocol === 'mqtt' ? 'selected' : ''}>MQTT Publisher</option>
                                    <option value="dds" ${isEdit && ruleData && ruleData.source_protocol === 'dds' ? 'selected' : ''}>DDS Publisher</option>
                                    <option value="opcua" ${isEdit && ruleData && ruleData.source_protocol === 'opcua' ? 'selected' : ''}>OPC-UA Publisher</option>
                                    <option value="any" ${isEdit && ruleData && ruleData.source_protocol === 'any' ? 'selected' : ''}>Any Protocol</option>
                                </select>
                                <div class="small-help">Which protocol's messages should trigger this rule?</div>
                            </div>
                            
                            <div class="form-group">
                                <label>Priority (higher = runs first):</label>
                                <input type="number" class="form-control" id="rule_priority" value="${isEdit && ruleData ? ruleData.priority : '1'}" min="1" max="100">
                                <div class="small-help">Rules with higher priority execute before lower priority rules</div>
                            </div>
                            
                            <hr>
                            
                            <h6><i class="fas fa-filter"></i> Conditions (IF)</h6>
                            <div class="info-message" style="margin-bottom: 10px; font-size: 12px;">
                                Add multiple conditions. All conditions are combined using the logic operator below.
                            </div>
                            
                            <div id="conditionsContainer">
                                <!-- Dynamic conditions will be added here -->
                            </div>
                            
                            <button type="button" class="btn btn-sm btn-info add-condition-btn" onclick="addCondition()">
                                <i class="fas fa-plus"></i> Add Condition
                            </button>
                            
                            <div class="form-group mt-3">
                                <label>Logic Operator:</label>
                                <select class="form-control" id="logic_operator">
                                    <option value="AND" ${isEdit && ruleData && ruleData.logic === 'AND' ? 'selected' : ''}>AND - All conditions must be true</option>
                                    <option value="OR" ${isEdit && ruleData && ruleData.logic === 'OR' ? 'selected' : ''}>OR - Any condition can be true</option>
                                    <option value="XOR" ${isEdit && ruleData && ruleData.logic === 'XOR' ? 'selected' : ''}>XOR - Exactly one condition must be true</option>
                                </select>
                                <div class="small-help">How multiple conditions should be evaluated together</div>
                            </div>
                            
                            <hr>
                            
                            <h6><i class="fas fa-bolt"></i> Action (THEN)</h6>
                            
                            <div class="form-group">
                                <label>Operation:</label>
                                <select class="form-control" id="action_operation">
                                    <option value="set_on" ${isEdit && ruleData && ruleData.action === 'set_on' ? 'selected' : ''}>Turn ON</option>
                                    <option value="set_off" ${isEdit && ruleData && ruleData.action === 'set_off' ? 'selected' : ''}>Turn OFF</option>
                                    <option value="toggle" ${isEdit && ruleData && ruleData.action === 'toggle' ? 'selected' : ''}>Toggle</option>
                                    <option value="pulse" ${isEdit && ruleData && ruleData.action === 'pulse' ? 'selected' : ''}>Pulse (1 second)</option>
                                </select>
                                <div class="small-help">What action to perform when conditions are met</div>
                            </div>
                        </form>
                    </div>
                    <div class="modal-footer">
                        <button type="button" class="btn btn-secondary" data-dismiss="modal">Cancel</button>
                        <button type="button" class="btn btn-primary" onclick="saveRuleFromModal()">Save Rule</button>
                    </div>
                </div>
            </div>
        </div>`;
        
        // Append modal to placeholder
        $('#modalPlaceholder').html(modalHtml);
        
        // Reset condition counter and add conditions
        conditionCounter = 0;
        $('#conditionsContainer').empty();
        
        if (isEdit && ruleData && ruleData.conditions.length > 0) {
            ruleData.conditions.forEach(c => {
                addCondition(c.field, c.op, String(c.value), c.protocol);
            });
        } else {
            addCondition('temperature', '>', '30', 'mqtt');
        }
        
        // Store editing state
        editingRuleId = isEdit && ruleData ? ruleData.id : null;
        
        // Show modal
        $('#ruleModal').modal('show');
        
        // Clean up when modal is hidden
        $('#ruleModal').on('hidden.bs.modal', function() {
            $('#ruleModal').remove();
            $('.modal-backdrop').remove();
            $('body').removeClass('modal-open');
        });
    }
    
    function addRuleForRelay(relay) {
        createModal(relay, false);
    }
    
    function editRule(id) {
        const rule = rules.find(r => r.id === id);
        if (rule) {
            createModal(rule.target_relay, true, rule);
        }
    }
    
    function saveRuleFromModal() {
        const ruleId = document.getElementById('rule_id').value;
        const targetRelay = parseInt(document.getElementById('target_relay').value);
        const conditions = getConditions();
        const ruleName = document.getElementById('rule_name').value;
        
        if (!ruleName) {
            showErrorMessage('Please enter a rule name');
            return;
        }
        
        if (conditions.length === 0) { 
            showErrorMessage('Please add at least one condition'); 
            return; 
        }
        
        const ruleData = {
            name: ruleName,
            enabled: true,
            priority: parseInt(document.getElementById('rule_priority').value) || 1,
            target_relay: targetRelay,
            source_protocol: document.getElementById('source_protocol').value,
            conditions: conditions,
            logic: document.getElementById('logic_operator').value,
            action: document.getElementById('action_operation').value,
            created_at: new Date().toISOString().slice(0, 19).replace('T', ' '),
            last_triggered_at: null
        };
        
        if (ruleId) {
            const idx = rules.findIndex(r => r.id === ruleId);
            if (idx !== -1) {
                rules[idx] = { ...rules[idx], ...ruleData, id: ruleId };
            }
            showSuccessMessage('Rule updated successfully!');
        } else {
            ruleData.id = 'rule_' + (nextRuleId++);
            rules.push(ruleData);
            showSuccessMessage('Rule created successfully!');
        }
        
        localStorage.setItem('cle_rules', JSON.stringify(rules));
        
        // Hide modal and clean up
        $('#ruleModal').modal('hide');
        setTimeout(function() {
            $('#ruleModal').remove();
            $('.modal-backdrop').remove();
            $('body').removeClass('modal-open');
        }, 200);
        
        renderRules();
    }
    
    function deleteRule(id) { 
        if (confirm('Are you sure you want to delete this rule?')) { 
            rules = rules.filter(r => r.id !== id); 
            localStorage.setItem('cle_rules', JSON.stringify(rules)); 
            renderRules(); 
            showSuccessMessage('Rule deleted successfully!'); 
        } 
    }
    
    function toggleRule(id) { 
        const r = rules.find(r => r.id === id); 
        if (r) { 
            r.enabled = !r.enabled; 
            localStorage.setItem('cle_rules', JSON.stringify(rules)); 
            renderRules(); 
            showSuccessMessage(`${r.enabled ? 'Enabled' : 'Disabled'}: ${r.name}`); 
        } 
    }
    
    function exportRules() { 
        const a = document.createElement('a'); 
        a.href = URL.createObjectURL(new Blob([JSON.stringify(rules, null, 2)], { type: 'application/json' })); 
        a.download = `cle_rules_${new Date().toISOString().slice(0,19)}.json`; 
        a.click(); 
        URL.revokeObjectURL(a.href); 
        showSuccessMessage('Rules exported successfully!'); 
    }
    
    function importRules() { 
        const i = document.createElement('input'); 
        i.type = 'file'; 
        i.accept = 'application/json'; 
        i.onchange = e => { 
            const f = e.target.files[0]; 
            if (!f) return;
            const r = new FileReader(); 
            r.onload = ev => { 
                try {
                    rules = JSON.parse(ev.target.result); 
                    localStorage.setItem('cle_rules', JSON.stringify(rules)); 
                    renderRules(); 
                    showSuccessMessage('Rules imported successfully!');
                } catch(err) {
                    showErrorMessage('Invalid JSON file');
                }
            }; 
            r.readAsText(f); 
        }; 
        i.click(); 
    }
    
    function resetToDefaultRules() { 
        if (confirm('Reset to default rules? This will overwrite all current rules.')) { 
            rules = JSON.parse(JSON.stringify(defaultRules)); 
            localStorage.setItem('cle_rules', JSON.stringify(rules)); 
            renderRules(); 
            showSuccessMessage('Reset to default rules!'); 
        } 
    }
    
    function getActionText(op) { 
        const actions = { 
            set_on: 'Turn ON', 
            set_off: 'Turn OFF', 
            toggle: 'Toggle', 
            pulse: 'Pulse (1s)' 
        };
        return actions[op] || op; 
    }
    
    function escapeHtml(s) { 
        return String(s).replace(/[&<>]/g, m => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;' }[m])); 
    }
    
    function showSuccessMessage(m) { 
        const d = document.getElementById('success_message'); 
        d.querySelector('p').innerHTML = '✅ ' + m; 
        d.style.display = 'block'; 
        setTimeout(() => d.style.display = 'none', 3000); 
    }
    
    function showErrorMessage(m) { 
        const d = document.getElementById('error_message'); 
        d.querySelector('p').innerHTML = '❌ ' + m; 
        d.style.display = 'block'; 
        setTimeout(() => d.style.display = 'none', 3000); 
    }
</script>

<?php 
require '_assets/includes/foot-include.php'; 
?>