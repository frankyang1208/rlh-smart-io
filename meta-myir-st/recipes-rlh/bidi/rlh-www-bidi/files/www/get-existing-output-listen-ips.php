<?php
require '_assets/includes/db-connection-include.php';

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die(json_encode([]));
}

header('Content-Type: application/json');

$sql = "SELECT id, ip_address FROM output_server_listen_ips ORDER BY created_at DESC";
$result = mysqli_query($con, $sql);

$ips = [];
while ($row = mysqli_fetch_assoc($result)) {
    $ips[] = [
        'id' => $row['id'],
        'ip_address' => $row['ip_address']
    ];
}

echo json_encode($ips);
mysqli_close($con);
?>