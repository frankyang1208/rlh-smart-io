<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Count the number of existing views
$sql = "SELECT COUNT(*) AS total FROM snmpv3_view";
$result = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($result);

if ($row['total'] >= 5) {
    mysqli_close($con);
    die("Error: Maximum of 5 views allowed.");
}

$name = $_POST['name'];
$type = $_POST['type'];
$oid = $_POST['oid'];

// Check if the view name already exists
$sql_check = "SELECT COUNT(*) AS count FROM snmpv3_view WHERE name = '$name'";
$result_check = mysqli_query($con, $sql_check);
$row_check = mysqli_fetch_assoc($result_check);

if ($row_check['count'] > 0) {
    mysqli_close($con);
    die("Error: Username '$name' already exists.");
}

if (strlen($oid) < 90 && strlen($name) < 70) {
    // Prepare SQL query to insert the IP
    $query = "INSERT INTO snmpv3_view (name, type, oid) VALUES ('$name', '$type', '$oid')";
    
    if (mysqli_query($con, $query)) {
        echo "View added successfully.";
    } else {
        echo "Error: " . mysqli_error($con);
    }
}
mysqli_close($con);
?>
