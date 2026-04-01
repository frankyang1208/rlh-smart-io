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
if ( isset($_POST['submit1']) && isset($_POST['disable_enable']) ) {
    $updated_status = $_POST['disable_enable'];
    if ( $updated_status == 0 ) {
        $sql = "UPDATE accounts SET enable = 0 WHERE id = 2";
        $sql2 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface')";
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_disable'] = 'You successfully disabled the guest account.';
            $_SESSION['error_message_disable'] = '';
            mysqli_close($con);
            header('Location: ../../user.php');
            exit();
        }
        else {
            echo "ERROR: Could not able to execute $sql. " . mysqli_error($link);
        }
    }
    if ( $updated_status == 1 ) {
        $sql = "UPDATE accounts SET enable = 1 WHERE id = 2";
        $sql2 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface')";
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_disable'] = 'You successfully enabled the guest account.';
            $_SESSION['error_message_disable'] = '';
            mysqli_close($con);
            header('Location: ../../user.php');
            exit();
        }
        else {
            echo "ERROR: Could not able to execute $sql. " . mysqli_error($link);
        }
    }
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message_disable'] = 'Please choose Enable or Disable.';
    $_SESSION['success_message_disable'] = '';
    header('Location: ../../user.php');
	exit();
}

mysqli_close($con);
?>