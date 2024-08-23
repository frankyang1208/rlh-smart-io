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
if ( isset($_POST['submit']) ) { // *** name of input or input group
    $port           = $_POST['network_configuration_port']; // *** this is port interface field 
    $updated_status = $_POST['network_radio']; // *** name of input or input group
	
    
    // the host name custom value cannot be empty
    $host_name = addcslashes($_POST['network_configuration_host_name'], "'"); // *** this is the custom value input
    //if ($host_name == '') {
    //    $_SESSION['success_message_network'] = ''; // *** clear the success message because there is an error
    //    $_SESSION['error_message_network'] = 'No changes were made because you did not specify the Host Name. The previous value is being shown for reference.'; // *** error message
    //    mysqli_close($con);
    //    header('Location: ../../network.php'); // *** redirect back to page and show success message
    //    exit(); // we don't need to go any further
    //}

    // option 1 and custom values
    if ( $updated_status == 0 ) { // *** set to possible value
        $network_info_1 = $_POST['network_info_1']; // *** this is the custom value input
        $network_info_2 = $_POST['network_info_2']; // *** this is the custom value input
        $network_info_3 = $_POST['network_info_3']; // *** this is the custom value input
        $network_info_4 = $_POST['network_info_4']; // *** this is the custom value input
        $network_info_5 = $_POST['network_info_5']; // *** this is the custom value input
        
        // one or more of the host values cannot be empty if the first option is chosen
        if ( $network_info_1 == '' || $network_info_2 == '' || $network_info_3 == '' || $network_info_4 == '' || $network_info_5 == '' ) {
            $_SESSION['success_message_network'] = ''; // *** clear the success message because there is an error
            $_SESSION['error_message_network'] = 'No changes were made because you did not specify one or more of the values. The previous values are being shown for reference.'; // *** error message
            mysqli_close($con);
            header('Location: ../../network.php'); // *** redirect back to page and show success message
            exit(); // we don't need to go any further
        }
        if ($port == 0) {
            // custom values are not empty, so proceed
            $sql = "UPDATE network SET port_interface = 0, dhcp1 = 0, servername1 = '$host_name', ip1 = '$network_info_1', masklen1 = '$network_info_2', gateway1 = '$network_info_3', primarydns1 = '$network_info_4', secondarydns1 = '$network_info_5'"; // *** table, column to update
            $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
		}
		else {
			$sql = "UPDATE network SET port_interface = 1, dhcp2 = 0, servername2 = '$host_name', ip2 = '$network_info_1', masklen2 = '$network_info_2', gateway2 = '$network_info_3', primarydns2 = '$network_info_4', secondarydns2 = '$network_info_5'"; // *** table, column to update
            $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
		}
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // option 2
    if ( $updated_status == 1 ) { // *** set to possible value
	    if ($port == 0) {
            $sql  = "UPDATE network SET dhcp1 = 1, servername1 = '$host_name'"; // *** table, column to update
            $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
		}
		else {
            $sql  = "UPDATE network SET dhcp2 = 1, servername2 = '$host_name'"; // *** table, column to update
            $sql2 = "UPDATE updated SET network = 1"; // *** table, column to update
		}
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // messaging
    $_SESSION['success_message_network'] = 'You successfully updated the network configuration.'; // *** success message
    $_SESSION['error_message_network'] = ''; // *** clear the error message because it was successful
    
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message_network'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_network'] = ''; // *** success message is reset since this was a failure
    mysqli_close($con);
    header('Location: ../../network.php'); // *** redirect back to page and show error message
	exit();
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