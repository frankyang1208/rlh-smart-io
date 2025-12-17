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

// Function to validate MAC address format
function validateMAC($mac) {
    // Regular expression for MAC address validation
    // Supports formats: XX:XX:XX:XX:XX:XX or XX-XX-XX-XX-XX-XX
    $macPattern = '/^([0-9A-Fa-f]{2}[:-]){5}([0-9A-Fa-f]{2})$/';
    return preg_match($macPattern, $mac);
}

if ( isset($_POST['config'])) { // *** name of input or input group
    //$portspeed   = (int)$_POST['port_speed_select'];
    $method      = (int)$_POST['enable_8021x'];
    $boot        = (int)$_POST['boot'];
    $ip          = addcslashes($_POST['ip'], "'");
    $mask        = addcslashes($_POST['mask'], "'");
    $gw          = addcslashes($_POST['gw'], "'");
    $dns         = addcslashes($_POST['dns'], "'");
    
    // Handle MAC address if provided and valid
    $macUpdate = "";
    if (isset($_POST['mac']) && !empty($_POST['mac'])) {
        $mac = addcslashes($_POST['mac'], "'");
    
        // Validate MAC address format
        if (validateMAC($mac)) {
            $macUpdate = "mac = '$mac',";
    
            // --- Write MAC to /etc/machine-mac/eth1 using sudo tee ---
            $mac_dir  = "/etc/machine-mac";
            $mac_file = "/etc/machine-mac/eth1";
    
            // Create directory if it does not exist (www-data should have write to this directory or use sudo)
            if (!file_exists($mac_dir)) {
                mkdir($mac_dir, 0755, true);
            }
    
            // Use sudo tee to write MAC
            $cmd = "echo '$mac' | sudo tee $mac_file > /dev/null";
            exec($cmd, $output, $retval);
    
            if ($retval !== 0) {
                $_SESSION['error_message'] = "Failed to write MAC to $mac_file via sudo.";
                mysqli_close($con);
                header('Location: ../../network-eth0.php');
                exit();
            }
    
        } else {
            // Invalid MAC address - set error message and redirect
            $_SESSION['error_message'] = 'Invalid MAC address format. Please use XX:XX:XX:XX:XX:XX or XX-XX-XX-XX-XX-XX format.';
            mysqli_close($con);
            header('Location: ../../network-eth0.php');
            exit();
        }
    }

    
    if ($method == 1) {
        $eap         = addcslashes($_POST['cable_eap_method'], "'"); 
        if ($eap == 'TLS') {
            $userid      = addcslashes($_POST['tls_user_id'], "'"); 
            $pri_pass    = addcslashes($_POST['priv_key_pass'], "'");
            $sql = "UPDATE network SET 
                method = 1,
                $macUpdate
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                priv_pass  = '$pri_pass'
            WHERE id=2;"; 
        }
        else if ($eap == 'TTLS') {
            $userid      = addcslashes($_POST['ttls_user_id'], "'");
            $password    = addcslashes($_POST['ttls_passphrase'], "'");
            $anonymous   = addcslashes($_POST['ttls_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['ttls_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                $macUpdate
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2'
            WHERE id=2;"; 
        }
        else if ($eap == 'PEAP') {
            $userid      = addcslashes($_POST['peap_user_id'], "'"); 
            $password    = addcslashes($_POST['peap_passphrase'], "'");
            $anonymous   = addcslashes($_POST['peap_anonymous_id'], "'"); 
            $phase2      = addcslashes($_POST['peap_phase2_auth'], "'"); 
            $sql = "UPDATE network SET 
                method = 1,
                $macUpdate
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password',
                anonymous  = '$anonymous',
                inner_auth = '$phase2'
            WHERE id=2;"; 
        }
        else if ($eap == 'MD5' || $eap == 'LEAP') {
            $userid      = addcslashes($_POST['md5_user_id'], "'");
            $password    = addcslashes($_POST['md5_passphrase'], "'");  
            $sql = "UPDATE network SET 
                method = 1,
                $macUpdate
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns', 
                eap     = '$eap',
                userid     = '$userid', 
                password   = '$password'
            WHERE id=2;";             
        }
    }
    else {
        $sql = "UPDATE network SET 
                method = 0,
                $macUpdate
                dhcp = $boot, 
                ip   = '$ip', 
                mask = '$mask', 
                gateway = '$gw', 
                dns     = '$dns',
                status_8021x = 'Inactived'
          WHERE id=2;";
    }
    
    // Debug: Uncomment the line below to see the generated SQL
    // echo "SQL: " . $sql . "<br>";
    
    $sql2 = "UPDATE updated SET network_eth1=1;";
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
       // nothing
    }
    else {
        // Use $con instead of $link for error reporting
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        exit(); // Stop execution on SQL error
    } 
    // messaging
    $_SESSION['success_message'] = 'You successfully configured the network for copper port.'; // *** success message
}

mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Network copper port page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

mysqli_close($con);
header('Location: ../../network-eth1.php'); // *** redirect back to page and show success message
exit(); // Always exit after header redirect
?>