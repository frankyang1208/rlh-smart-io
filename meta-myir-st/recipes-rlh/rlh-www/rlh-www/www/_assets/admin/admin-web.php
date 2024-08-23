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
if (isset($_POST['submit']) ) { // the form was actually submitted
    
    // first checkbox
    if ( isset($_POST['web_checkbox1']) && isset($_POST['web_checkbox1_data']) ) { // *** name of the checkbox & checkbox data field
        $checkbox_data1 = $_POST['web_checkbox1_data'];
        $sql = "UPDATE web SET http = 1, http_port = $checkbox_data1"; // *** table, column to update (the check box is checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else {
        $sql = "UPDATE web SET http = 0"; // // *** table, column to update (the check box is not checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }

    // second checkbox
    if ( isset($_POST['web_checkbox2']) && isset($_POST['web_checkbox2_data']) ) { // *** name of the checkbox
        $checkbox_data2 = $_POST['web_checkbox2_data'];
        $sql = "UPDATE web SET https = 1, https_port = $checkbox_data2"; // *** table, column to update (the check box is checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else {
        $sql = "UPDATE web SET https = 0"; // // *** table, column to update (the check box is not checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }

    // third checkbox
    if ( isset($_POST['web_checkbox3']) ) { // *** name of the checkbox
        $sql = "UPDATE web SET autoout = 1"; // *** table, column to update (the check box is checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else {
        $sql = "UPDATE web SET autoout = 0"; // // *** table, column to update (the check box is not checked)
        if ( mysqli_query($con, $sql) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // the settings have changed so we tell the db and we prepare messaging
    $sql2 = "UPDATE updated SET web = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql2) ) {
        
        // set counter and provide default message
        $x = 0;
        $_SESSION['success_message_web'] = 'You successfully updated the web configuration.'; // *** success message
        $_SESSION['error_message_web'] = ''; // *** clear the error message because it was successful
        
        // message for first error
        if ( isset($_POST['web_checkbox1']) && $checkbox_data1 == '' ) {
            $x = $x + 1; // error counter
            $_SESSION['error_message_web'] = 'Not all changes were made, because you did not specify an HTTP port. The previous values are being shown for reference.'; // add an error message to the success message
            $_SESSION['success_message_web'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
        }
        
        // message for second error
        if ( isset($_POST['web_checkbox2']) && $checkbox_data2 == '' ) {
            $x = $x + 1;
            $_SESSION['error_message_web'] = 'Not all changes were made, because you did not specify an HTTPS port. The previous values are being shown for reference.'; // add an error message to the success message
            $_SESSION['success_message_web'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
        }
        
        // message if there are two errors
        if ( $x == 2 ) {
            $_SESSION['error_message_web'] = 'Not all changes were made, because you did not specify an HTTP and HTTPS port. The previous values are being shown for reference.'; // add an error message to the success message
            $_SESSION['success_message_web'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
        }
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Web page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../web.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>