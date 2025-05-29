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

if ( isset($_POST['save'])) { // *** name of input or input group
    $portspeed   = (int)$_POST['port_speed_select'];
    $method      = (int)$_POST['enable_8021x'];
    $boot        = (int)$_POST['boot'];
    $ip          = addcslashes($_POST['ip'], "'");
    $mask        = addcslashes($_POST['mask'], "'");
    $gw          = addcslashes($_POST['gw'], "'");
    $dns         = addcslashes($_POST['dns'], "'");
    if ($method == 1) {
        $eap         = addcslashes($_POST['cable_eap_method'], "'"); 
        if ($eap == 'TLS') {
            $userid      = addcslashes($_POST['tls_user_id'], "'"); 
            $pri_pass    = addcslashes($_POST['priv_key_pass'], "'");
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                priv_pass  = '$pri_pass',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'TTLS') {
            $userid      = addcslashes($_POST['ttls_user_id'], "'");
            $password    = addcslashes($_POST['ttls_passphrase'], "'");
            $anonymous   = addcslashes($_POST['ttls_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['ttls_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'PEAP') {
            $userid      = addcslashes($_POST['peap_user_id'], "'"); 
            $password    = addcslashes($_POST['peap_passphrase'], "'");
            $anonymous   = addcslashes($_POST['peap_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['peap_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'MD5' || $eap == 'LEAP') {
            $userid      = addcslashes($_POST['md5_user_id'], "'");
            $password    = addcslashes($_POST['md5_passphrase'], "'");  
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                speed      = $portspeed  
            WHERE id=2;";             
        }
    }
    else {
        $sql = "UPDATE network SET 
                method = 0,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns',
                status_8021x = 'Inactived',
                speed   = $portspeed
          WHERE id=2;";
    }

    if ( mysqli_query($con, $sql)) {
       // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    } 
    // messaging
    $_SESSION['success_message_copper'] = 'You successfully saved the network for copper port configuration.'; // *** success message
}


if ( isset($_POST['config'])) { // *** name of input or input group
    $portspeed   = (int)$_POST['port_speed_select'];
    $method      = (int)$_POST['enable_8021x'];
    $boot        = (int)$_POST['boot'];
    $ip          = addcslashes($_POST['ip'], "'");
    $mask        = addcslashes($_POST['mask'], "'");
    $gw          = addcslashes($_POST['gw'], "'");
    $dns         = addcslashes($_POST['dns'], "'");
    if ($method == 1) {
        $eap         = addcslashes($_POST['cable_eap_method'], "'"); 
        if ($eap == 'TLS') {
            $userid      = addcslashes($_POST['tls_user_id'], "'"); 
            $pri_pass    = addcslashes($_POST['priv_key_pass'], "'");
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                priv_pass  = '$pri_pass',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'TTLS') {
            $userid      = addcslashes($_POST['ttls_user_id'], "'");
            $password    = addcslashes($_POST['ttls_passphrase'], "'");
            $anonymous   = addcslashes($_POST['ttls_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['ttls_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'PEAP') {
            $userid      = addcslashes($_POST['peap_user_id'], "'"); 
            $password    = addcslashes($_POST['peap_passphrase'], "'");
            $anonymous   = addcslashes($_POST['peap_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['peap_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2',
                speed      = $portspeed  
            WHERE id=2;"; 
        }
        else if ($eap == 'MD5' || $eap == 'LEAP') {
            $userid      = addcslashes($_POST['md5_user_id'], "'");
            $password    = addcslashes($_POST['md5_passphrase'], "'");  
            $sql = "UPDATE network SET 
                method = 1,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                speed      = $portspeed  
            WHERE id=2;";             
        }
    }
    else {
        $sql = "UPDATE network SET 
                method = 0,
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns',
                status_8021x = 'Inactived',
                speed   = $portspeed
          WHERE id=2;";
    }
    $sql2 = "UPDATE updated SET network_eth1=1;";
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
       // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    } 
    // messaging
    $_SESSION['success_message_copper'] = 'You successfully configured the network for copper port.'; // *** success message
}

mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface network copper port page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

mysqli_close($con);
header('Location: ../../network-eth1.php'); // *** redirect back to page and show success message
?>