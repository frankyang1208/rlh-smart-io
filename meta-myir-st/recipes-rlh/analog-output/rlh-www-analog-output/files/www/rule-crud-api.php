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

// Ensure the table has all new columns (if not already)
$newColumns = [
    'delay_seconds' => 'FLOAT DEFAULT 0 AFTER action_value',
    'ramp_duration' => 'FLOAT DEFAULT 0 AFTER delay_seconds',
    'step_value' => 'FLOAT DEFAULT 0 AFTER ramp_duration',
    'min_value' => 'FLOAT DEFAULT NULL AFTER step_value',
    'max_value' => 'FLOAT DEFAULT NULL AFTER min_value',
    'formula' => 'TEXT DEFAULT NULL AFTER max_value',
    'cron_schedule' => 'VARCHAR(100) DEFAULT NULL AFTER formula',
    'timezone' => 'VARCHAR(50) DEFAULT "UTC" AFTER cron_schedule',
    'scheduled_values' => 'JSON DEFAULT NULL AFTER timezone',
    'scale_input_min' => 'FLOAT DEFAULT NULL AFTER scheduled_values',
    'scale_input_max' => 'FLOAT DEFAULT NULL AFTER scale_input_min',
    'scale_output_min' => 'FLOAT DEFAULT NULL AFTER scale_input_max',
    'scale_output_max' => 'FLOAT DEFAULT NULL AFTER scale_output_min'
];

foreach ($newColumns as $column => $definition) {
    $result = mysqli_query($con, "SHOW COLUMNS FROM cle_rules LIKE '$column'");
    if (mysqli_num_rows($result) == 0) {
        mysqli_query($con, "ALTER TABLE cle_rules ADD COLUMN $column $definition");
    }
}

