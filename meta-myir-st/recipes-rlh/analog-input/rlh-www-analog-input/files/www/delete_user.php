<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Check if the IP is set and not empty
if (isset($_POST['name']) && !empty($_POST['name'])) {
    $name = $_POST['name'];
    
    // Prepare SQL query to delete the IP
    $query = "DELETE FROM snmpv3_user WHERE user_name = '$name'";
    
    if (mysqli_query($con, $query)) {
        echo "User deleted successfully.";
    } else {
        echo "Error: " . mysqli_error($con);
    }
}
mysqli_close($con);
?>
