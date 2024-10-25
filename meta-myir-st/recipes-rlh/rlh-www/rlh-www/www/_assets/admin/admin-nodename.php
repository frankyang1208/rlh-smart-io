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
    // the host name custom value cannot be empty
    $copper_node_name = addcslashes($_POST['copper_node_name'], "'"); // *** this is the custom value input
    $fiber_node_name = addcslashes($_POST['fiber_node_name'], "'"); // *** this is the custom value input
    // custom values are not empty, so proceed
    $sql = "UPDATE network SET servername1 = '$copper_node_name', servername2 = '$fiber_node_name'"; // *** table, column to update
    $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
	
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // messaging
    $_SESSION['success_message_nodename'] = 'You successfully updated the Node Name configuration.'; // *** success message
    $_SESSION['error_message_nodename'] = ''; // *** clear the error message because it was successful
}
// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from Node Name page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

mysqli_close($con);
header('Location: ../../node-name.php'); // *** redirect back to page and show success message
?>