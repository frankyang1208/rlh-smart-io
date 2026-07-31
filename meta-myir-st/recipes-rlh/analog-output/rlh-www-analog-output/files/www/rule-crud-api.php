<?php
require '_assets/includes/db-connection-include.php';

header('Content-Type: application/json');
error_reporting(E_ALL);
ini_set('display_errors', 0);
ini_set('log_errors', 1);

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    http_response_code(500);
    echo json_encode(["success" => false, "error" => "DB connection failed"]);
    exit();
}

// Ensure the table has the new columns (if not already)
$result = mysqli_query($con, "SHOW COLUMNS FROM cle_rules LIKE 'delay_seconds'");
if (mysqli_num_rows($result) == 0) {
    mysqli_query($con, "ALTER TABLE cle_rules ADD COLUMN delay_seconds FLOAT DEFAULT 0 AFTER action_value");
}
$result = mysqli_query($con, "SHOW COLUMNS FROM cle_rules LIKE 'ramp_duration'");
if (mysqli_num_rows($result) == 0) {
    mysqli_query($con, "ALTER TABLE cle_rules ADD COLUMN ramp_duration FLOAT DEFAULT 0 AFTER delay_seconds");
}
$result = mysqli_query($con, "SHOW COLUMNS FROM cle_rules LIKE 'step_value'");
if (mysqli_num_rows($result) == 0) {
    mysqli_query($con, "ALTER TABLE cle_rules ADD COLUMN step_value FLOAT DEFAULT 0 AFTER ramp_duration");
}

$action = $_GET['action'] ?? $_POST['action'] ?? '';
error_log("rule-crud-api action: " . $action);

switch ($action) {
    case 'create_rule':
        createRule($con);
        break;
    case 'update_rule':
        updateRule($con);
        break;
    case 'delete_rule':
        deleteRule($con);
        break;
    case 'toggle_rule':
        toggleRule($con);
        break;
    case 'get_rule':
        getRule($con);
        break;
    case 'create_condition':
        createCondition($con);
        break;
    case 'update_condition':
        updateCondition($con);
        break;
    case 'delete_condition':
        deleteCondition($con);
        break;
    case 'export_rules':
        exportRules($con);
        break;
    case 'import_rules':
        importRules($con);
        break;
    case 'reset_defaults':
        resetToDefaults($con);
        break;
    default:
        echo json_encode(["success" => false, "error" => "Invalid action '$action'"]);
}
mysqli_close($con);

// ---------------------- RULE FUNCTIONS ----------------------

function createRule($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data) {
        echo json_encode(["success" => false, "error" => "Invalid JSON"]);
        return;
    }
    $output_id = (int)$data['output_id'];
    $source_protocol = mysqli_real_escape_string($con, $data['source_protocol']);
    $logic_operator = mysqli_real_escape_string($con, $data['logic_operator']);
    $action = mysqli_real_escape_string($con, $data['action']);
    $action_value = (float)($data['action_value'] ?? 0);
    $delay_seconds = (float)($data['delay_seconds'] ?? 0);
    $ramp_duration = (float)($data['ramp_duration'] ?? 0);
    $step_value = (float)($data['step_value'] ?? 0);
    $priority = (int)($data['priority'] ?? 1);
    $is_enabled = (int)$data['is_enabled'];
    $cooldown = (int)($data['cooldown_seconds'] ?? 0);

    // Check rule limit (max 5 per analog output)
    $cntRes = mysqli_query($con, "SELECT COUNT(*) as c FROM cle_rules WHERE output_id = $output_id");
    if (!$cntRes) {
        echo json_encode(["success" => false, "error" => "Count query failed: " . mysqli_error($con)]);
        return;
    }
    $cnt = mysqli_fetch_assoc($cntRes)['c'];
    if ($cnt >= 5) {
        echo json_encode(["success" => false, "error" => "Max 5 rules per analog output"]);
        return;
    }

    $sql = "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, action_value, 
            delay_seconds, ramp_duration, step_value, priority, is_enabled, cooldown_seconds)
            VALUES ($output_id, '$source_protocol', '$logic_operator', '$action', $action_value, 
            $delay_seconds, $ramp_duration, $step_value, $priority, $is_enabled, $cooldown)";
    error_log("SQL: $sql");
    if (mysqli_query($con, $sql)) {
        echo json_encode(["success" => true, "rule_id" => mysqli_insert_id($con)]);
    } else {
        error_log("MySQL error: " . mysqli_error($con));
        echo json_encode(["success" => false, "error" => "Database error: " . mysqli_error($con)]);
    }
}

