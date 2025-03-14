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
    
    // variables
    $email_notifications_server = $_POST['email_notifications_server']; // *** this is the custom value input
    $email_notifications_port = $_POST['email_notifications_port']; // *** this is the custom value input
    
    $updated_status1 = $_POST['email_notifications_encryption']; // *** name of input or input group
    
    $email_notifications_username = addcslashes($_POST['email_notifications_username'], "'"); // *** this is the custom value input
    $email_notifications_password = addcslashes($_POST['email_notifications_password'], "'"); // *** this is the custom value input
    $email_notifications_from = $_POST['email_notifications_from']; // *** this is the custom value input
    $email_notifications_to = $_POST['email_notifications_to']; // *** this is the custom value input
    $email_notifications_cc = $_POST['email_notifications_cc']; // *** this is the custom value input
    
    // input field 1 & 2
    $sql = "UPDATE email_cnf SET server = '$email_notifications_server', email_port = $email_notifications_port"; // *** table, column to update
    $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
        $_SESSION['error_message_email_notifications'] = ''; // *** clear the error message because it was successful
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // option 1
    if ( $updated_status1 == 0 ) { // *** set to possible value
        $sql = "UPDATE email_cnf SET encrpt = 0"; // *** table, column to update
        $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
            $_SESSION['error_message_email_notifications'] = ''; // *** clear the error message because it was successful
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // option 2
    if ( $updated_status1 == 1 ) { // *** set to possible value
        $sql = "UPDATE email_cnf SET encrpt = 1"; // *** table, column to update
        $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
            $_SESSION['error_message_email_notifications'] = ''; // *** clear the error message because it was successful
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // input field 3 through 6
    $sql = "UPDATE email_cnf SET username = '$email_notifications_username', password = '$email_notifications_password', sender = '$email_notifications_from', receiver = '$email_notifications_to', cc = '$email_notifications_cc'"; // *** table, column to update
    $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
        $_SESSION['error_message_email_notifications'] = ''; // *** clear the error message because it was successful
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // checkbox 1
    if ( isset($_POST['email_notifications_enable']) ) {
        if ( $email_notifications_server == '' || $email_notifications_port == '' || $email_notifications_username == '' || $email_notifications_password == '' || $email_notifications_from == '' || $email_notifications_to == '' ) {
            $sql = "UPDATE email_cnf SET email = 0, onsave = 0"; // *** table, column to update
            $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
            $_SESSION['error_message_email_notifications'] = 'Not all changes were made because you did not specify one or more required values. The previous values are being shown for reference.'; // *** error message
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
        else {
            $sql = "UPDATE email_cnf SET email = 1"; // *** table, column to update
            $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
    }
    else {
        $sql = "UPDATE email_cnf SET email = 0"; // *** table, column to update
        $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // checkbox 2
    if ( isset($_POST['email_notifications_send_test']) ) {
        if ( $email_notifications_server == '' || $email_notifications_port == '' || $email_notifications_username == '' || $email_notifications_password == '' || $email_notifications_from == '' || $email_notifications_to == '' ) {
            $sql = "UPDATE email_cnf SET email = 0, onsave = 0"; // *** table, column to update
            $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
            $_SESSION['error_message_email_notifications'] = 'Not all changes were made because you did not specify one or more required values. The previous values are being shown for reference.'; // *** error message
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
        else {
	        $email_subject = 'Test Email - Output device';
	        $email_body = 'Test Email Successful!';
            $sql = "UPDATE email_cnf SET onsave = 1"; // *** table, column to update
            $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
            $sql3 = "INSERT email_content SET email_subject = '$email_subject', body = '$email_body'"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) {
                $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.<br>And a test email was sent.'; // *** success message
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
    }
    else {
        $sql = "UPDATE email_cnf SET onsave = 0"; // *** table, column to update
        $sql2 = "UPDATE updated SET email_cnf = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_email_notifications'] = 'You successfully updated email notifications.'; // *** success message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    // everything was successful
    // a configuration change was logged
	$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Email Notifications page')";
	if (mysqli_query($con, $sql)) {
	    // nothing
	}
	else {
	    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
	}
    
    mysqli_close($con);
    header('Location: ../../email-notifications.php'); // *** redirect back to page and show success message
    exit();
    
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message_email_notifications'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_email_notifications'] = ''; // *** success message is reset since this was a failure
    header('Location: ../../email-notifications.php'); // *** redirect back to page and show error message
	exit();
}

mysqli_close($con);
?>