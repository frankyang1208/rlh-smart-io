<?php require '_assets/includes/db-connection-include.php'; ?>


<?php
header('Content-Type: application/json');

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die(json_encode(["error" => "Connection failed: " . $conn->connect_error]));
}

$sql = "SELECT * FROM auth_8021x FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

if ($row) {
    $connect_status = $row['status'];
    echo json_encode(["status" => $connect_status]);
} else {
    echo json_encode(["error" => "No data found"]);
}

$con->close(); //close the mysql
?>