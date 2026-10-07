<?php
require '_assets/includes/db-connection-include.php';

header('Content-Type: application/json');
error_reporting(E_ALL);
ini_set('display_errors', 0);      // Do not display errors to browser
ini_set('log_errors', 1);          // Log errors to server log

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    http_response_code(500);
    echo json_encode(["success" => false, "error" => "DB connection failed"]);
    exit();
}

$action = $_GET['action'] ?? $_POST['action'] ?? '';
error_log("rule-crud-api (digital) action: " . $action);

switch ($action) {
    case 'create_rule':      createRule($con);      break;
    case 'update_rule':      updateRule($con);      break;
    case 'delete_rule':      deleteRule($con);      break;
    case 'toggle_rule':      toggleRule($con);      break;
    case 'get_rule':         getRule($con);         break;
    case 'create_condition': createCondition($con); break;
    case 'update_condition': updateCondition($con); break;
    case 'delete_condition': deleteCondition($con); break;
    case 'export_rules':     exportRules($con);     break;
    case 'import_rules':     importRules($con);     break;
    case 'reset_defaults':   resetToDefaults($con); break;
    default:
        echo json_encode(["success" => false, "error" => "Invalid action '$action'"]);
}
mysqli_close($con);

// ============================================================
// HELPERS (digital relay)
// ============================================================

/**
 * Allowed digital relay actions.
 */
function allowedActions() {
    return [
        'activate',    // turn ON
        'deactivate',  // turn OFF
        'toggle',      // flip
        'pulse_on',    // ON for N seconds, then OFF
        'pulse_off',   // OFF for N seconds, then ON
    ];
}

/**
 * Validate & normalise the incoming action name.
 * Returns null on invalid action.
 */
function mapAction($action) {
    if ($action === null || $action === '') return null;
    $action = strtolower(trim($action));
    return in_array($action, allowedActions(), true) ? $action : null;
}

/**
 * Read a numeric value that may be null/empty.
 * Returns the SQL literal 'NULL' when missing/invalid.
 */
function numOrNull($con, $value) {
    if ($value === null || $value === '') return 'NULL';
    if (!is_numeric($value)) return 'NULL';
    return (string)(float)$value;
}

/**
 * Read a string value that may be null/empty.
 * Returns the SQL literal 'NULL' when missing.
 */
function strOrNull($con, $value) {
    if ($value === null || $value === '') return 'NULL';
    return "'" . mysqli_real_escape_string($con, $value) . "'";
}

/**
 * Validate action-specific parameters for digital relays.
 * Returns an error string on failure, null on success.
 */
function validateActionParams($action, $data) {
    $actionValue = isset($data['action_value']) ? (float)$data['action_value'] : 0.0;

    switch ($action) {
        case 'pulse_on':
        case 'pulse_off':
            if ($actionValue <= 0) {
                return 'Pulse duration must be greater than 0 seconds.';
            }
            break;

        case 'activate':
        case 'deactivate':
        case 'toggle':
            if ($actionValue < 0) {
                return 'Delay value cannot be negative.';
            }
            break;
    }

    return null;
}

// ============================================================
// RULE FUNCTIONS
// ============================================================

