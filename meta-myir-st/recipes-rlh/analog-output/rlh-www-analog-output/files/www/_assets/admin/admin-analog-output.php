<?php
/**
 * admin-analog-output.php
 * Handles POST updates for analog output configuration.
 * Matches the new analog_output table schema.
 */

require '../includes/db-connection-include.php';

session_start();

// Check login
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

// Only process POST with submit
if ($_SERVER['REQUEST_METHOD'] !== 'POST' || !isset($_POST['submit'])) {
    $ch = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
    header("Location: ../../analog-output-config.php?ch=$ch");
    exit();
}

// ------------------------------------------------------------------
// Helper: redirect with session message
// ------------------------------------------------------------------
function redirectWithMessage($ch, $message, $type = 'error') {
    $_SESSION[$type . '_message'] = $message;
    header("Location: ../../analog-output-config.php?ch=" . (int)$ch);
    exit();
}

// ------------------------------------------------------------------
// Get and validate channel / ID
// ------------------------------------------------------------------
$channel_display = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
$analog_id       = isset($_POST['analog_id']) ? (int)$_POST['analog_id'] : $channel_display;
if ($channel_display < 1 || $channel_display > 4) $channel_display = 1;
if ($analog_id < 1) $analog_id = $channel_display;

// Connect to DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    redirectWithMessage($channel_display, 'Database connection failed: ' . mysqli_connect_error(), 'error');
}

// ------------------------------------------------------------------
// Check if schedule columns exist, if not add them
// ------------------------------------------------------------------
$check_columns = mysqli_query($con, "SHOW COLUMNS FROM analog_output LIKE 'schedule_values'");
if (mysqli_num_rows($check_columns) == 0) {
    mysqli_query($con, "ALTER TABLE analog_output ADD COLUMN schedule_values JSON DEFAULT NULL");
    mysqli_query($con, "ALTER TABLE analog_output ADD COLUMN schedule_fallback FLOAT DEFAULT 0");
}

// ------------------------------------------------------------------
// 1. Collect and sanitise form data
// ------------------------------------------------------------------
$name        = isset($_POST['name']) ? trim($_POST['name']) : '';
$description = isset($_POST['description']) ? trim($_POST['description']) : '';
$source      = isset($_POST['source_radio']) ? (int)$_POST['source_radio'] : 0;
$email       = isset($_POST['email']) ? 1 : 0;
$trap        = isset($_POST['trap']) ? 1 : 0;
$retain      = isset($_POST['retain']) ? 1 : 0;
$calibration = isset($_POST['calibration']) ? 1 : 0;
$cali_set    = isset($_POST['cali_set']) ? 1 : 0;

// Thresholds
$threshold_low   = (isset($_POST['threshold_low']) && $_POST['threshold_low'] !== '') ? (float)$_POST['threshold_low'] : null;
$threshold_high  = (isset($_POST['threshold_high']) && $_POST['threshold_high'] !== '') ? (float)$_POST['threshold_high'] : null;
$threshold_start = isset($_POST['threshold_start']) ? $_POST['threshold_start'] : '00:00';
$threshold_end   = isset($_POST['threshold_end']) ? $_POST['threshold_end'] : '00:00';

// Validate time format
if (!preg_match('/^([01][0-9]|2[0-3]):[0-5][0-9]$/', $threshold_start)) $threshold_start = '00:00';
if (!preg_match('/^([01][0-9]|2[0-3]):[0-5][0-9]$/', $threshold_end))   $threshold_end   = '00:00';

// Offset and gain
$offset_check = isset($_POST['offset_check']) ? 1 : 0;
$offset_adj   = isset($_POST['adjust_offset']) ? (float)$_POST['adjust_offset'] : 0.0;
$gain_check   = isset($_POST['gain_check']) ? 1 : 0;
$gain_adj     = isset($_POST['adjust_gain']) ? (float)$_POST['adjust_gain'] : 1.0;

// Source‑specific fields
$constant_output = 0.0;
$selected_input  = 0;
$mapping_protocol = 1;
$mapping_device   = '0.0.0.0';
$schedule_values  = null;
$schedule_fallback = 0.0;

