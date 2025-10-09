<?php
header('Content-Type: application/json'); // Set JSON header
require '_assets/includes/db-connection-include.php';

// Connect to database
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    echo json_encode(['success' => false, 'error' => 'Failed to connect to MySQL: ' . mysqli_connect_error()]);
    exit;
}

// Validate inputs
if (!isset($_POST['id']) || !isset($_POST['value']) || $_POST['id'] === '' || $_POST['value'] === '') {
    echo json_encode(['success' => false, 'error' => 'ID or value missing']);
    exit;
}

$id = intval($_POST['id']); // sanitize id as int
$value = trim($_POST['value']);

// Validate and convert calibration value
if (preg_match('/^0x[0-9a-fA-F]+$/', $value)) {
    $calibration_value = hexdec($value);
} elseif (is_numeric($value)) {
    $calibration_value = (int)$value;
} else {
    echo json_encode(['success' => false, 'error' => 'Invalid calibration value']);
    exit;
}

// Prepare statement to avoid SQL injection
$stmt = $con->prepare("UPDATE analog_output SET cali_set_value = ? WHERE id = ?");
if (!$stmt) {
    echo json_encode(['success' => false, 'error' => 'Prepare failed: ' . $con->error]);
    exit;
}

$stmt->bind_param('ii', $calibration_value, $id);

if ($stmt->execute()) {
    echo json_encode(['success' => true, 'message' => 'Submitted successfully. Please wait a moment while the device refreshes.']);
} else {
    echo json_encode(['success' => false, 'error' => 'Execute failed: ' . $stmt->error]);
}

$stmt->close();
$con->close();
exit;
?>
