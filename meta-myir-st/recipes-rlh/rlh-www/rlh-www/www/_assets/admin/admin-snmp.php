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
    $snmp_enable_v1v2c = $_POST['snmp_enable_v1v2c']; // *** this is the first checkbox
    
    $snmp_port = $_POST['snmp_port']; // *** this is first custom info fiel
    $snmp_read_community1 = addcslashes($_POST['snmp_read_community1'], "'"); // *** this is second custom info fiel
    $snmp_read_community2 = addcslashes($_POST['snmp_read_community2'], "'"); // *** this is third custom info fiel
    $snmp_write_community1 = addcslashes($_POST['snmp_write_community1'], "'"); // *** this is fourth custom info fiel
    $snmp_write_community2 = addcslashes($_POST['snmp_write_community2'], "'"); // *** this is fifth custom info field
    
    $snmp_enable_v3 = $_POST['snmp_enable_v3']; // *** this is the second checkbox
    
    $snmp_user_name = addcslashes($_POST['snmp_user_name'], "'"); // *** this is first custom info fiel
    $snmp_context_name = addcslashes($_POST['snmp_context_name'], "'"); // *** this is second custom info fiel
    $snmp_auth_algorithm = $_POST['snmp_auth_algorithm']; // *** this is third custom info fiel
    $snmp_auth_password = addcslashes($_POST['snmp_auth_password'], "'"); // *** this is fourth custom info fiel
    $snmp_privacy_algorithm = $_POST['snmp_privacy_algorithm']; // *** this is fifth custom info field
    $snmp_privacy_password = addcslashes($_POST['snmp_privacy_password'], "'"); // *** this is sixth custom info field
    $snmp_security_level = $_POST['snmp_security_level']; // *** this is seventh custom info field
    $x = 0;
    if ( isset($_POST['snmp_port']) ) {
        
        if ( $snmp_port == '') {
            $x = 1;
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
    
    // first checkbox is checked and input fields are set
    if ( isset($_POST['snmp_enable_v1v2c']) ) { // *** name of the checkbox
        // is the data input empty
        if ( $snmp_read_community1 == '' || $snmp_read_community2 == '' || $snmp_write_community1 == '' || $snmp_write_community2 == '' ) {
            $x = 2;
        }
        else {
            $sql = "UPDATE snmp SET snmpv2 = 1, rocom1 = '$snmp_read_community1', rocom2 = '$snmp_read_community2', wrcom1 = '$snmp_write_community1', wrcom2 = '$snmp_write_community2'"; // *** table, column to update (the check box is checked)
            $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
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
        $sql = "UPDATE snmp SET snmpv2 = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // second checkbox is checked and input fields are set
    if ( isset($_POST['snmp_enable_v3']) ) { // *** name of the checkbox
        // is the data input empty
        if ( $snmp_user_name == '' || $snmp_context_name == '' || $snmp_auth_algorithm == '' || $snmp_auth_password == '' || $snmp_privacy_algorithm == '' || $snmp_privacy_password == '' || $snmp_security_level == '') {
        //if ( $snmp_user_name == '' || $snmp_auth_algorithm == '' || $snmp_auth_password == '' || $snmp_privacy_algorithm == '' || $snmp_privacy_password == '' || $snmp_security_level == '') {
        	
            $x = 3;
        }
        else {
            $sql = "UPDATE snmp SET snmpv3 = 1, usm = '$snmp_user_name', context = '$snmp_context_name', auth = $snmp_auth_algorithm, auth_pass = '$snmp_auth_password', privacy = $snmp_privacy_algorithm, pri_pass = '$snmp_privacy_password', sec_lev = $snmp_security_level"; // *** table, column to update (the check box is checked)
            $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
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

header('Location: ../../snmp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>