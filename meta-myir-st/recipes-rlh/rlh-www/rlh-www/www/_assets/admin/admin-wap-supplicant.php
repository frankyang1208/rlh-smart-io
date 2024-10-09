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
    //$cable_8021x_enable       = $_POST['cable_8021x_enable']; 
   // echo "$cable_8021x_enable<br>" ;
    $cable_eap_method         = addcslashes($_POST['cable_eap_method'], "'"); 
    $cable_phase2_auth        = addcslashes($_POST['cable_phase2_auth'], "'"); 
    $cable_identity           = addcslashes($_POST['cable_identity'], "'"); 
    $cable_anonymous_identity = addcslashes($_POST['cable_anonymous_identity'], "'"); 
    $cable_passphrase         = addcslashes($_POST['cable_passphrase'], "'");
    //$cable_auth_timeout       = $_POST['cable_auth_timeout'];
    //$cable_auth_interval      = $_POST['cable_auth_interval'];
    
    //$fiber_8021x_enable       = $_POST['fiber_8021x_enable']; 
   // echo "$fiber_8021x_enable<br>";
    $fiber_eap_method         = addcslashes($_POST['fiber_eap_method'], "'");
    $fiber_phase2_auth        = addcslashes($_POST['fiber_phase2_auth'], "'");
    $fiber_identity           = addcslashes($_POST['fiber_identity'], "'"); 
    $fiber_anonymous_identity = addcslashes($_POST['fiber_anonymous_identity'], "'");
    $fiber_passphrase         = addcslashes($_POST['fiber_passphrase'], "'");
    
    
    $radius_server_ip         = addcslashes($_POST['radius_server_ip'], "'");
    $radius_server_port       = $_POST['radius_server_port'];
    $radius_shared_secret     = addcslashes($_POST['radius_shared_secret'], "'");
    $nas_identifier           = addcslashes($_POST['nas_identifier'], "'"); 
    $auth_timeout             = $_POST['auth_timeout'];
    $reauth_interval            = $_POST['reauth_interval'];    
    
    
    if ( isset($_POST['cable_8021x_enable']) ) { // enable of cable
        $sql_cable = "UPDATE wap_supplicant SET enable = 1, eap = '$cable_eap_method', phase_2 = '$cable_phase2_auth', identity = '$cable_identity', anonymous_id = '$cable_anonymous_identity', passphrase = '$cable_passphrase' WHERE id = 1;";
    }
    else {
        $sql_cable = "UPDATE wap_supplicant SET enable = 0 WHERE id = 1;";
    }  

    if ( isset($_POST['fiber_8021x_enable']) ) { // enable fiber   
        $sql_fiber = "UPDATE wap_supplicant SET enable = 1, eap = '$fiber_eap_method', phase_2 = '$fiber_phase2_auth', identity = '$fiber_identity', anonymous_id = '$fiber_anonymous_identity', passphrase = '$fiber_passphrase'  WHERE id = 2;";
    }
    else {
        $sql_cable = "UPDATE wap_supplicant SET enable = 0 WHERE id = 2;";    
    }

    $sql_radius= "UPDATE radius_server SET ip = '$radius_server_ip', port = $radius_server_port, shared_key = '$radius_shared_secret', nas_id = '$nas_identifier', auth_timeout = $auth_timeout, reauth_interval = $reauth_interval;";
    $sql_updated = "UPDATE updated SET wap = 1;"; 

    //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_fiber) && mysqli_query($con, $sql_radius)) {
    if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_fiber) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) {    
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    $_SESSION['success_message_wap'] = 'You successfully updated the 802.1x Authentication configuration.'; // *** success message
    $_SESSION['error_message_wap'] = ''; // *** clear the error message because it was successful
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface 802.1x Authentication Settings page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../8021x.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>