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
    if ( isset($_POST['enable_8021x']) ) {
        if ( isset($_POST['wired_port_8021x']) )
            $port1 = 1;
        else 
            $port1 = 0;
        if ( isset($_POST['fiber_port_8021x']) )
            $port2 = 1;
        else 
            $port2 = 0;
        $eap         = addcslashes($_POST['cable_eap_method'], "'"); 
        $phase2      = addcslashes($_POST['cable_phase2_auth'], "'"); 
        $userid      = addcslashes($_POST['user_id'], "'"); 
        $password    = addcslashes($_POST['passphrase'], "'");
        $sql  = "UPDATE auth_8021x SET 
                        enable = 1, 
                        eap = '$eap', 
                        inner_auth = '$phase2', 
                        user_id = '$userid', 
                        user_password = '$password', 
                        port1 = $port1,
                        port2 = $port2;";
        $sql2 = "UPDATE updated SET wpa=1;";
        $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Wired 802.1x Security page')";

        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
        $_SESSION['display_after_apply'] = 'CONNECTING';
    }
    else {
        $sql  = "UPDATE auth_8021x SET enable = 0;";
        $sql2 = "UPDATE updated SET wpa=1;";
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {    
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
        unset($_SESSION['display_after_apply']);
    }
    $_SESSION['success_message_8021x'] = 'You successfully updated the 802.1x Authentication configuration.'; // *** success message
    
}

header('Location: ../../auth-8021x.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>