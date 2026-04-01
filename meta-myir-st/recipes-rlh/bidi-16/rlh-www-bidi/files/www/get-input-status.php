<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die(json_encode(['error' => 'Failed to connect to MySQL: ' . mysqli_connect_error()]));
}

// Get current input status (only first 4)
$sql = "SELECT id, status FROM input WHERE id <= 11 ORDER BY id";
$result = mysqli_query($con, $sql);

$inputs = [];
if ($result) {
    while ($row = mysqli_fetch_assoc($result)) {
        $inputs[] = [
            'id' => $row['id'],
            'status' => $row['status']
        ];
    }
}

header('Content-Type: application/json');
echo json_encode($inputs);

$con->close();
?>