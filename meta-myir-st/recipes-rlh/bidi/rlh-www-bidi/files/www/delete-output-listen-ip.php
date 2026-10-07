<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    // Return JSON error for AJAX handling
    die(json_encode(['success' => false, 'message' => 'Database connection failed']));
}

// Set header for JSON response
header('Content-Type: application/json');

// Check if the IP ID is set and not empty
if (!isset($_POST['ip_id']) || empty(trim($_POST['ip_id']))) {
    echo json_encode(['success' => false, 'message' => 'IP ID is required']);
    exit;
}

$ip_id = trim($_POST['ip_id']);

// Validate that ip_id is numeric
if (!is_numeric($ip_id)) {
    echo json_encode(['success' => false, 'message' => 'Invalid IP ID format']);
    exit;
}

$ip_id = intval($ip_id); // Convert to integer for safety

// Prepare SQL query to delete the IP using prepared statement to prevent SQL injection
$query = "DELETE FROM output_server_listen_ips WHERE id = ?";
$stmt = mysqli_prepare($con, $query);

if ($stmt) {
    mysqli_stmt_bind_param($stmt, "i", $ip_id);
    
    if (mysqli_stmt_execute($stmt)) {
        // Check if any row was actually deleted
        if (mysqli_stmt_affected_rows($stmt) > 0) {
            echo json_encode(['success' => true, 'message' => 'IP deleted successfully']);
        } else {
            echo json_encode(['success' => false, 'message' => 'IP not found or already deleted']);
        }
    } else {
        echo json_encode(['success' => false, 'message' => 'Database error: ' . mysqli_error($con)]);
    }
    
    mysqli_stmt_close($stmt);
} else {
    echo json_encode(['success' => false, 'message' => 'Failed to prepare query']);
}

mysqli_close($con);
?>