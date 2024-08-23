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
    $dnp_enable = $_POST['dnp_enable']; // *** this is the first checkbox
    $dnp_port = $_POST['dnp_port']; // *** this is the first custom info field
    
    $dnp_source = $_POST['dnp_source']; // *** this is the second custom info field
    $dnp_destination = $_POST['dnp_destination']; // *** this is the third custom info field
    
    $dnp_object_class = $_POST['dnp_object_class']; // *** this is the second checkbox
    $dnp_unsolicited_messages = $_POST['dnp_unsolicited_messages']; // *** this is the third checkbox
    
    $dnp_sync_time = $_POST['dnp_sync_time']; // *** this is the second checkbox
    $dnp_timeout = $_POST['dnp_timeout']; // *** this is the third checkbox
    
    // first checkbox is checked and first input field is set
    if ( isset($_POST['dnp_enable']) ) { // *** name of the checkbox
        
        // is the data input empty
        $x = 0; // set the error counter
        if ( $dnp_port == '' ) {
            $x = 1;
        }
        else {
            $sql = "UPDATE dnp SET dnp = 1, dnp_port = '$dnp_port'"; // *** table, column to update (the check box is checked)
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
        $sql = "UPDATE dnp SET dnp = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // next two independant input fields
    $sql = "UPDATE dnp SET src_addr = $dnp_source, dst_addr = $dnp_destination"; // *** table, column to update
    $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // checkbox 2
    if ( isset($_POST['dnp_object_class']) ) { // *** name of the checkbox       
        $sql = "UPDATE dnp SET di = 1"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    // checkbox 2 is not checked
    else {
        $sql = "UPDATE dnp SET di = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // checkbox 3
    if ( isset($_POST['dnp_unsolicited_messages']) ) { // *** name of the checkbox       
        $sql = "UPDATE dnp SET unsolicited = 1"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    // checkbox 3 is not checked
    else {
        $sql = "UPDATE dnp SET unsolicited = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // last checkbox is checked and last input field is set
    if ( isset($_POST['dnp_sync_time']) ) { // *** name of the checkbox
        
        // is the data input empty
        if ( $dnp_timeout == '' ) {
            $y = 1;
        }
        else {
            $sql = "UPDATE dnp SET synctime = 1, timeout = '$dnp_timeout'"; // *** table, column to update (the check box is checked)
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
        $sql = "UPDATE dnp SET synctime = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // messaging
    if ( $x == 1 && $y == 1 ) {
        $_SESSION['error_message_dnp'] = 'Not all changes were made, because you did not specify the DNP port and timeout (ms) value.'; // add an error message to the success message
        $_SESSION['success_message_dnp'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else if ($x == 1) {
        $_SESSION['error_message_dnp'] = 'Not all changes were made, because you did not specify the DNP port.'; // add an error message to the success message
        $_SESSION['success_message_dnp'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else if ($y == 1) {
        $_SESSION['error_message_dnp'] = 'Not all changes were made, because you did not specify the timeout (ms) value.'; // add an error message to the success message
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