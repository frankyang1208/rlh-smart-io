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
    $sql_max = "SELECT COUNT(*) AS row_count FROM snmpv3_view;";
    $results = mysqli_query($con, $sql_max);
    $row = mysqli_fetch_assoc($results);
    
    $row_count = $row['row_count'];
    if ($row_count > 8) {
        mysqli_close($con);
        $_SESSION['error_message_snmp_v3a'] = 'You have submitted too much views!'; 
        header('Location: ../../snmp-v3-view-config.php'); // *** redirect back to page and show success message
        exit;
    }
    
    // variables
    //$snmp_view_name = addcslashes($_POST['snmp_view_name'], "'");
    $snmp_view_type = $_POST['snmp_view_type'];
    //$snmp_oid = addcslashes($_POST['snmp_oid'], "'");
    
    $snmp_view_name = mysqli_real_escape_string($con, $_POST['snmp_view_name']);
    $snmp_oid = mysqli_real_escape_string($con, $_POST['snmp_oid']);

    
    $x = 0; // initially set as no error
    
    // check if input fields are set
    if ( $snmp_view_name == '' || $snmp_view_type == '' || $snmp_oid == '') {
            $x = 1; // there are errors
        }
    else {
        $sql = "INSERT INTO snmpv3_view (name, type, oid) VALUES ('$snmp_view_name', '$snmp_view_type', '$snmp_oid')";
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    
    // messaging
    if ($x > 0) {
        $_SESSION['error_message_snmp_v3a'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
        $_SESSION['success_message_snmp_v3a'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
    }
    else {
        $_SESSION['success_message_snmp_v3a'] = 'You successfully updated the SNMP configuration.'; // *** success message
        $_SESSION['error_message_snmp_v3a'] = ''; // *** clear the error message because it was successful
    }
    
    
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../snmp-view-config.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>