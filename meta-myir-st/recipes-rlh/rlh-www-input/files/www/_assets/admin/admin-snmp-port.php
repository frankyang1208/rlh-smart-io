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

// get current values for page and CURRENT STATUS
$sql = "SELECT * FROM snmp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$pre_snmp_port = $row['snmp_port'];
$pre_enable_snmp_v1v2 = $row['snmpv2'];
$pre_enable_snmp_v3 = $row['snmpv3'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    
    // variables
    $snmp_port = $_POST['snmp_port']; // *** this is first custom info field
    $x = 0; // initially set as no error
    
    // first checkbox is checked
    if ( isset($_POST['snmp_enable_v1v2c']) ) { // *** name of the checkbox
       $snmpv2 = 1;
    }
    else {
       $snmpv2 = 0; 
    }
    
    // second checkbox is checked
    if ( isset($_POST['snmp_enable_v3']) ) { // *** name of the checkbox
        $snmpv3 = 1;  
    }
    // checkbox is not checked
    else {
        $snmpv3 = 0;
    }
    
    if ($pre_snmp_port ==$snmp_port &&  $pre_enable_snmp_v1v2 == $snmpv2 && $pre_enable_snmp_v3 == $snmpv3) 
    {
        $_SESSION['error_message_snmp'] = 'No changes were made because the submitted data is the same as the existing configuration'; // *** clear the error message because it was successful    
    }
    else 
    {
        $sql = "UPDATE snmp SET snmpv2=$snmpv2, snmpv3 = $snmpv3, snmp_port=$snmp_port;"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
        
        $_SESSION['success_message_snmp'] = 'You successfully updated the SNMP configuration.'; // *** success message
        $_SESSION['error_message_snmp'] = ''; // *** clear the error message because it was successful
    }
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

header('Location: ../../snmp-port.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>