function createRule($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data) {
        echo json_encode(["success" => false, "error" => "Invalid JSON"]);
        return;
    }

    $output_id       = (int)($data['output_id'] ?? 0);
    $source_protocol = strtolower(trim($data['source_protocol'] ?? ''));
    $logic_operator  = strtoupper(trim($data['logic_operator']  ?? 'AND'));

    $action = mapAction($data['action'] ?? '');
    if ($action === null) {
        echo json_encode(["success" => false, "error" => "Invalid action"]);
        return;
    }

    $err = validateActionParams($action, $data);
    if ($err !== null) {
        echo json_encode(["success" => false, "error" => $err]);
        return;
    }

    $source_protocol = mysqli_real_escape_string($con, $source_protocol);
    $logic_operator  = mysqli_real_escape_string($con, $logic_operator);
    $action          = mysqli_real_escape_string($con, $action);
    $action_value    = numOrNull($con, $data['action_value']   ?? 0);
    $priority        = (int)($data['priority']         ?? 1);
    $is_enabled      = (int)($data['is_enabled']       ?? 1);
    $cooldown        = (int)($data['cooldown_seconds'] ?? 0);

    // Rule limit: max 5 per relay
    $cntRes = mysqli_query($con, "SELECT COUNT(*) AS c FROM cle_rules WHERE output_id = $output_id");
    if (!$cntRes) {
        echo json_encode(["success" => false, "error" => "Count query failed: " . mysqli_error($con)]);
        return;
    }
    $cnt = (int)mysqli_fetch_assoc($cntRes)['c'];
    if ($cnt >= 5) {
        echo json_encode(["success" => false, "error" => "Max 5 rules per relay"]);
        return;
    }

    $sql = "INSERT INTO cle_rules
                (output_id, source_protocol, logic_operator, action, action_value,
                 priority, is_enabled, cooldown_seconds)
            VALUES
                ($output_id, '$source_protocol', '$logic_operator', '$action', $action_value,
                 $priority, $is_enabled, $cooldown)";

    error_log("INSERT SQL: $sql");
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

    $output_id       = (int)($data['output_id'] ?? 0);
    $source_protocol = strtolower(trim($data['source_protocol'] ?? ''));
    $logic_operator  = strtoupper(trim($data['logic_operator']  ?? 'AND'));

    $action = mapAction($data['action'] ?? '');
    if ($action === null) {
        echo json_encode(["success" => false, "error" => "Invalid action"]);
        return;
    }

    $err = validateActionParams($action, $data);
    if ($err !== null) {
        echo json_encode(["success" => false, "error" => $err]);
        return;
    }

    $source_protocol = mysqli_real_escape_string($con, $source_protocol);
    $logic_operator  = mysqli_real_escape_string($con, $logic_operator);
    $action          = mysqli_real_escape_string($con, $action);
    $action_value    = numOrNull($con, $data['action_value']   ?? 0);
    $priority        = (int)($data['priority']         ?? 1);
    $is_enabled      = (int)($data['is_enabled']       ?? 1);
    $cooldown        = (int)($data['cooldown_seconds'] ?? 0);

    $sql = "UPDATE cle_rules SET
                output_id         = $output_id,
                source_protocol   = '$source_protocol',
                logic_operator    = '$logic_operator',
                action            = '$action',
                action_value      = $action_value,
                priority          = $priority,
                is_enabled        = $is_enabled,
                cooldown_seconds  = $cooldown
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
    $id      = (int)$data['rule_id'];
    $enabled = ((int)$data['is_enabled'] === 1) ? 1 : 0;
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

// ============================================================
// CONDITION FUNCTIONS
// ============================================================

