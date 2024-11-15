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

if ( isset($_POST['submit'])) { // *** name of input or input group
    $hostname    = addcslashes($_POST['hostname'], "'");
    $boot1   = $_POST['boot1'];
    $ip1     = addcslashes($_POST['ip1'], "'");
    $mask1   = addcslashes($_POST['mask1'], "'");
    $gw1     = addcslashes($_POST['gw1'], "'");
    $pridns1 = addcslashes($_POST['pridns1'], "'");
    //$secdns1 = addcslashes($_POST['secdns1'], "'");

    $boot2   = $_POST['boot2'];
    $ip2     = addcslashes($_POST['ip2'], "'");
    $mask2   = addcslashes($_POST['mask2'], "'");
    $gw2     = addcslashes($_POST['gw2'], "'");
    $pridns2 = addcslashes($_POST['pridns2'], "'");
    //$secdns2 = addcslashes($_POST['secdns2'], "'");    
    
    /***
    $sql = "UPDATE network 
            SET servername1 = '$hostname',
                dhcp1 = $boot1, 
                ip1 = '$ip1', 
                mask1 = '$mask1', 
                gateway1 = '$gw1', 
                primarydns1 = '$pridns1', 
                secondarydns1 = '$secdns1',
                dhcp2 = $boot2, 
                ip2 = '$ip2', 
                mask2 = '$mask2', 
                gateway2 = '$gw2', 
                primarydns2 = '$pridns2', 
                secondarydns2 = '$secdns2'; "; 
                
    ***/
    $sql = "UPDATE network 
            SET servername1 = '$hostname',
                dhcp1 = $boot1, 
                ip1 = '$ip1', 
                mask1 = '$mask1', 
                gateway1 = '$gw1', 
                primarydns1 = '$pridns1', 
                dhcp2 = $boot2, 
                ip2 = '$ip2', 
                mask2 = '$mask2', 
                gateway2 = '$gw2', 
                primarydns2 = '$pridns2';" 
    if ( mysqli_query($con, $sql)) {
       // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    } 
    // messaging
    $_SESSION['success_message_network'] = 'You successfully saved the network configuration.'; // *** success message
    $_SESSION['error_message_network'] = ''; // *** clear the error message because it was successful        
}


if ( isset($_POST['config'])) { // *** name of input or input group
    $hostname    = addcslashes($_POST['hostname'], "'");
    $boot1   = $_POST['boot1'];
    $ip1     = addcslashes($_POST['ip1'], "'");
    $mask1   = addcslashes($_POST['mask1'], "'");
    $gw1     = addcslashes($_POST['gw1'], "'");
    $pridns1 = addcslashes($_POST['pridns1'], "'");
    //$secdns1 = addcslashes($_POST['secdns1'], "'");

    $hostname2    = addcslashes($_POST['hostname2'], "'");
    $boot2   = $_POST['boot2'];
    $ip2     = addcslashes($_POST['ip2'], "'");
    $mask2   = addcslashes($_POST['mask2'], "'");
    $gw2     = addcslashes($_POST['gw2'], "'");
    $pridns2 = addcslashes($_POST['pridns2'], "'");
    //$secdns2 = addcslashes($_POST['secdns2'], "'");    
    
    /***
    $sql = "UPDATE network 
            SET servername1 = '$hostname',
                dhcp1 = $boot1, 
                ip1 = '$ip1', 
                mask1 = '$mask1', 
                gateway1 = '$gw1', 
                primarydns1 = '$pridns1', 
                secondarydns1 = '$secdns1',
                dhcp2 = $boot2, 
                ip2 = '$ip2', 
                mask2 = '$mask2', 
                gateway2 = '$gw2', 
                primarydns2 = '$pridns2', 
                secondarydns2 = '$secdns2'; ";  
    ***/            
    $sql = "UPDATE network 
            SET servername1 = '$hostname',
                dhcp1 = $boot1, 
                ip1 = '$ip1', 
                mask1 = '$mask1', 
                gateway1 = '$gw1', 
                primarydns1 = '$pridns1', 
                dhcp2 = $boot2, 
                ip2 = '$ip2', 
                mask2 = '$mask2', 
                gateway2 = '$gw2', 
                primarydns2 = '$pridns2';" 
    $sql2 = "UPDATE updated SET network=1;";  
    
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sq2)) {
       // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    } 
    // messaging
    $_SESSION['success_message_network'] = 'You successfully configured the network.'; // *** success message
    $_SESSION['error_message_network'] = ''; // *** clear the error message because it was successful
}


// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Network page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

mysqli_close($con);
header('Location: ../../network.php'); // *** redirect back to page and show success message
?>