function updateRule($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['rule_id'])) {
        echo json_encode(["success" => false, "error" => "Missing rule_id"]);
        return;
    }
    $id = (int)$data['rule_id'];
    $output_id = (int)$data['output_id'];
    $source_protocol = mysqli_real_escape_string($con, $data['source_protocol']);
    $logic_operator = mysqli_real_escape_string($con, $data['logic_operator']);
    $action = mysqli_real_escape_string($con, $data['action']);
    $action_value = (float)($data['action_value'] ?? 0);
    $delay_seconds = (float)($data['delay_seconds'] ?? 0);
    $ramp_duration = (float)($data['ramp_duration'] ?? 0);
    $step_value = (float)($data['step_value'] ?? 0);
    $priority = (int)($data['priority'] ?? 1);
    $is_enabled = (int)$data['is_enabled'];
    $cooldown = (int)($data['cooldown_seconds'] ?? 0);

    $sql = "UPDATE cle_rules SET 
            output_id = $output_id,
            source_protocol='$source_protocol', 
            logic_operator='$logic_operator', 
            action='$action', 
            action_value=$action_value,
            delay_seconds=$delay_seconds,
            ramp_duration=$ramp_duration,
            step_value=$step_value,
            priority=$priority, 
            is_enabled=$is_enabled, 
            cooldown_seconds=$cooldown 
            WHERE id=$id";
    
    error_log("UPDATE SQL: $sql");
    
    if (mysqli_query($con, $sql)) {
        echo json_encode(["success" => true]);
    } else {
        error_log("MySQL error: " . mysqli_error($con));
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

function deleteRule($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['rule_id'])) {
        echo json_encode(["success" => false, "error" => "Missing rule_id"]);
        return;
    }
    $id = (int)$data['rule_id'];
    mysqli_query($con, "DELETE FROM cle_conditions WHERE rule_id = $id");
    if (mysqli_query($con, "DELETE FROM cle_rules WHERE id = $id")) {
        echo json_encode(["success" => true]);
    } else {
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

function toggleRule($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || !isset($data['rule_id'], $data['is_enabled'])) {
        echo json_encode(["success" => false, "error" => "Missing rule_id or is_enabled"]);
        return;
    }
    $id = (int)$data['rule_id'];
    $enabled = (int)$data['is_enabled'];
    if (mysqli_query($con, "UPDATE cle_rules SET is_enabled = $enabled WHERE id = $id")) {
        echo json_encode(["success" => true]);
    } else {
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

function getRule($con) {
    $id = (int)($_GET['rule_id'] ?? 0);
    if (!$id) {
        echo json_encode(["success" => false, "error" => "Missing rule_id"]);
        return;
    }
    $res = mysqli_query($con, "SELECT * FROM cle_rules WHERE id = $id");
    if (!$res || mysqli_num_rows($res) == 0) {
        echo json_encode(["success" => false, "error" => "Rule not found"]);
        return;
    }
    $rule = mysqli_fetch_assoc($res);
    $condRes = mysqli_query($con, "SELECT * FROM cle_conditions WHERE rule_id = $id");
    $conditions = [];
    while ($c = mysqli_fetch_assoc($condRes)) $conditions[] = $c;
    $rule['conditions'] = $conditions;
    echo json_encode(["success" => true, "rule" => $rule]);
}

// ---------------------- CONDITION FUNCTIONS (unchanged) ----------------------

function createCondition($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['rule_id']) || empty($data['field_path']) || !isset($data['value'])) {
        echo json_encode(["success" => false, "error" => "Missing required fields"]);
        return;
    }
    $rule_id = (int)$data['rule_id'];
    $protocol = mysqli_real_escape_string($con, $data['protocol']);
    $field_path = mysqli_real_escape_string($con, $data['field_path']);
    $operator = mysqli_real_escape_string($con, $data['operator']);
    $value = mysqli_real_escape_string($con, $data['value']);
    $data_type = mysqli_real_escape_string($con, $data['data_type'] ?? 'string');
    $sql = "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type)
            VALUES ($rule_id, '$protocol', '$field_path', '$operator', '$value', '$data_type')";
    if (mysqli_query($con, $sql)) {
        echo json_encode(["success" => true, "condition_id" => mysqli_insert_id($con)]);
    } else {
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

function updateCondition($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['condition_id'])) {
        echo json_encode(["success" => false, "error" => "Missing condition_id"]);
        return;
    }
    $id = (int)$data['condition_id'];
    $protocol = mysqli_real_escape_string($con, $data['protocol']);
    $field_path = mysqli_real_escape_string($con, $data['field_path']);
    $operator = mysqli_real_escape_string($con, $data['operator']);
    $value = mysqli_real_escape_string($con, $data['value']);
    $data_type = mysqli_real_escape_string($con, $data['data_type'] ?? 'string');
    $sql = "UPDATE cle_conditions SET protocol='$protocol', field_path='$field_path', operator='$operator', value='$value', data_type='$data_type' WHERE id=$id";
    if (mysqli_query($con, $sql)) {
        echo json_encode(["success" => true]);
    } else {
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

function deleteCondition($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['condition_id'])) {
        echo json_encode(["success" => false, "error" => "Missing condition_id"]);
        return;
    }
    $id = (int)$data['condition_id'];
    if (mysqli_query($con, "DELETE FROM cle_conditions WHERE id = $id")) {
        echo json_encode(["success" => true]);
    } else {
        echo json_encode(["success" => false, "error" => mysqli_error($con)]);
    }
}