function createCondition($con) {
    $data = json_decode(file_get_contents('php://input'), true);
    if (!$data || empty($data['rule_id']) || empty($data['field_path']) || !isset($data['value'])) {
        echo json_encode(["success" => false, "error" => "Missing required fields"]);
        return;
    }
    $rule_id    = (int)$data['rule_id'];
    $protocol   = mysqli_real_escape_string($con, $data['protocol']   ?? 'mqtt');
    $field_path = mysqli_real_escape_string($con, $data['field_path']);
    $operator   = mysqli_real_escape_string($con, $data['operator']   ?? '==');
    $value      = mysqli_real_escape_string($con, $data['value']);
    $data_type  = mysqli_real_escape_string($con, $data['data_type']  ?? 'string');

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
    $id         = (int)$data['condition_id'];
    $protocol   = mysqli_real_escape_string($con, $data['protocol']  ?? 'mqtt');
    $field_path = mysqli_real_escape_string($con, $data['field_path']);
    $operator   = mysqli_real_escape_string($con, $data['operator']  ?? '==');
    $value      = mysqli_real_escape_string($con, $data['value']);
    $data_type  = mysqli_real_escape_string($con, $data['data_type'] ?? 'string');

    $sql = "UPDATE cle_conditions
            SET protocol='$protocol', field_path='$field_path',
                operator='$operator', value='$value', data_type='$data_type'
            WHERE id=$id";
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

// ============================================================
// IMPORT / EXPORT / RESET
// ============================================================

function exportRules($con) {
    $rules = [];
    $res = mysqli_query($con, "SELECT * FROM cle_rules ORDER BY output_id, priority DESC");
    while ($rule = mysqli_fetch_assoc($res)) {
        $id = (int)$rule['id'];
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
            $action = mapAction($rule['action'] ?? '');
            if ($action === null) {
                throw new Exception("Invalid action: " . ($rule['action'] ?? '(missing)'));
            }

            $output_id       = (int)($rule['output_id']       ?? 0);
            $source_protocol = mysqli_real_escape_string($con, $rule['source_protocol'] ?? 'mqtt');
            $logic_operator  = mysqli_real_escape_string($con, $rule['logic_operator']  ?? 'AND');
            $action          = mysqli_real_escape_string($con, $action);
            $action_value    = numOrNull($con, $rule['action_value']   ?? 0);
            $priority        = (int)($rule['priority']         ?? 1);
            $is_enabled      = (int)($rule['is_enabled']       ?? 1);
            $cooldown        = (int)($rule['cooldown_seconds'] ?? 0);

            $sql = "INSERT INTO cle_rules
                        (output_id, source_protocol, logic_operator, action, action_value,
                         priority, is_enabled, cooldown_seconds)
                    VALUES
                        ($output_id, '$source_protocol', '$logic_operator', '$action', $action_value,
                         $priority, $is_enabled, $cooldown)";
            if (!mysqli_query($con, $sql)) throw new Exception(mysqli_error($con));
            $new_id = mysqli_insert_id($con);

            if (isset($rule['conditions'])) {
                foreach ($rule['conditions'] as $cond) {
                    $protocol   = mysqli_real_escape_string($con, $cond['protocol']   ?? 'mqtt');
                    $field_path = mysqli_real_escape_string($con, $cond['field_path'] ?? '');
                    $operator   = mysqli_real_escape_string($con, $cond['operator']   ?? '==');
                    $value      = mysqli_real_escape_string($con, $cond['value']      ?? '');
                    $data_type  = mysqli_real_escape_string($con, $cond['data_type']  ?? 'string');

                    $sql2 = "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type)
                             VALUES ($new_id, '$protocol', '$field_path', '$operator', '$value', '$data_type')";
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
    $defaultRules = [
        // ---------- Digital relay example 1: Turn ON when temp > 30 ----------
        [
            'output_id'        => 1,
            'source_protocol'  => 'mqtt',
            'logic_operator'   => 'AND',
            'action'           => 'activate',
            'action_value'     => 0,
            'priority'         => 1,
            'is_enabled'       => 1,
            'cooldown_seconds' => 5,
            'conditions' => [
                ['protocol'=>'mqtt','field_path'=>'temperature','operator'=>'>','value'=>'30','data_type'=>'number']
            ]
        ],
        // ---------- Digital relay example 2: Turn OFF when temp < 25 ----------
        [
            'output_id'        => 1,
            'source_protocol'  => 'mqtt',
            'logic_operator'   => 'AND',
            'action'           => 'deactivate',
            'action_value'     => 0,
            'priority'         => 2,
            'is_enabled'       => 1,
            'cooldown_seconds' => 5,
            'conditions' => [
                ['protocol'=>'mqtt','field_path'=>'temperature','operator'=>'<','value'=>'25','data_type'=>'number']
            ]
        ],
        // ---------- Digital relay example 3: Pulse ON for 3s on button press ----------
        [
            'output_id'        => 2,
            'source_protocol'  => 'mqtt',
            'logic_operator'   => 'AND',
            'action'           => 'pulse_on',
            'action_value'     => 3,
            'priority'         => 1,
            'is_enabled'       => 1,
            'cooldown_seconds' => 5,
            'conditions' => [
                ['protocol'=>'mqtt','field_path'=>'button','operator'=>'==','value'=>'pressed','data_type'=>'string']
            ]
        ]
    ];

    mysqli_begin_transaction($con);
    try {
        mysqli_query($con, "DELETE FROM cle_incoming_messages");
        mysqli_query($con, "DELETE FROM cle_conditions");
        mysqli_query($con, "DELETE FROM cle_rules");

        foreach ($defaultRules as $rule) {
            $action          = mysqli_real_escape_string($con, $rule['action']);
            $output_id       = (int)$rule['output_id'];
            $source_protocol = mysqli_real_escape_string($con, $rule['source_protocol']);
            $logic_operator  = mysqli_real_escape_string($con, $rule['logic_operator']);
            $action_value    = numOrNull($con, $rule['action_value']   ?? 0);
            $priority        = (int)($rule['priority']         ?? 1);
            $is_enabled      = (int)($rule['is_enabled']       ?? 1);
            $cooldown        = (int)($rule['cooldown_seconds'] ?? 0);

            $sql = "INSERT INTO cle_rules
                        (output_id, source_protocol, logic_operator, action, action_value,
                         priority, is_enabled, cooldown_seconds)
                    VALUES
                        ($output_id, '$source_protocol', '$logic_operator', '$action', $action_value,
                         $priority, $is_enabled, $cooldown)";
            if (!mysqli_query($con, $sql)) throw new Exception(mysqli_error($con));
            $new_id = mysqli_insert_id($con);

            foreach ($rule['conditions'] as $cond) {
                $protocol   = mysqli_real_escape_string($con, $cond['protocol']);
                $field_path = mysqli_real_escape_string($con, $cond['field_path']);
                $operator   = mysqli_real_escape_string($con, $cond['operator']);
                $value      = mysqli_real_escape_string($con, $cond['value']);
                $data_type  = mysqli_real_escape_string($con, $cond['data_type']);

                $sql2 = "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type)
                         VALUES ($new_id, '$protocol', '$field_path', '$operator', '$value', '$data_type')";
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