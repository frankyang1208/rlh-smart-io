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
    $snmp_port = $_POST['snmp_port']; // *** this is first custom info field
    $snmp_enable_v1v2c = $_POST['snmp_enable_v1v2c']; // *** this is the first checkbox
    $snmp_enable_v3 = $_POST['snmp_enable_v3']; // *** this is the second checkbox
    
    $x = 0; // initially set as no error
    
    
    // is the port set
    if ( isset($_POST['snmp_port']) ) {
        
        if ( $snmp_port == '') {
            $x = 1; // there are errors
        }
        else {
            $sql = "UPDATE snmp SET snmp_port = $snmp_port"; 
            $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }    
        
    }
    
    // first checkbox is checked
    if ( isset($_POST['snmp_enable_v1v2c']) ) { // *** name of the checkbox
        $sql = "UPDATE snmp SET snmpv2 = 1"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE snmp SET snmpv2 = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // second checkbox is checked
    if ( isset($_POST['snmp_enable_v3']) ) { // *** name of the checkbox
        $sql = "UPDATE snmp SET snmpv3 = 1"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE snmp SET snmpv3 = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // messaging
    if ($x > 0) {
        $_SESSION['error_message_snmp'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
        $_SESSION['success_message_snmp'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else {
        $_SESSION['success_message_snmp'] = 'You successfully updated the SNMP configuration.'; // *** success message
        $_SESSION['error_message_snmp'] = ''; // *** clear the error message because it was successful
    }
    
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../snmp-port.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>