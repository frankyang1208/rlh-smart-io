<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();





// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}



// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) { // *** name of input or input group
    
    $copper_port_speed_select = $_POST['copper_port_speed_select']; 
	$fiber_port_speed_select = $_POST['fiber_port_speed_select']; 
    
    $sql = "UPDATE network SET speed1 = '$copper_port_speed_select', speed2 = '$fiber_port_speed_select';"; // *** table, column to update
    $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // messaging
    $_SESSION['success_message_ethernet_port_speed'] = 'You successfully updated the ports speed.'; // *** success message
    $_SESSION['error_message_ethernet_port_speed'] = ''; // *** clear the error message because it was successful
    
}
else {
	// Could not get the data that should have been sent.
	$_SESSION['error_message_ethernet_port_speed'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_ethernet_port_speed'] = ''; // *** success message is reset since this was a failure
    mysqli_close($con);
    header('Location: ../../ethernet-port-speed.php'); // *** redirect back to page and show error message
	exit();
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Ports Speed page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

mysqli_close($con);
header('Location: ../../ethernet-port-speed.php'); // *** redirect back to page and show error message
?>