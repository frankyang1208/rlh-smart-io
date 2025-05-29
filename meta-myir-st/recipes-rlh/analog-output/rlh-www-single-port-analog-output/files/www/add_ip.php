<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Count the number of existing users
$sql = "SELECT COUNT(*) AS total FROM sub_allowed_ip";
$result = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($result);

if ($row['total'] >= 10) {
    mysqli_close($con);
    die("Error: Maximum of 10 ip allowed.");
}

// Check if the IP is set and not empty
if (isset($_POST['ip']) && !empty($_POST['ip'])) {
    $ip = $_POST['ip'];
    
    // Check if the ip already exists
    $sql_check = "SELECT COUNT(*) AS count FROM sub_allowed_ip WHERE ip = '$ip'";
    $result_check = mysqli_query($con, $sql_check);
    $row_check = mysqli_fetch_assoc($result_check);
    
    if ($row_check['count'] > 0) {
        mysqli_close($con);
        die("Error: '$ip' already exists.");
    }
    
    // Prepare SQL query to insert the IP
    $query = "INSERT INTO sub_allowed_ip (ip) VALUES ('$ip')";
    
    if (mysqli_query($con, $query)) {
        echo "IP added successfully.";
    } else {
        echo "Error: " . mysqli_error($con);
    }
}
mysqli_close($con);
?>
