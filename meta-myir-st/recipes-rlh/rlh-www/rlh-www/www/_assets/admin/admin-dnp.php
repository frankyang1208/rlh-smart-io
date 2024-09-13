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
    $dnp_enable = $_POST['dnp_enable']; 
    $dnp_port = $_POST['dnp_port']; 
    
    $dnp_crypto = $_POST['dnp_encryption']; 
    
    $dnp_source = $_POST['dnp_source']; 
    $dnp_destination = $_POST['dnp_destination']; 
    
    $static_object_type = $_POST['static_object_type'];
    $event_object_type = $_POST['event_object_type'];   
    
    $dnp_object_class = $_POST['dnp_object_class']; 
    $dnp_unsolicited_messages = $_POST['dnp_unsolicited_messages']; 
    
    $dnp_timeout = $_POST['dnp_timeout']; 
    
    $dnp_sync_time = $_POST['dnp_sync_time']; 
    
    // first checkbox is checked and first input field is set
    if ( isset($_POST['dnp_enable']) ) { // *** name of the checkbox
        
        // is the data input empty
        $x = 0; // set the error counter
        if ( $dnp_port == '' ) {
            $x = 1;
        }
        else {
            $sql = "UPDATE dnp SET link = 1, dnp_port = $dnp_port, crypto = $dnp_crypto, src_addr = $dnp_source, dst_addr = $dnp_destination, static_type = $static_object_type, event_type = $event_object_type, di = $dnp_object_class, unsolicited = $dnp_unsolicited_messages, timeout = $dnp_timeout, synctime = $dnp_sync_time"; // *** table, column to update (the check box is checked)
            $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE dnp SET link = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // messaging
    if ($x == 1) {
        $_SESSION['error_message_dnp'] = 'Not all changes were made, because you did not specify the DNP port.'; // add an error message to the success message
        $_SESSION['success_message_dnp'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else {
        $_SESSION['success_message_dnp'] = 'You successfully updated the DNP configuration.'; // *** success message
        $_SESSION['error_message_dnp'] = ''; // *** clear the error message because it was successful
    }
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface DNP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../dnp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>