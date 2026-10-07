<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die(json_encode(['success' => false, 'message' => 'Database connection failed']));
}

header('Content-Type: application/json');

// Check if the IP is set and not empty
if (!isset($_POST['ip']) || empty(trim($_POST['ip']))) {
    echo json_encode(['success' => false, 'message' => 'IP address is required']);
    exit;
}

$ip = trim($_POST['ip']);

// Validate IP address
if (!filter_var($ip, FILTER_VALIDATE_IP)) {
    echo json_encode(['success' => false, 'message' => 'Invalid IP address format']);
    exit;
}

// Check if IP already exists
$check_sql = "SELECT id FROM output_server_listen_ips WHERE ip_address = ?";
$stmt = mysqli_prepare($con, $check_sql);
mysqli_stmt_bind_param($stmt, "s", $ip);
mysqli_stmt_execute($stmt);
mysqli_stmt_store_result($stmt);

if (mysqli_stmt_num_rows($stmt) > 0) {
    echo json_encode(['success' => false, 'message' => 'IP already exists']);
    mysqli_stmt_close($stmt);
    mysqli_close($con);
    exit;
}
mysqli_stmt_close($stmt);

// Special handling for wildcard IP 0.0.0.0
if ($ip === '0.0.0.0') {
    // Start transaction
    mysqli_begin_transaction($con);
    
    try {
        // Delete all existing IPs
        $delete_sql = "DELETE FROM output_server_listen_ips";
        if (!mysqli_query($con, $delete_sql)) {
            throw new Exception('Failed to clear existing IPs');
        }
        
        // Insert the wildcard IP
        $query = "INSERT INTO output_server_listen_ips (ip_address) VALUES (?)";
        $stmt = mysqli_prepare($con, $query);
        mysqli_stmt_bind_param($stmt, "s", $ip);
        
        if (!mysqli_stmt_execute($stmt)) {
            throw new Exception('Failed to insert wildcard IP');
        }
        
        // Commit transaction
        mysqli_commit($con);
        
        $new_id = mysqli_insert_id($con);
        echo json_encode([
            'success' => true, 
            'message' => 'Wildcard IP 0.0.0.0 added. All other IPs have been removed.',
            'id' => $new_id,
            'ip' => $ip,
            'is_wildcard' => true
        ]);
        
        mysqli_stmt_close($stmt);
        
    } catch (Exception $e) {
        // Rollback transaction on error
        mysqli_rollback($con);
        echo json_encode(['success' => false, 'message' => $e->getMessage()]);
    }
    
    mysqli_close($con);
    exit;
}

// Regular IP handling (not 0.0.0.0)
// First, check if wildcard (0.0.0.0) already exists in the table
$check_wildcard_sql = "SELECT id FROM output_server_listen_ips WHERE ip_address = '0.0.0.0'";
$wildcard_result = mysqli_query($con, $check_wildcard_sql);

if (mysqli_num_rows($wildcard_result) > 0) {
    echo json_encode(['success' => false, 'message' => 'Cannot add specific IP when wildcard (0.0.0.0) is already in use. Remove wildcard first.']);
    mysqli_close($con);
    exit;
}

// Count the number of existing IPs (excluding any potential wildcard)
$sql = "SELECT COUNT(*) AS total FROM output_server_listen_ips";
$result = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($result);

if ($row['total'] >= 12) {
    echo json_encode(['success' => false, 'message' => 'Maximum of 12 IPs allowed']);
    mysqli_close($con);
    exit;
}

// Insert regular IP
$query = "INSERT INTO output_server_listen_ips (ip_address) VALUES (?)";
$stmt = mysqli_prepare($con, $query);
mysqli_stmt_bind_param($stmt, "s", $ip);

if (mysqli_stmt_execute($stmt)) {
    $new_id = mysqli_insert_id($con);
    echo json_encode([
        'success' => true, 
        'message' => 'IP added successfully',
        'id' => $new_id,
        'ip' => $ip,
        'is_wildcard' => false
    ]);
} else {
    echo json_encode(['success' => false, 'message' => 'Database error: ' . mysqli_error($con)]);
}

mysqli_stmt_close($stmt);
mysqli_close($con);
?>