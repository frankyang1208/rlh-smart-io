<?php
header('Content-Type: application/json');
require '../db-connection-include.php';

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    echo json_encode(['success' => false, 'error' => 'Database connection failed']);
    exit();
}

$channels = [];
$sql = "SELECT channel_number, current_state FROM opcua_server_channels ORDER BY channel_number";
$result = mysqli_query($con, $sql);

if ($result) {
    while ($row = mysqli_fetch_assoc($result)) {
        $channels[$row['channel_number']] = (int)$row['current_state'];
    }
    echo json_encode(['success' => true, 'channels' => $channels]);
} else {
    echo json_encode(['success' => false, 'error' => 'Query failed']);
}

mysqli_close($con);
?>