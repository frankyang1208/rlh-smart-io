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
    
    // variables
    $time_zone = $_POST['time_zone']; // *** this is the time zone from the dropdown
    $date_time_custom_1 = addcslashes($_POST['date_time_custom_1'], "'"); // *** this is the first custom info field
    $date_time_custom_2 = addcslashes($_POST['date_time_custom_2'], "'"); // *** this is the first custom info field
    
    // dropdown
    $sql = "UPDATE ntp SET zone = '$time_zone'";
    $sql2 = "UPDATE updated SET ntp = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // checkbox is checked
    if ( isset($_POST['date_time_checkbox']) ) { // *** name of the checkbox
        
        // are either of the two data inputs empty
        if ( $date_time_custom_1 == '' || $date_time_custom_2 == '' ) {
            $_SESSION['error_message_date_time'] = 'Not all changes were made because you did not specify a primary and secondary server.'; // add an error message to the success message
            $_SESSION['success_message_date_time'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
        }
        else {
            $sql = "UPDATE ntp SET sync = 1, primary_ntpserver = '$date_time_custom_1', secondary_ntpserver = '$date_time_custom_2'"; // *** table, column to update (the check box is checked)
            $sql2 = "UPDATE updated SET ntp = 1"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                $_SESSION['success_message_date_time'] = 'You successfully updated the Date &amp; Time configuration.'; // *** success message
                $_SESSION['error_message_date_time'] = ''; // *** clear the error message because it was successful
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE ntp SET sync = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET ntp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_date_time'] = 'You successfully updated the Date &amp; Time configuration.'; // *** success message
            $_SESSION['error_message_date_time'] = ''; // *** clear the error message because it was successful
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Date and Time page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../date-time.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>