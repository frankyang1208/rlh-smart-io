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
    
    // variables
    $enable_pairing = $_POST['system_pairing_enable_system_pairing']; // *** this is the first checkbox
    
    $system_pairing_radio = $_POST['system_pairing_radio']; // *** this is the radio pair
    $one_remote_ip = $_POST['system_pairing_remote_ip']; // *** first radio custom info field 1
    $one_remote_port = $_POST['system_pairing_remote_port']; // *** first radio custom info field 2
    
    if (isset($_POST['system_pairing_enable_tls'])) { // *** this is the middle checkbox
        $enable_tls = 1;
    }
    else {
        $enable_tls = 0;
    }
    
    if (isset($_POST['system_pairing_activate_system_alarm'])) { // *** this is the middle checkbox
        $activate_system_alarm = 1;
    }
    else {
        $activate_system_alarm = 0;
    }
    
    
    
    // first checkbox is checked
    if ( isset($_POST['system_pairing_enable_system_pairing']) ) { // *** name of the checkbox
    	  if ( $system_pairing_radio == 0 ) { // *** name of the checkbox
            if ( $one_remote_ip == '' || $one_remote_port == '' ) {
                $_SESSION['error_message_system_pairing'] = 'Changes were not made because you did not specify the Remote IP and Remote Port. The previous settings are all still in place. Recheck all your settings and try again.'; // add an error message to the success message
                $_SESSION['success_message_system_pairing'] = ''; // *** clear the success message
                // we can just leave and close the connection
                header('Location: ../../system-pairing.php'); // *** redirect back to page and show success message
                mysqli_close($con);
            }
            else {
                $sql = "UPDATE pair_i SET link = 1, type = 0, pairip = '$one_remote_ip', port = '$one_remote_port', crypto = '$enable_tls', alarm = '$activate_system_alarm'"; // // *** table, column to update
                $sql2 = "UPDATE updated SET pair_i = 1"; // *** table, column to update
                if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                    $_SESSION['success_message_system_pairing'] = 'You successfully updated the System Pairing configuration.'; // *** success message
                    $_SESSION['error_message_system_pairing'] = ''; // *** clear the error message because it was successful
                }
                else {
                    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
                }
            }
        }
        
    	  if ( $system_pairing_radio == 1 ) { // *** name of the checkbox
                $sql = "UPDATE pair_i SET link = 1, type = 1, pairip = '$one_remote_ip', port = '$one_remote_port', crypto = '$enable_tls', alarm = '$activate_system_alarm'"; // // *** table, column to update
                $sql2 = "UPDATE updated SET pair_i = 1"; // *** table, column to update
                if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                    $_SESSION['success_message_system_pairing'] = 'You successfully updated the System Pairing configuration.'; // *** success message
                    $_SESSION['error_message_system_pairing'] = ''; // *** clear the error message because it was successful
                }
                else {
                    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
                }
        }
    }
    
    
    // first checkbox is not checked - we can submit everything because only the first checkbox matters
    else {
        $sql = "UPDATE pair_i SET link = 0"; // // *** table, column to update
        $sql2 = "UPDATE updated SET pair_i = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_date_time'] = 'You successfully updated the date &amp; time configuration.'; // *** success message
            $_SESSION['error_message_date_time'] = ''; // *** clear the error message because it was successful
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface System Pairing page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../system-pairing.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>
