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
    $dnp_port = $_POST['dnp_port']; 
    
    $dnp_crypto = $_POST['dnp_encryption']; 
    
    $dnp_source = $_POST['dnp_source']; 
    $dnp_destination = $_POST['dnp_destination']; 
    
    $dnp_unsolicited_messages = $_POST['dnp_unsolicited_messages']; 
    
    $dnp_timeout = $_POST['dnp_timeout']; 
    
    //$dnp_sync_time = $_POST['dnp_sync_time']; 
    
    // first checkbox is checked and first input field is set
    if ( isset($_POST['dnp_enable']) ) { // *** name of the checkbox
      $sql = "UPDATE dnp SET 
                        link = 1, 
                        dnp_port = $dnp_port, 
                        crypto = $dnp_crypto, 
                        src_addr = $dnp_source, 
                        dst_addr = $dnp_destination, 
                        unsolicited = $dnp_unsolicited_messages, 
                        timeout = $dnp_timeout
                        "; 
      $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
      if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
          // nothing
      }
      else {
          echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
      }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE dnp SET link = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET dnp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
    
    $_SESSION['success_message_dnp'] = 'You successfully updated the DNP configuration.'; // *** success message
    $_SESSION['error_message_dnp'] = ''; // *** clear the error message because it was successful
}

mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface DNP page')";

if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

header('Location: ../../dnp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>