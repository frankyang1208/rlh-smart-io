<?php
require '../includes/db-connection-include.php';
session_start();

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (!$con) {
    die(json_encode(['message' => 'Failed to connect to MySQL: ' . mysqli_connect_error()]));
}

$response = [];
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    $query = "UPDATE updated SET restore_factory = 1";
    if (mysqli_query($con, $query)) {
        $response['message'] = 'Factory reset requested successfully. Please wait while the system restores to default settings.';
    } else {
        $response['message'] = 'Failed to execute query: ' . mysqli_error($con);
    }
} else {
    $response['message'] = 'Invalid request method.';
}

echo json_encode($response);
mysqli_close($con);
?>