// Also update the action enum to include new actions
$result = mysqli_query($con, "SHOW COLUMNS FROM cle_rules LIKE 'action'");
if ($row = mysqli_fetch_assoc($result)) {
    $enumValues = $row['Type'];
    // Check if new actions are already in enum
    $needsUpdate = true;
    $newActions = ['clamp', 'calculate', 'schedule', 'scale'];
    foreach ($newActions as $action) {
        if (strpos($enumValues, "'$action'") !== false) {
            $needsUpdate = false;
            break;
        }
    }
    if ($needsUpdate) {
        $sql = "ALTER TABLE cle_rules MODIFY COLUMN action ENUM(
            'set_value',
            'set_with_delay',
            'ramp',
            'increment',
            'decrement',
            'clamp',
            'calculate',
            'schedule',
            'scale'
        ) NOT NULL DEFAULT 'set_value'";
        mysqli_query($con, $sql);
    }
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
    
    // Basic fields
    $output_id = (int)$data['output_id'];
    $source_protocol = mysqli_real_escape_string($con, $data['source_protocol']);
    $logic_operator = mysqli_real_escape_string($con, $data['logic_operator']);
    $action = mysqli_real_escape_string($con, $data['action']);
    $action_value = (float)($data['action_value'] ?? 0);
    $priority = (int)($data['priority'] ?? 1);
    $is_enabled = (int)$data['is_enabled'];
    $cooldown = (int)($data['cooldown_seconds'] ?? 0);
    
    // New action parameters
    $delay_seconds = (float)($data['delay_seconds'] ?? 0);
    $ramp_duration = (float)($data['ramp_duration'] ?? 0);
    $step_value = (float)($data['step_value'] ?? 0);
    
    // Clamp parameters
    $min_value = isset($data['min_value']) && $data['min_value'] !== '' && $data['min_value'] !== null 
        ? (float)$data['min_value'] 
        : 'NULL';
    $max_value = isset($data['max_value']) && $data['max_value'] !== '' && $data['max_value'] !== null 
        ? (float)$data['max_value'] 
        : 'NULL';
    
    // Calculate formula
    $formula = isset($data['formula']) && !empty($data['formula']) 
        ? "'" . mysqli_real_escape_string($con, $data['formula']) . "'" 
        : 'NULL';
    
    // Schedule parameters
    $cron_schedule = isset($data['cron_schedule']) && !empty($data['cron_schedule']) 
        ? "'" . mysqli_real_escape_string($con, $data['cron_schedule']) . "'" 
        : 'NULL';
    $timezone = isset($data['timezone']) && !empty($data['timezone']) 
        ? "'" . mysqli_real_escape_string($con, $data['timezone']) . "'" 
        : "'UTC'";
    $scheduled_values = isset($data['scheduled_values']) && !empty($data['scheduled_values']) 
        ? "'" . mysqli_real_escape_string($con, $data['scheduled_values']) . "'" 
        : 'NULL';
    
    // Scale parameters
    $scale_input_min = isset($data['scale_input_min']) && $data['scale_input_min'] !== '' && $data['scale_input_min'] !== null 
        ? (float)$data['scale_input_min'] 
        : 'NULL';
    $scale_input_max = isset($data['scale_input_max']) && $data['scale_input_max'] !== '' && $data['scale_input_max'] !== null 
        ? (float)$data['scale_input_max'] 
        : 'NULL';
    $scale_output_min = isset($data['scale_output_min']) && $data['scale_output_min'] !== '' && $data['scale_output_min'] !== null 
        ? (float)$data['scale_output_min'] 
        : 'NULL';
    $scale_output_max = isset($data['scale_output_max']) && $data['scale_output_max'] !== '' && $data['scale_output_max'] !== null 
        ? (float)$data['scale_output_max'] 
        : 'NULL';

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

    $sql = "INSERT INTO cle_rules (
        output_id, source_protocol, logic_operator, action, action_value, 
        delay_seconds, ramp_duration, step_value,
        min_value, max_value, formula, cron_schedule, timezone, scheduled_values,
        scale_input_min, scale_input_max, scale_output_min, scale_output_max,
        priority, is_enabled, cooldown_seconds
    ) VALUES (
        $output_id, '$source_protocol', '$logic_operator', '$action', $action_value,
        $delay_seconds, $ramp_duration, $step_value,
        $min_value, $max_value, $formula, $cron_schedule, $timezone, $scheduled_values,
        $scale_input_min, $scale_input_max, $scale_output_min, $scale_output_max,
        $priority, $is_enabled, $cooldown
    )";
    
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
    $priority = (int)($data['priority'] ?? 1);
    $is_enabled = (int)$data['is_enabled'];
    $cooldown = (int)($data['cooldown_seconds'] ?? 0);
    
    // New action parameters
    $delay_seconds = (float)($data['delay_seconds'] ?? 0);
    $ramp_duration = (float)($data['ramp_duration'] ?? 0);
    $step_value = (float)($data['step_value'] ?? 0);
    
    // Clamp parameters
    $min_value = isset($data['min_value']) && $data['min_value'] !== '' && $data['min_value'] !== null 
        ? (float)$data['min_value'] 
        : 'NULL';
    $max_value = isset($data['max_value']) && $data['max_value'] !== '' && $data['max_value'] !== null 
        ? (float)$data['max_value'] 
        : 'NULL';
    
    // Calculate formula
    $formula = isset($data['formula']) && !empty($data['formula']) 
        ? "'" . mysqli_real_escape_string($con, $data['formula']) . "'" 
        : 'NULL';
    
    // Schedule parameters
    $cron_schedule = isset($data['cron_schedule']) && !empty($data['cron_schedule']) 
        ? "'" . mysqli_real_escape_string($con, $data['cron_schedule']) . "'" 
        : 'NULL';
    $timezone = isset($data['timezone']) && !empty($data['timezone']) 
        ? "'" . mysqli_real_escape_string($con, $data['timezone']) . "'" 
        : "'UTC'";
    $scheduled_values = isset($data['scheduled_values']) && !empty($data['scheduled_values']) 
        ? "'" . mysqli_real_escape_string($con, $data['scheduled_values']) . "'" 
        : 'NULL';
    
    // Scale parameters
    $scale_input_min = isset($data['scale_input_min']) && $data['scale_input_min'] !== '' && $data['scale_input_min'] !== null 
        ? (float)$data['scale_input_min'] 
        : 'NULL';
    $scale_input_max = isset($data['scale_input_max']) && $data['scale_input_max'] !== '' && $data['scale_input_max'] !== null 
        ? (float)$data['scale_input_max'] 
        : 'NULL';
    $scale_output_min = isset($data['scale_output_min']) && $data['scale_output_min'] !== '' && $data['scale_output_min'] !== null 
        ? (float)$data['scale_output_min'] 
        : 'NULL';
    $scale_output_max = isset($data['scale_output_max']) && $data['scale_output_max'] !== '' && $data['scale_output_max'] !== null 
        ? (float)$data['scale_output_max'] 
        : 'NULL';

    $sql = "UPDATE cle_rules SET 
        output_id = $output_id,
        source_protocol = '$source_protocol',
        logic_operator = '$logic_operator',
        action = '$action',
        action_value = $action_value,
        delay_seconds = $delay_seconds,
        ramp_duration = $ramp_duration,
        step_value = $step_value,
        min_value = $min_value,
        max_value = $max_value,
        formula = $formula,
        cron_schedule = $cron_schedule,
        timezone = $timezone,
        scheduled_values = $scheduled_values,
        scale_input_min = $scale_input_min,
        scale_input_max = $scale_input_max,
        scale_output_min = $scale_output_min,
        scale_output_max = $scale_output_max,
        priority = $priority,
        is_enabled = $is_enabled,
        cooldown_seconds = $cooldown
    WHERE id = $id";
    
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

