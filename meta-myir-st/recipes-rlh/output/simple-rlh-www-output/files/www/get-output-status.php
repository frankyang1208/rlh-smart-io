<?php
require '_assets/includes/db-connection-include.php';

session_start();

// Check if user is logged in
if (!isset($_SESSION['loggedin'])) {
    header('HTTP/1.1 401 Unauthorized');
    die(json_encode(['error' => 'Not logged in']));
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    header('HTTP/1.1 500 Internal Server Error');
    die(json_encode(['error' => 'Failed to connect to MySQL: ' . mysqli_connect_error()]));
}

// Get current output status
$sql = "SELECT id, status FROM output ORDER BY id";
$result = mysqli_query($con, $sql);

$outputs = [];
if ($result) {
    while ($row = mysqli_fetch_assoc($result)) {
        $outputs[] = [
            'id' => $row['id'],
            'status' => $row['status']
        ];
    }
} else {
    header('HTTP/1.1 500 Internal Server Error');
    die(json_encode(['error' => 'Failed to query database']));
}

header('Content-Type: application/json');
echo json_encode($outputs);

$con->close();
?>