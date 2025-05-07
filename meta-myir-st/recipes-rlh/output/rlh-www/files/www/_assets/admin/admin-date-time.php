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
if (isset($_POST['submit'])) { // the form was actually submitted
    if ( isset($_POST['sync_ntp_server']) ) {
        $time_zone = $_POST['time_zone']; 
        $ntp_server_1 = addcslashes($_POST['date_time_custom_1'], "'"); 
        $ntp_server_2 = addcslashes($_POST['date_time_custom_2'], "'");
        $sync = 1;
        $sql = "UPDATE ntp SET 
                    zone = '$time_zone',
                    sync = 1,
                    primary_ntpserver = '$ntp_server_1',
                    secondary_ntpserver = '$ntp_server_2'";
    }
    else {
        $sql = "UPDATE ntp SET sync = 0";    
    }
    $sql2 = "UPDATE updated SET ntp = 1"; 
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

    $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Date and Time page')";     
    
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {
        $_SESSION['success_message'] = 'You successfully updated Data & time configuration.'; 
        $_SESSION['error_message'] = ''; // *** clear the error message because it was successful
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
    }
}

header('Location: ../../date-time.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>