// ---------------------- CONDITION FUNCTIONS ----------------------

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
            
            // Handle NULL values properly
            $min_value = isset($rule['min_value']) && $rule['min_value'] !== '' && $rule['min_value'] !== null 
                ? (float)$rule['min_value'] 
                : 'NULL';
            $max_value = isset($rule['max_value']) && $rule['max_value'] !== '' && $rule['max_value'] !== null 
                ? (float)$rule['max_value'] 
                : 'NULL';
            $formula = isset($rule['formula']) && !empty($rule['formula']) 
                ? "'" . mysqli_real_escape_string($con, $rule['formula']) . "'" 
                : 'NULL';
            $cron_schedule = isset($rule['cron_schedule']) && !empty($rule['cron_schedule']) 
                ? "'" . mysqli_real_escape_string($con, $rule['cron_schedule']) . "'" 
                : 'NULL';
            $timezone = isset($rule['timezone']) && !empty($rule['timezone']) 
                ? "'" . mysqli_real_escape_string($con, $rule['timezone']) . "'" 
                : "'UTC'";
            $scheduled_values = isset($rule['scheduled_values']) && !empty($rule['scheduled_values']) 
                ? "'" . mysqli_real_escape_string($con, $rule['scheduled_values']) . "'" 
                : 'NULL';
            $scale_input_min = isset($rule['scale_input_min']) && $rule['scale_input_min'] !== '' && $rule['scale_input_min'] !== null 
                ? (float)$rule['scale_input_min'] 
                : 'NULL';
            $scale_input_max = isset($rule['scale_input_max']) && $rule['scale_input_max'] !== '' && $rule['scale_input_max'] !== null 
                ? (float)$rule['scale_input_max'] 
                : 'NULL';
            $scale_output_min = isset($rule['scale_output_min']) && $rule['scale_output_min'] !== '' && $rule['scale_output_min'] !== null 
                ? (float)$rule['scale_output_min'] 
                : 'NULL';
            $scale_output_max = isset($rule['scale_output_max']) && $rule['scale_output_max'] !== '' && $rule['scale_output_max'] !== null 
                ? (float)$rule['scale_output_max'] 
                : 'NULL';
            
            $sql = "INSERT INTO cle_rules (
                output_id, source_protocol, logic_operator, action, action_value,
                delay_seconds, ramp_duration, step_value,
                min_value, max_value, formula, cron_schedule, timezone, scheduled_values,
                scale_input_min, scale_input_max, scale_output_min, scale_output_max,
                priority, is_enabled, cooldown_seconds
            ) VALUES (
                {$rule['output_id']}, '{$rule['source_protocol']}', '{$rule['logic_operator']}', '$action',
                {$rule['action_value']}, {$rule['delay_seconds']}, {$rule['ramp_duration']}, {$rule['step_value']},
                $min_value, $max_value, $formula, $cron_schedule, $timezone, $scheduled_values,
                $scale_input_min, $scale_input_max, $scale_output_min, $scale_output_max,
                {$rule['priority']}, {$rule['is_enabled']}, {$rule['cooldown_seconds']}
            )";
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
    // Default rules demonstrating all action types including the new ones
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
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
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
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 2,
            'is_enabled' => 0,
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
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'opcua', 'field_path' => 'pressure', 'operator' => '>', 'value' => '12', 'data_type' => 'number']
            ]
        ],
        // Example 4: Clamp/Limit
        [
            'output_id' => 2,
            'source_protocol' => 'opcua',
            'logic_operator' => 'AND',
            'action' => 'clamp',
            'action_value' => 50.0,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => 0,
            'max_value' => 100,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 2,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'opcua', 'field_path' => 'safety_enabled', 'operator' => '==', 'value' => 'true', 'data_type' => 'boolean']
            ]
        ],
        // Example 5: Calculate
        [
            'output_id' => 3,
            'source_protocol' => 'rest-api',
            'logic_operator' => 'AND',
            'action' => 'calculate',
            'action_value' => 0,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => null,
            'max_value' => null,
            'formula' => '(temperature * 1.8) + 32',
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'rest-api', 'field_path' => 'unit', 'operator' => '==', 'value' => 'celsius', 'data_type' => 'string']
            ]
        ],
        // Example 6: Scale
        [
            'output_id' => 3,
            'source_protocol' => 'rest-api',
            'logic_operator' => 'AND',
            'action' => 'scale',
            'action_value' => 50.0,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => 0,
            'scale_input_max' => 100,
            'scale_output_min' => 4,
            'scale_output_max' => 20,
            'priority' => 2,
            'is_enabled' => 0,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'rest-api', 'field_path' => 'mode', 'operator' => '==', 'value' => 'auto', 'data_type' => 'string']
            ]
        ],
        // Example 7: Schedule
        [
            'output_id' => 4,
            'source_protocol' => 'dds',
            'logic_operator' => 'AND',
            'action' => 'schedule',
            'action_value' => 0,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => '0 8 * * 1-5',
            'timezone' => 'America/New_York',
            'scheduled_values' => '[{"time":"08:00","value":22},{"time":"17:00","value":18},{"time":"22:00","value":16}]',
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 1,
            'is_enabled' => 1,
            'cooldown_seconds' => 0,
            'conditions' => [
                ['protocol' => 'dds', 'field_path' => 'building', 'operator' => '==', 'value' => 'main', 'data_type' => 'string']
            ]
        ],
        // Example 8: Increment
        [
            'output_id' => 4,
            'source_protocol' => 'dds',
            'logic_operator' => 'AND',
            'action' => 'increment',
            'action_value' => 0.5,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 2,
            'is_enabled' => 1,
            'cooldown_seconds' => 2,
            'conditions' => [
                ['protocol' => 'dds', 'field_path' => 'direction', 'operator' => '==', 'value' => 'up', 'data_type' => 'string']
            ]
        ],
        // Example 9: Decrement
        [
            'output_id' => 1,
            'source_protocol' => 'mqtt',
            'logic_operator' => 'AND',
            'action' => 'decrement',
            'action_value' => 0.3,
            'delay_seconds' => 0,
            'ramp_duration' => 0,
            'step_value' => 0,
            'min_value' => null,
            'max_value' => null,
            'formula' => null,
            'cron_schedule' => null,
            'timezone' => 'UTC',
            'scheduled_values' => null,
            'scale_input_min' => null,
            'scale_input_max' => null,
            'scale_output_min' => null,
            'scale_output_max' => null,
            'priority' => 3,
            'is_enabled' => 1,
            'cooldown_seconds' => 2,
            'conditions' => [
                ['protocol' => 'mqtt', 'field_path' => 'direction', 'operator' => '==', 'value' => 'down', 'data_type' => 'string']
            ]
        ]
    ];

    mysqli_begin_transaction($con);
    try {
        mysqli_query($con, "DELETE FROM cle_incoming_messages");
        mysqli_query($con, "DELETE FROM cle_conditions");
        mysqli_query($con, "DELETE FROM cle_rules");
        
        foreach ($defaultRules as $rule) {
            // Handle NULL values for new columns
            $min_value = $rule['min_value'] !== null ? (float)$rule['min_value'] : 'NULL';
            $max_value = $rule['max_value'] !== null ? (float)$rule['max_value'] : 'NULL';
            $formula = $rule['formula'] !== null ? "'" . mysqli_real_escape_string($con, $rule['formula']) . "'" : 'NULL';
            $cron_schedule = $rule['cron_schedule'] !== null ? "'" . mysqli_real_escape_string($con, $rule['cron_schedule']) . "'" : 'NULL';
            $timezone = "'" . mysqli_real_escape_string($con, $rule['timezone']) . "'";
            $scheduled_values = $rule['scheduled_values'] !== null ? "'" . mysqli_real_escape_string($con, $rule['scheduled_values']) . "'" : 'NULL';
            $scale_input_min = $rule['scale_input_min'] !== null ? (float)$rule['scale_input_min'] : 'NULL';
            $scale_input_max = $rule['scale_input_max'] !== null ? (float)$rule['scale_input_max'] : 'NULL';
            $scale_output_min = $rule['scale_output_min'] !== null ? (float)$rule['scale_output_min'] : 'NULL';
            $scale_output_max = $rule['scale_output_max'] !== null ? (float)$rule['scale_output_max'] : 'NULL';
            
            $sql = "INSERT INTO cle_rules (
                output_id, source_protocol, logic_operator, action, action_value,
                delay_seconds, ramp_duration, step_value,
                min_value, max_value, formula, cron_schedule, timezone, scheduled_values,
                scale_input_min, scale_input_max, scale_output_min, scale_output_max,
                priority, is_enabled, cooldown_seconds
            ) VALUES (
                {$rule['output_id']}, '{$rule['source_protocol']}', '{$rule['logic_operator']}', '{$rule['action']}',
                {$rule['action_value']}, {$rule['delay_seconds']}, {$rule['ramp_duration']}, {$rule['step_value']},
                $min_value, $max_value, $formula, $cron_schedule, $timezone, $scheduled_values,
                $scale_input_min, $scale_input_max, $scale_output_min, $scale_output_max,
                {$rule['priority']}, {$rule['is_enabled']}, {$rule['cooldown_seconds']}
            )";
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