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

// get current values for page
$sql = "SELECT * FROM pair_o;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$type = $row['type']; // this is the radio
$remote_ip = $row['pairip'];
$remote_port = $row['port'];
$crypto = $row['crypto'];
$alarm = $row['alarm'];


// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    // variables
    if (isset($_POST['system_pairing_enable'])) {
        $enable_pairing = 1; 
        $type = $_POST['system_pairing_radio']; 
        
        if (isset($_POST['system_pairing_remote_ip'])) {
            $remote_ip = $_POST['system_pairing_remote_ip']; 
        }
        
        if (isset($_POST['system_pairing_remote_port'])) {
            $remote_port = $_POST['system_pairing_remote_port']; 
        }
        
        if (isset($_POST['system_pairing_enable_tls'])) { 
            $crypto = 1;
        }
        else 
            $crypto = 0;
    }
    else {
        $enable_pairing = 0;
    }        
        
    if (isset($_POST['activate_system_alarm'])) { 
        $alarm = 1;
    }
    else 
        $alarm = 0;
    
    $sql = "UPDATE pair_o SET 
                link = $enable_pairing, 
                type = $type, 
                pairip = '$remote_ip', 
                port = $remote_port, 
                crypto = $crypto, 
                alarm = $alarm"; 
                
   $sql2 = "UPDATE updated SET pair_o = 1"; 
   // a configuration change was logged
   
   $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface System Pairing page')";
   mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

   if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) {
       $_SESSION['success_message_system_pairing'] = 'You successfully updated the System Pairing configuration.'; // *** success message
       $_SESSION['error_message_system_pairing'] = ''; // *** clear the error message because it was successful
   }
   else {
       echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
   }
   
}

header('Location: ../../system-pairing.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>
