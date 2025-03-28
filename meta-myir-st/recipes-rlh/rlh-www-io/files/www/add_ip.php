<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Check if the IP is set and not empty
if (isset($_POST['ip']) && !empty($_POST['ip'])) {
    $ip = $_POST['ip'];
    
    // Prepare SQL query to insert the IP
    $query = "INSERT INTO pub_allowed_ip (ip) VALUES ('$ip')";
    
    if (mysqli_query($con, $query)) {
        echo "IP added successfully.";
    } else {
        echo "Error: " . mysqli_error($con);
    }
}
mysqli_close($con);
?>