if ($source == 0) {
    $constant_output = isset($_POST['constant_output']) ? (float)$_POST['constant_output'] : 0.0;
} elseif ($source == 1) {
    $selected_input = isset($_POST['selected_input_advanced']) ? (int)$_POST['selected_input_advanced'] : 1;
    $protocol_str   = isset($_POST['mapping_protocol']) ? $_POST['mapping_protocol'] : 'tcp';
    $protocol_map = ['tcp' => 1, 'mqtt' => 2, 'dds' => 3, 'opcua' => 4];
    $mapping_protocol = $protocol_map[$protocol_str] ?? 1;
    $mapping_device   = isset($_POST['input_device_ip']) ? trim($_POST['input_device_ip']) : '0.0.0.0';
} elseif ($source == 9) {
    // Schedule Output
    $schedule_fallback = isset($_POST['schedule_fallback']) ? (float)$_POST['schedule_fallback'] : 0.0;
    
    // Parse schedule values from JSON
    if (isset($_POST['schedule_values']) && !empty($_POST['schedule_values'])) {
        $schedule_values_raw = $_POST['schedule_values'];
        error_log("Raw schedule_values: " . $schedule_values_raw);
        
        // Validate JSON
        $decoded = json_decode($schedule_values_raw, true);
        if (json_last_error() === JSON_ERROR_NONE && is_array($decoded)) {
            // Limit to MAX_SCHEDULES (10) and validate each item
            $validated = array();
            $count = 0;
            foreach ($decoded as $item) {
                if ($count >= 10) break;
                if (isset($item['time']) && isset($item['value'])) {
                    // Ensure value is numeric
                    $item['value'] = floatval($item['value']);
                    $validated[] = $item;
                    $count++;
                }
            }
            $schedule_values = json_encode($validated);
            error_log("Validated schedule_values: " . $schedule_values);
        } else {
            error_log("JSON decode error: " . json_last_error_msg());
            $schedule_values = null;
        }
    } else {
        // No schedule values provided, use empty array
        $schedule_values = json_encode(array());
    }
}

// trap_receiver is determined by source (7 = SNMP Trap Receiver)
$trap_receiver = ($source == 7) ? 1 : 0;

// ------------------------------------------------------------------
// 2. Update analog_output table
// ------------------------------------------------------------------
$sql = "UPDATE analog_output SET
            name = ?,
            note = ?,
            source = ?,
            selected_input = ?,
            constant_output = ?,
            offset_check = ?,
            offset_adj = ?,
            gain_check = ?,
            gain_adj = ?,
            email = ?,
            trap = ?,
            retain = ?,
            trap_receiver = ?,
            threshold_low = ?,
            threshold_high = ?,
            threshold_start = ?,
            threshold_end = ?,
            calibration = ?,
            cali_set = ?,
            mapping_protocol = ?,
            mapping_device = ?,
            schedule_values = ?,
            schedule_fallback = ?
        WHERE id = ?";

$stmt = $con->prepare($sql);
if (!$stmt) {
    redirectWithMessage($channel_display, 'SQL prepare error: ' . $con->error, 'error');
}

// Types: s=string, i=integer, d=double
// 1:s, 2:s, 3:i, 4:i, 5:d, 6:i, 7:d, 8:i, 9:d, 10:i, 11:i, 12:i, 13:i, 
// 14:d, 15:d, 16:s, 17:s, 18:i, 19:i, 20:i, 21:s, 22:s, 23:d, 24:i
$types = "ssiidididiiiiddssiiissdi";
$params = [
    $name, $description, $source, $selected_input, $constant_output,
    $offset_check, $offset_adj, $gain_check, $gain_adj,
    $email, $trap, $retain, $trap_receiver,
    $threshold_low, $threshold_high, $threshold_start, $threshold_end,
    $calibration, $cali_set,
    $mapping_protocol, $mapping_device,
    $schedule_values, $schedule_fallback,
    $analog_id
];

mysqli_stmt_bind_param($stmt, $types, ...$params);

if (!mysqli_stmt_execute($stmt)) {
    $error = $stmt->error;
    $stmt->close();
    $con->close();
    redirectWithMessage($channel_display, 'Failed to update analog output: ' . $error, 'error');
}
$stmt->close();

