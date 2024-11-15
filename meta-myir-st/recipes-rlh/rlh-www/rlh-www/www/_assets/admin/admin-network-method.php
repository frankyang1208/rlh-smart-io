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

if ( isset($_POST['submit'])) { // *** name of input or input group
    $method   = $_POST['enable_ipv4_8021x'];

    $sql = "UPDATE network SET method = $method;";
    // a configuration change was logged
    $sql2= "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Network Method page')";
    
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
       // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    } 
    // messaging
    $_SESSION['success_message_network'] = 'You successfully saved the network method configuration.'; // *** success message
    $_SESSION['error_message_network'] = ''; // *** clear the error message because it was successful        
}

mysqli_close($con);
header('Location: ../../network-method.php'); // *** redirect back to page and show success message
?>