// ---------------------- IMPORT/EXPORT/RESET ----------------------

function exportRules($con) {
    $rules = [];
    $res = mysqli_query($con, "SELECT * FROM cle_rules ORDER BY output_id, priority DESC");
    while ($rule = mysqli_fetch_assoc($res)) {
        $id = $rule['id'];
        $conds = mysqli_query($con, "SELECT * FROM cle_conditions WHERE rule_id = $id");
        $rule['conditions'] = [];
        while ($c = mysqli_fetch_assoc($conds)) $rule['conditions'][] = $c;
        $rules[] = $rule;
    }
    echo json_encode(["success" => true, "rules" => $rules]);
}

function importRules($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || !isset($data['rules'])) {
        echo json_encode(["success" => false, "error" => "Missing rules data"]);
        return;
    }
    mysqli_begin_transaction($con);
    try {
        mysqli_query($con, "DELETE FROM cle_conditions");
        mysqli_query($con, "DELETE FROM cle_rules");
        foreach ($data['rules'] as $rule) {
            $action = mysqli_real_escape_string($con, $rule['action']);
            $sql = "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, action_value,
                    delay_seconds, ramp_duration, step_value, priority, is_enabled, cooldown_seconds)
                    VALUES ({$rule['output_id']}, '{$rule['source_protocol']}', '{$rule['logic_operator']}', '$action', 
                    {$rule['action_value']}, {$rule['delay_seconds']}, {$rule['ramp_duration']}, {$rule['step_value']},
                    {$rule['priority']}, {$rule['is_enabled']}, {$rule['cooldown_seconds']})";
            if (!mysqli_query($con, $sql)) throw new Exception(mysqli_error($con));
            $new_id = mysqli_insert_id($con);
            if (isset($rule['conditions'])) {
                foreach ($rule['conditions'] as $cond) {
                    $sql2 = "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type)
                             VALUES ($new_id, '{$cond['protocol']}', '{$cond['field_path']}', '{$cond['operator']}', '{$cond['value']}', '{$cond['data_type']}')";
                    if (!mysqli_query($con, $sql2)) throw new Exception(mysqli_error($con));
                }
            }
        }
        mysqli_commit($con);
        echo json_encode(["success" => true]);
    } catch (Exception $e) {
        mysqli_rollback($con);
        echo json_encode(["success" => false, "error" => $e->getMessage()]);
    }
}

