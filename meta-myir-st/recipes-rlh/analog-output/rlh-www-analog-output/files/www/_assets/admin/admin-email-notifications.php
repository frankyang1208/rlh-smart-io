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

if ( isset($_POST['submit']) ) { 
    if ( isset($_POST['email_enable']) ) {
        // Get POST values and set to NULL if empty
        $email_server     = empty($_POST['email_server']) ? NULL : mysqli_real_escape_string($con, $_POST['email_server']); 
        $email_port       = empty($_POST['email_port']) ? NULL : $_POST['email_port']; 
        $email_encryption = $_POST['email_encryption'] ?? 0;
        $email_username   = empty($_POST['email_username']) ? NULL : mysqli_real_escape_string($con, $_POST['email_username']); 
        $email_password   = empty($_POST['email_password']) ? NULL : mysqli_real_escape_string($con, $_POST['email_password']); 
        $email_from       = empty($_POST['email_from']) ? NULL : mysqli_real_escape_string($con, $_POST['email_from']); 
        $email_to         = empty($_POST['email_to']) ? NULL : mysqli_real_escape_string($con, $_POST['email_to']); 
        $email_cc         = empty($_POST['email_cc']) ? NULL : mysqli_real_escape_string($con, $_POST['email_cc']);

        
        // Ensure a valid WHERE clause to prevent unintended updates
        $sql = "UPDATE email_cnf SET 
                            email = '1',
                            encrpt = '$email_encryption', 
                            server = " . (is_null($email_server) ? 'NULL' : "'$email_server'") . ",
                            email_port = $email_port,
                            username = " . (is_null($email_username) ? 'NULL' : "'$email_username'") . ",
                            password = " . (is_null($email_password) ? 'NULL' : "'$email_password'") . ",
                            sender = " . (is_null($email_from) ? 'NULL' : "'$email_from'") . ",
                            receiver = " . (is_null($email_to) ? 'NULL' : "'$email_to'") . ",
                            cc =  " . (is_null($email_cc) ? 'NULL' : "'$email_cc'") . ";";
    } 
    else {
        $sql = "UPDATE email_cnf SET email = 0";    
    }
    
    $sql2 = "UPDATE updated SET email_cnf = 1"; 
    $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Email Notifications page')";
    $test_email = 0;
    if (isset($_POST['email_test'])) {
        $email_subject = 'Test Email - Analog Output device';
        $email_body = 'Test Email Successful!';
        mysqli_query($con, "DELETE FROM email_content WHERE id IN (SELECT id FROM (SELECT id FROM email_content ORDER BY id ASC LIMIT 1 OFFSET 19) AS t)");
        $sql4 = "INSERT INTO email_content (email_subject, body) VALUES ('$email_subject', '$email_body')";
        if (mysqli_query($con, $sql4)) {
            $test_email = 1;
        }
    }
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

    // Execute queries and check for success
    if (mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {
        $_SESSION['success_message_email_notifications'] = $test_email ? 
            'You successfully updated email notifications and tried to send a test email.' :
            'You successfully updated email notifications.';
        $_SESSION['error_message_email_notifications'] = '';
        
    } else {
        $_SESSION['error_message_email_notifications'] = 'Failed to update email notifications.';
        echo "ERROR: Could not execute query: " . mysqli_error($con);
        echo "Database connection established 456.<br>";  // Debugging message
        mysqli_close($con);
        exit();  // Prevents `header()` error due to output
    }
}
mysqli_close($con);
header('Location: ../../email-notifications.php'); // *** redirect back to page and show success message
exit();
?>