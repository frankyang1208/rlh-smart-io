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

// get current values for page
$sql = "SELECT * FROM device_hosts FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$pre_hostname = $row['name'];


if ( isset($_POST['submit'])) { // *** name of input or input group
    $hostname    = addcslashes($_POST['hostname'], "'");
    
    if ($pre_hostname ==  $hostname) 
    { 
        $_SESSION['error_message_host'] = 'No changes were made because the submitted data is the same as the existing configuration';     
        $_SESSION['success_message_host'] = '';
    }
    else {
        $sql = "UPDATE device_hosts SET name = '$hostname';";
        $sql2 = "UPDATE updated SET hostname = 1;";
        mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

        $sql3= "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Hostname page')";
                   
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) {
           // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        } 
        // messaging
        $_SESSION['success_message_host'] = 'You successfully saved the host name configuration.'; // *** success message
        $_SESSION['error_message_host'] = ''; // *** clear the error message because it was successful
    }        
}

mysqli_close($con);
header('Location: ../../network-hostname.php'); // *** redirect back to page and show success message
?>