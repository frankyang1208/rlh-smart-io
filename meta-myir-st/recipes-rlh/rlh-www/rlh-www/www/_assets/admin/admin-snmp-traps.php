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
    $x = 0;
    $snmp_traps_host_server_1_address = $_POST['snmp_traps_host_server_1_address']; 
    $snmp_traps_host_server_1_port = $_POST['snmp_traps_host_server_1_port']; 
    $snmp_traps_host_server_2_address = $_POST['snmp_traps_host_server_2_address']; 
    $snmp_traps_host_server_2_port = $_POST['snmp_traps_host_server_2_port']; 
    if ($snmp_traps_host_server_1_address == '' && $snmp_traps_host_server_1_address == '') {
        $x = 1;
    }
    if ($x == 0) {
        $sql2 = "UPDATE trap SET 
                        server1 = '$snmp_traps_host_server_1_address', 
                        port1 = $snmp_traps_host_server_1_port, 
                        server2 = '$snmp_traps_host_server_2_address', 
                        port2 = $snmp_traps_host_server_2_port";
    }
        

    if (isset($_POST['snmp_enable_v1v2c'])) {
        $snmp_traps_community_1 = addcslashes($_POST['snmp_traps_community_1'], "'"); 
        $snmp_traps_community_2 = addcslashes($_POST['snmp_traps_community_2'], "'"); 
        if (  $snmp_traps_community_1 == '' ||  $snmp_traps_community_2 == '') {
           $x = 1;
        }  
        if ($x == 0) {
            $sql3 = "UPDATE trap SET 
                                    snmpv2 = 1, 
                                    comm1 = '$snmp_traps_community_1', 
                                    comm2 = '$snmp_traps_community_2'";          
        }
    }
    else {
        $sql3 = "UPDATE trap SET snmpv2 = 0" ;
    }
    
    if (isset($_POST['snmp_enable_v3'])) {
        $snmp_traps_usm_users = addcslashes($_POST['snmp_traps_usm_users'], "'"); 
        $snmp_traps_security_level = $_POST['snmp_traps_security_level']; 

        if ($snmp_traps_usm_users == '') {
            $x = 1;
        }
        
        if ($snmp_traps_security_level == 0) {
            if ($x == 0) {
                $sql4 = "UPDATE trap SET 
                        snmpv3 = 1, 
                        usm = '$snmp_traps_usm_users', 
                        sec_lev = 0";
            }    
        }
        else if ($snmp_traps_security_level == 1) {
            $snmp_traps_auth_algorithm = $_POST['snmp_traps_auth_algorithm']; 
            $snmp_traps_auth_password = addcslashes($_POST['snmp_traps_auth_password'], "'"); 
            if ($snmp_traps_auth_password == '')
                $x = 1;
            if ($x == 0) {
                $sql4 = "UPDATE trap SET 
                        snmpv3 = 1, 
                        usm = '$snmp_traps_usm_users',
                        auth = $snmp_traps_auth_algorithm, 
                        auth_pass = '$snmp_traps_auth_password',                        
                        sec_lev = 1";
            }
        }
        else if ($snmp_traps_security_level == 2) {
            $snmp_traps_auth_algorithm = $_POST['snmp_traps_auth_algorithm']; 
            $snmp_traps_auth_password = addcslashes($_POST['snmp_traps_auth_password'], "'"); 
            $snmp_traps_privacy_algorithm = $_POST['snmp_traps_privacy_algorithm']; 
            $snmp_traps_privacy_password = addcslashes($_POST['snmp_traps_privacy_password'], "'");
            if ($snmp_traps_auth_password == '' ||  $snmp_traps_privacy_password == '')
                $x = 1; 
            if ($x == 0) {
                $sql4 = "UPDATE trap SET 
                        snmpv3 = 1, 
                        usm = '$snmp_traps_usm_users', 
                        auth = $snmp_traps_auth_algorithm, 
                        auth_pass = '$snmp_traps_auth_password', 
                        privacy = $snmp_traps_privacy_algorithm, 
                        pri_pass = '$snmp_traps_privacy_password', 
                        sec_lev = 2";
            }                
        }
    }
    else {
        $sql4 = "UPDATE trap SET snmpv3 = 0";
    }

    if ($x == 0) {
        if ( mysqli_query($con, $sql2)&& mysqli_query($con, $sql3) && mysqli_query($con, $sql4) ) 
        {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
        
        $_SESSION['success_message_snmp_traps'] = 'You successfully updated the SNMP Traps configuration.'; // *** success message
        $_SESSION['error_message_snmp_traps'] = ''; // *** clear the error message because it was successful
    }
    else {
        $_SESSION['error_message_snmp_traps'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
        $_SESSION['success_message_snmp_traps'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP Traps page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}
mysqli_close($con);
header('Location: ../../snmp-traps.php'); // *** redirect back to page and show success message
?>