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
    $snmp_enable_v2 = $_POST['snmp_enable_v1v2c']; // *** this is the first checkbox
    $snmp_enable_v3 = $_POST['snmp_enable_v3']; // *** this is the second checkbox
    
    $snmp_traps_host_server_1_address = $_POST['snmp_traps_host_server_1_address']; // *** this is first custom info field
    $snmp_traps_host_server_1_port = $_POST['snmp_traps_host_server_1_port']; // *** this is second custom info fiel
    $snmp_traps_host_server_2_address = $_POST['snmp_traps_host_server_2_address']; // *** this is fourth custom info field
    $snmp_traps_host_server_2_port = $_POST['snmp_traps_host_server_2_port']; // *** this is fifth custom info field
    
    $snmp_traps_community_1 = addcslashes($_POST['snmp_traps_community_1'], "'"); // *** this is first radio custom info field
    $snmp_traps_community_2 = addcslashes($_POST['snmp_traps_community_2'], "'"); // *** this is second radio custom info field
    
    $snmp_traps_usm_users = addcslashes($_POST['snmp_traps_usm_users'], "'"); // *** this is first custom info field
    $snmp_traps_auth_algorithm = $_POST['snmp_traps_auth_algorithm']; // *** this is second custom info fiel
    $snmp_traps_auth_password = addcslashes($_POST['snmp_traps_auth_password'], "'"); // *** this is third custom info field
    $snmp_traps_privacy_algorithm = $_POST['snmp_traps_privacy_algorithm']; // *** this is fourth custom info field
    $snmp_traps_privacy_password = addcslashes($_POST['snmp_traps_privacy_password'], "'"); // *** this is fifth custom info field
    $snmp_traps_security_level = $_POST['snmp_traps_security_level']; // *** this is sixth custom info field
    
    
    // is the data input empty
    $x = 0; // reset the error counter
    if ( $snmp_traps_host_server_1_address == '' || $snmp_traps_host_server_1_port == '' || $snmp_traps_host_server_2_address == '' || $snmp_traps_host_server_2_port == '' ) {
        $x = 1;
    }
    else {
        $sql = "UPDATE trap SET server1 = '$snmp_traps_host_server_1_address', port1 = $snmp_traps_host_server_1_port, server2 = '$snmp_traps_host_server_2_address', port2 = $snmp_traps_host_server_2_port"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET trap = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // first radio is checked and input fields are set
    if ( isset($_POST['snmp_enable_v1v2c']) ) { // *** name of the checkbox
        // is the data input empty
        if ( $snmp_traps_community_1 == '' || $snmp_traps_community_2 == '' ) {
            $x = 1;
        }
        else {
	        $sql = "UPDATE trap SET snmpv2 = 1, comm1 = '$snmp_traps_community_1', comm2 = '$snmp_traps_community_2'"; // *** table, column to update (the radio is checked)
            $sql2 = "UPDATE updated SET trap = 1"; // *** table, column to update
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
        $sql = "UPDATE trap SET snmpv2 = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    if ( isset($_POST['snmp_enable_v3']) ) { // *** name of the checkbox
        // is the data input empty
        if ( $snmp_traps_usm_users == '' || $snmp_traps_auth_algorithm == '' || $snmp_traps_auth_password == '' || $snmp_traps_privacy_algorithm == '' || $snmp_traps_privacy_password == '' || $snmp_traps_security_level == '' ) {
            $x = 1;
        }
        else {
            $sql = "UPDATE trap SET snmpv3 = 1, usm = '$snmp_traps_usm_users', auth = $snmp_traps_auth_algorithm, auth_pass = '$snmp_traps_auth_password', privacy = $snmp_traps_privacy_algorithm, pri_pass = '$snmp_traps_privacy_password', sec_lev = $snmp_traps_security_level"; // *** table, column to update (the radio is checked)
            $sql2 = "UPDATE updated SET trap = 1"; // *** table, column to update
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
        $sql = "UPDATE trap SET snmpv3 = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET trap = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    
    // messaging
    if ($x == 1) {
        $_SESSION['error_message_snmp_traps'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
        $_SESSION['success_message_snmp_traps'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else {
        $_SESSION['success_message_snmp_traps'] = 'You successfully updated the SNMP Traps configuration.'; // *** success message
        $_SESSION['error_message_snmp_traps'] = ''; // *** clear the error message because it was successful
    }
    
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP Traps page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../snmp-traps.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>