function resetToDefaults($con) {
    // Default rules demonstrating all action types
    $defaultRules = [
        // Example 1: Set Value immediately
        [
            'output_id' => 1,
            'source_protocol' => 'mqtt',
            'logic_operator' => 'AND',
            'action' => 'set_value',
            'action_value' => 5.0,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'mqtt', 'field_path' => 'temperature', 'operator' => '>', 'value' => '30', 'data_type' => 'number']
            ]
        ],
        // Example 2: Set with delay
        [
            'output_id' => 1,
            'source_protocol' => 'mqtt',
            'logic_operator' => 'AND',
            'action' => 'set_with_delay',
            'action_value' => 10.0,
            'delay_seconds' => 5.0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'priority' => 2,
            'is_enabled' => 0,  // disabled by default
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'mqtt', 'field_path' => 'humidity', 'operator' => '>', 'value' => '80', 'data_type' => 'number']
            ]
        ],
        // Example 3: Ramp to value
        [
            'output_id' => 2,
            'source_protocol' => 'opcua',
            'logic_operator' => 'AND',
            'action' => 'ramp',
            'action_value' => 8.0,
            'delay_seconds' => 0,
            'ramp_duration' => 3.0,
            'step_value' => 0,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'opcua', 'field_path' => 'pressure', 'operator' => '>', 'value' => '12', 'data_type' => 'number']
            ]
        ],
        // Example 4: Increment
        [
            'output_id' => 3,
            'source_protocol' => 'rest-api',
            'logic_operator' => 'AND',
            'action' => 'increment',
            'action_value' => 0.5,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 2,
            'conditions' => [
                ['protocol' => 'rest-api', 'field_path' => 'status', 'operator' => '==', 'value' => 'increase', 'data_type' => 'string']
            ]
        ],
        // Example 5: Decrement
        [
            'output_id' => 4,
            'source_protocol' => 'dds',
            'logic_operator' => 'AND',
            'action' => 'decrement',
            'action_value' => 0.3,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 2,
            'conditions' => [
                ['protocol' => 'dds', 'field_path' => 'command', 'operator' => '==', 'value' => 'decrease', 'data_type' => 'string']
            ]
        ]
    ];

    mysqli_begin_transaction($con);
    try {
        mysqli_query($con, "DELETE FROM cle_incoming_messages");
        mysqli_query($con, "DELETE FROM cle_conditions");
        mysqli_query($con, "DELETE FROM cle_rules");
        foreach ($defaultRules as $rule) {
            $sql = "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, action_value,
                    delay_seconds, ramp_duration, step_value, priority, is_enabled, cooldown_seconds)
                    VALUES ({$rule['output_id']}, '{$rule['source_protocol']}', '{$rule['logic_operator']}', '{$rule['action']}', 
                    {$rule['action_value']}, {$rule['delay_seconds']}, {$rule['ramp_duration']}, {$rule['step_value']},
                    {$rule['priority']}, {$rule['is_enabled']}, {$rule['cooldown_seconds']})";
            if (!mysqli_query($con, $sql)) throw new Exception(mysqli_error($con));
            $new_id = mysqli_insert_id($con);
            foreach ($rule['conditions'] as $cond) {
                $sql2 = "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type)
                         VALUES ($new_id, '{$cond['protocol']}', '{$cond['field_path']}', '{$cond['operator']}', '{$cond['value']}', '{$cond['data_type']}')";
                if (!mysqli_query($con, $sql2)) throw new Exception(mysqli_error($con));
            }
        }
        mysqli_commit($con);
        echo json_encode(["success" => true]);
    } catch (Exception $e) {
        mysqli_rollback($con);
        echo json_encode(["success" => false, "error" => $e->getMessage()]);
    }
}
?>