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
    if ( isset($_POST['8021x_status']) ) {
        $port               = $_POST['port_8021x'];
        $eap                = addcslashes($_POST['cable_eap_method'], "'"); 
        $phase2             = addcslashes($_POST['cable_phase2_auth'], "'"); 
        $userid             = addcslashes($_POST['user_id'], "'"); 
        $password           = addcslashes($_POST['passphrase'], "'");
        $sql  = "UPDATE auth_8021x SET status = 1, eap = '$eap', inner_auth = '$phase2', user_id = '$userid', user_password = '$password', port= $port;";
        //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) { 
        if (mysqli_query($con, $sql)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else {
        $sql= "UPDATE auth_8021x SET status = 0;";
        //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) { 
        if (mysqli_query($con, $sql)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    $_SESSION['success_message_8021x'] = 'You successfully updated the 802.1x Authentication configuration.'; // *** success message
    $_SESSION['error_message_8021x'] = ''; // *** clear the error message because it was successful
}

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['config'])) { // the form was actually submitted
    if ( isset($_POST['8021x_status']) ) {
        $port               = $_POST['port_8021x'];
        $eap                = addcslashes($_POST['cable_eap_method'], "'"); 
        $phase2             = addcslashes($_POST['cable_phase2_auth'], "'"); 
        $userid             = addcslashes($_POST['user_id'], "'"); 
        $password           = addcslashes($_POST['passphrase'], "'");
        $sql  = "UPDATE auth_8021x SET status = 1, eap = '$eap', inner_auth = '$phase2', user_id = '$userid', user_password = '$password', port = $port;";
        $sql2 = "UPDATE updated SET wpa = 1;"; 
        //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) { 
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else {
        $sql= "UPDATE auth_8021x SET status = 0;";
        $sql2 = "UPDATE updated SET wpa = 0;"; 
        //if ( mysqli_query($con, $sql_cable) && mysqli_query($con, $sql_radius) && mysqli_query($con, $sql_updated)) { 
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    $_SESSION['success_message_8021x'] = 'You successfully updated the 802.1x Authentication configuration.'; // *** success message
    $_SESSION['error_message_8021x'] = ''; // *** clear the error message because it was successful
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Wired 802.1x Authentication Settings page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../auth-8021x.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>