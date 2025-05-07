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
    $radius_server_ip         = addcslashes($_POST['radius_server_ip'], "'");
    $radius_shared_secret     = addcslashes($_POST['radius_shared_secret'], "'");
    $nas_identifier           = addcslashes($_POST['nas_identifier'], "'"); 
    $auth_timeout             = $_POST['auth_timeout'];
    $reauth_interval          = $_POST['reauth_interval'];    
    
    $sql= "UPDATE radius_server SET ip = '$radius_server_ip', shared_key = '$radius_shared_secret', nas_id = '$nas_identifier', auth_timeout = $auth_timeout, reauth_interval = $reauth_interval;";
    $sql2 = "UPDATE updated SET radius=1;";
   
    $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface 802.1x Authentication Settings page')";
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

    if (mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {    
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    $_SESSION['success_message_radius'] = 'You successfully updated the 802.1x Authentication configuration.'; 
}


header('Location: ../../radius.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>