// ------------------------------------------------------------------
// 3. Update trap_analog_output table (based on source == 7)
// ------------------------------------------------------------------
if ($source == 7) {
    // Get trap fields from POST
    $version        = isset($_POST['snmp_version_select']) ? (int)$_POST['snmp_version_select'] : 0;
    $source_ip      = isset($_POST['source_ip']) ? trim($_POST['source_ip']) : '';
    $generic_trap_t = isset($_POST['trap_type_select']) ? (int)$_POST['trap_type_select'] : 0;
    $trap_oid       = isset($_POST['trap_oid']) ? trim($_POST['trap_oid']) : '';

    $specific       = '';
    $enterprise_oid = '';
    $agent_address  = '';

    if ($version == 0) {
        $specific       = isset($_POST['specific']) ? trim($_POST['specific']) : '';
        $enterprise_oid = isset($_POST['enterprise_oid_v1']) ? trim($_POST['enterprise_oid_v1']) : '';
        $agent_address  = isset($_POST['agent_address']) ? trim($_POST['agent_address']) : '';
    } else {
        $enterprise_oid = isset($_POST['enterprise_oid_v2']) ? trim($_POST['enterprise_oid_v2']) : '';
    }

    // Check if row exists
    $check = $con->prepare("SELECT id FROM trap_analog_output WHERE id = ?");
    $check->bind_param("i", $analog_id);
    $check->execute();
    $exists = $check->get_result()->num_rows > 0;
    $check->close();

    if ($exists) {
        $sql_trap = "UPDATE trap_analog_output SET
                        enable = 1,
                        version = ?,
                        enterprise_oid = ?,
                        specific_trap_num = ?,
                        agent_address = ?,
                        trap_oid = ?,
                        source_ip = ?,
                        generic_trap_t = ?
                     WHERE id = ?";
        $stmt_trap = $con->prepare($sql_trap);
        if (!$stmt_trap) {
            $con->close();
            redirectWithMessage($channel_display, 'Trap UPDATE prepare error: ' . $con->error, 'error');
        }
        $stmt_trap->bind_param(
            'issssssi',
            $version,
            $enterprise_oid,
            $specific,
            $agent_address,
            $trap_oid,
            $source_ip,
            $generic_trap_t,
            $analog_id
        );
    } else {
        $sql_trap = "INSERT INTO trap_analog_output (
                        id, enable, version, enterprise_oid, specific_trap_num,
                        agent_address, trap_oid, source_ip, generic_trap_t
                     ) VALUES (?, 1, ?, ?, ?, ?, ?, ?, ?)";
        $stmt_trap = $con->prepare($sql_trap);
        if (!$stmt_trap) {
            $con->close();
            redirectWithMessage($channel_display, 'Trap INSERT prepare error: ' . $con->error, 'error');
        }
        $stmt_trap->bind_param(
            'iisssssi',
            $analog_id,
            $version,
            $enterprise_oid,
            $specific,
            $agent_address,
            $trap_oid,
            $source_ip,
            $generic_trap_t
        );
    }

    if (!$stmt_trap->execute()) {
        $error = $stmt_trap->error;
        $stmt_trap->close();
        $con->close();
        redirectWithMessage($channel_display, 'Failed to update trap settings: ' . $error, 'error');
    }
    $stmt_trap->close();

} else {
    // Disable trap receiver for this analog output
    $sql_trap = "UPDATE trap_analog_output SET enable = 0 WHERE id = ?";
    $stmt_trap = $con->prepare($sql_trap);
    if ($stmt_trap) {
        $stmt_trap->bind_param("i", $analog_id);
        $stmt_trap->execute();
        $stmt_trap->close();
    }
}

// ------------------------------------------------------------------
// 4. Log and redirect with success
// ------------------------------------------------------------------
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
$log_text = "System: Configuration change submitted from web interface Analog Output $channel_display configuration page";
mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('" . mysqli_real_escape_string($con, $log_text) . "')");

$con->close();

$_SESSION['success_message'] = "You successfully updated Analog Output $channel_display.";
$_SESSION['error_message'] = '';
header("Location: ../../analog-output-config.php?ch=$channel_display");
exit();
?>