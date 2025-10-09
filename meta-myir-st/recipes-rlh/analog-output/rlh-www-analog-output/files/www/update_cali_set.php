<?php
require '_assets/includes/db-connection-include.php';

// Secure session
session_start();

header('Content-Type: application/json');

// Must be logged in
if (!isset($_SESSION['loggedin'])) {
    echo json_encode(['success' => false, 'error' => 'Not authenticated']);
    exit;
}

// Only allow POST
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    echo json_encode(['success' => false, 'error' => 'Invalid request method']);
    exit;
}

// Validate input
$id = isset($_POST['id']) ? (int)$_POST['id'] : 0;
$cali_set = isset($_POST['cali_set']) ? (int)$_POST['cali_set'] : 0;

// Connect to database
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    echo json_encode(['success' => false, 'error' => 'DB connection failed']);
    exit;
}

if ($cali_set === 1) {
    // Set both cali_set and source
    $stmt = $con->prepare("UPDATE analog_output SET cali_set = ?, source = 2 WHERE id = ?");
    $stmt->bind_param("ii", $cali_set, $id);
} else {
    // Only update cali_set
    $stmt = $con->prepare("UPDATE analog_output SET cali_set = ? WHERE id = ?");
    $stmt->bind_param("ii", $cali_set, $id);
}

if ($stmt->execute()) {
    echo json_encode(['success' => true]);
} else {
    echo json_encode(['success' => false, 'error' => 'DB update failed']);
}

$stmt->close();
$con->close();
?> 