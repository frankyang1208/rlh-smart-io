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
    $updated_status = $_POST['load_control_radio']; // *** name of input or input group
    
    $sql = "TRUNCATE TABLE event_log"; // *** clear the event_log table
    if (mysqli_query($con, $sql)) {
        $_SESSION['success_message_event_log'] = 'You successfully cleared the event log.'; // *** success message
        $_SESSION['error_message_event_log'] = ''; // *** clear the error message because it was successful
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
}
else {
	// Could not get the data that should have been sent.
	$_SESSION['error_message_event_log'] = 'Clearing the event log was not successful. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_event_log'] = ''; // *** success message is reset since this was a failure
    mysqli_close($con);
    header('Location: ../../event-log.php'); // *** redirect back to page and show error message
	exit();
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: The event log was cleared')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

mysqli_close($con);
header('Location: ../../event-log.php'); // *** redirect back to page and show success message
?>