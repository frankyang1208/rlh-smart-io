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
    $default_used = 0; // Flag to track if defaults were used
    if (isset($_POST['dnp_enable'])) {
        if (!empty($_POST['dnp_port'])) {
            $dnp_port = intval($_POST['dnp_port']);
        } else {
            $dnp_port = 20000;
            $default_used = 1;
        }
        $dnp_crypto = $_POST['dnp_encryption'];
        if (!empty($_POST['dnp_source'])) {
            $dnp_source = intval($_POST['dnp_source']);
        } else {
            $dnp_source = 1;
            $default_used = 1;
        }
        
        if (!empty($_POST['dnp_destination'])) {
            $dnp_destination = intval($_POST['dnp_destination']);
        } else {
            $dnp_destination = 2;
            $default_used = 1;
        }
        $static_object_type = $_POST['static_object_type'];
        $event_object_type = $_POST['event_object_type'];
        $dnp_object_class = $_POST['dnp_object_class'];
        $dnp_unsolicited_messages = $_POST['dnp_unsolicited_messages'];
        if (!empty($_POST['dnp_timeout'])) {
            $dnp_timeout = intval($_POST['dnp_timeout']);
        } else {
            $dnp_timeout = 5000;
            $default_used = 1;
        }
    
        $sql = "UPDATE dnp SET 
                    link = 1, 
                    dnp_port = $dnp_port, 
                    crypto = '$dnp_crypto', 
                    src_addr = $dnp_source, 
                    dst_addr = $dnp_destination, 
                    static_type = '$static_object_type', 
                    event_type = '$event_object_type', 
                    di = '$dnp_object_class', 
                    unsolicited = '$dnp_unsolicited_messages', 
                    timeout = $dnp_timeout"; 
    
        $sql2 = "UPDATE updated SET dnp = 1"; 
    
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            // Success
        } else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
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
    
    if ($default_used == 1) {
        $default_fields = [];
    
        if (empty($_POST['dnp_port'])) {
            $default_fields[] = "DNP Port (default: 20000)";
        }
        if (empty($_POST['dnp_source'])) {
            $default_fields[] = "Source Address (default: 1)";
        }
        if (empty($_POST['dnp_destination'])) {
            $default_fields[] = "Destination Address (default: 2)";
        }
        if (empty($_POST['dnp_timeout'])) {
            $default_fields[] = "Timeout (default: 5000 ms)";
        }
    
        $default_message = "You successfully updated the DNP configuration. The following fields were set to default: " . implode(", ", $default_fields) . ".";
    
        $_SESSION['success_message_dnp'] = $default_message; // *** success message with default fields info
        $_SESSION['error_message_dnp'] = ''; // *** clear the error message because it was successful
    } else {
        $_SESSION['success_message_dnp'] = 'You successfully updated the DNP configuration.';
        $_SESSION['error_message_dnp'] = '';
    }
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface DNP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../dnp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>