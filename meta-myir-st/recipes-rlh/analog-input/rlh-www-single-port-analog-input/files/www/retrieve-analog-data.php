<?php 
require '_assets/includes/db-connection-include.php'; 
header('Content-Type: application/json');

// Connect to the database
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die(json_encode(["error" => "Connection failed: " . $con->connect_error]));
}

// Fetch all real_value and their hex representations
$sql = "SELECT id, real_value, HEX(real_value) AS hex_value FROM analog_input;";
$results = mysqli_query($con, $sql);

$data = [];

while ($row = mysqli_fetch_assoc($results)) {
    $data[] = [
        "id" => (int)$row['id'],
        "value" => (int)$row['real_value'],
        "hex_value" => "0x" . strtoupper($row['hex_value'])
    ];
}

if (!empty($data)) {
    echo json_encode($data);
} else {
    echo json_encode(["error" => "No data found"]);
}

$con->close();
?>
