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
    $eap                      = addcslashes($_POST['cable_eap_method'], "'"); 
    $phase2                   = addcslashes($_POST['cable_phase2_auth'], "'"); 

    $radius_server_ip         = addcslashes($_POST['radius_server_ip'], "'");
    $radius_auth_port         = $_POST['radius_auth_port'];
    $radius_acct_port         = $_POST['radius_acct_port'];
    $radius_shared_secret     = addcslashes($_POST['radius_shared_secret'], "'");
    $nas_identifier           = addcslashes($_POST['nas_identifier'], "'"); 
    $auth_timeout             = $_POST['auth_timeout'];
    $reauth_interval          = $_POST['reauth_interval'];    
    
    $sql_radius= "UPDATE radius_server SET ip = '$radius_server_ip', auth_port = $radius_auth_port, acct_port = $radius_acct_port, shared_key = '$radius_shared_secret', nas_id = '$nas_identifier', auth_timeout = $auth_timeout, reauth_interval = $reauth_interval,eap = '$eap', phase_2 = '$phase2';";
    //$sql_updated = "UPDATE updated SET wap = 1;"; 
    //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) { 
    if (mysqli_query($con, $sql_radius)) {    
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

header('Location: ../../radius.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>