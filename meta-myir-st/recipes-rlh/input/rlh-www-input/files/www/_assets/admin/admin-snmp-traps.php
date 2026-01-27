<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();
echo "ERROR: Was not able to execute";
// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    $x = 0;

    if (isset($_POST['snmp_enable_v1v2c'])) {
        if (isset($_POST['snmp_traps_host_server_1_address'])) {
            $snmp_traps_host_server_1_address = addcslashes($_POST['snmp_traps_host_server_1_address'], "'"); 
        }
        else {
            $snmp_traps_host_server_1_address = NULL;
        }
        if (isset($_POST['snmp_traps_host_server_1_port'])) {
            $snmp_traps_host_server_1_port = $_POST['snmp_traps_host_server_1_port'];
        }
        else {
            $snmp_traps_host_server_1_port = NULL;
        }
        
        if (isset($_POST['snmp_traps_community_1'])) {
            $snmp_traps_community_1 = addcslashes($_POST['snmp_traps_community_1'], "'"); 
        }
        else {
            $snmp_traps_community_1 = NULL;    
        }
        
        if (isset($_POST['snmp_traps_host_server_2_address'])) {
            $snmp_traps_host_server_2_address = addcslashes($_POST['snmp_traps_host_server_2_address'], "'"); 
        }
        else {
            $snmp_traps_host_server_2_address = NULL;
        }
        if (isset($_POST['snmp_traps_host_server_2_port'])) {
            $snmp_traps_host_server_2_port = $_POST['snmp_traps_host_server_2_port'];
        }
        else {
            $snmp_traps_host_server_2_port = NULL;
        }
        
        if (isset($_POST['snmp_traps_community_2'])) {
            $snmp_traps_community_2 = addcslashes($_POST['snmp_traps_community_2'], "'"); 
        }
        else {
            $snmp_traps_community_2 = NULL;    
        }
 
        $sql = "UPDATE trap SET 
            snmpv2 = 1, 
            server1 = " . (empty($snmp_traps_host_server_1_address) ? "NULL" : "'$snmp_traps_host_server_1_address'") . ",
            port1 = " . (empty($snmp_traps_host_server_1_port) ? "NULL" : $snmp_traps_host_server_1_port) . ",
            comm1 = " . (empty($snmp_traps_community_1) ? "NULL" : "'$snmp_traps_community_1'") . ",
            server2 = " . (empty($snmp_traps_host_server_2_address) ? "NULL" : "'$snmp_traps_host_server_2_address'") . ",
            port2 = " . (empty($snmp_traps_host_server_2_port) ? "NULL" : $snmp_traps_host_server_2_port) . ",
            comm2 = " . (empty($snmp_traps_community_2) ? "NULL" : "'$snmp_traps_community_2'") . ";";
    }
    else {
        //$sql = "UPDATE trap SET snmpv2 = 0;" ;
        $sql = "UPDATE trap SET 
                                snmpv2 = 0,  
                                server1 = '',
                                port1 = NULL,
                                server2 = '',
                                port2 = NULL,
                                comm1 = '', 
                                comm2 = '';";
    }
    
    if (isset($_POST['snmp_enable_v3'])) {
        $snmp_traps_usm_users = addcslashes($_POST['snmp_traps_usm_users'], "'"); 
        $snmp_trapv3_host_server = addcslashes($_POST['snmp_trapv3_host_server'], "'"); 
        $snmp_trapv3_port = $_POST['snmp_trapv3_port'];
        $snmp_traps_security_level = $_POST['snmp_traps_security_level']; 
        $snmp_traps_engineid = addcslashes($_POST['snmp_traps_engineid'], "'"); 

        if ($snmp_traps_usm_users == '' || $snmp_trapv3_host_server == '' || $snmp_traps_engineid== '') {
            $x = 1;
        }
        
        if ($x == 0) {
            if ($snmp_traps_security_level == 0) {
                $sql2 = "UPDATE trap SET 
                        snmpv3 = 1, 
                        trapv3server = '$snmp_trapv3_host_server',
                        trapv3port = $snmp_trapv3_port,
                        usm = '$snmp_traps_usm_users', 
                        sec_lev = 0,
                        engineid = '$snmp_traps_engineid'";
            }
            else if ($snmp_traps_security_level == 1) {
                $snmp_traps_auth_algorithm = $_POST['snmp_traps_auth_algorithm']; 
                $snmp_traps_auth_password = addcslashes($_POST['snmp_traps_auth_password'], "'"); 
                if ($snmp_traps_auth_password == '')
                    $x = 1;
                if ($x == 0) {
                    $sql2 = "UPDATE trap SET 
                            snmpv3 = 1, 
                            trapv3server = '$snmp_trapv3_host_server',
                            trapv3port = $snmp_trapv3_port,
                            usm = '$snmp_traps_usm_users',
                            auth = $snmp_traps_auth_algorithm, 
                            auth_pass = '$snmp_traps_auth_password',                        
                            sec_lev = 1,
                            engineid = '$snmp_traps_engineid'";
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
                    $sql2 = "UPDATE trap SET 
                            snmpv3 = 1, 
                            trapv3server = '$snmp_trapv3_host_server',
                            trapv3port = $snmp_trapv3_port,
                            usm = '$snmp_traps_usm_users', 
                            auth = $snmp_traps_auth_algorithm, 
                            auth_pass = '$snmp_traps_auth_password', 
                            privacy = $snmp_traps_privacy_algorithm, 
                            pri_pass = '$snmp_traps_privacy_password', 
                            sec_lev = 2,
                            engineid = '$snmp_traps_engineid'";
                }                
            }
        }
    }
    else {
        //$sql2 = "UPDATE trap SET snmpv3 = 0";
        $sql2 = "UPDATE trap SET 
                            snmpv3 = 0, 
                            trapv3server = '',
                            trapv3port = 162,
                            usm = '', 
                            auth = 0, 
                            auth_pass = '', 
                            privacy = 0, 
                            pri_pass = '', 
                            sec_lev = 0,
                            engineid = ''";
    }
    $sql3 = "UPDATE updated SET snmp = 1";
    if ($x == 0) {
        if ( mysqli_query($con, $sql)&& mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) 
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
        $_SESSION['success_message_snmp_traps'] = ''; // *** success message
    }
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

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