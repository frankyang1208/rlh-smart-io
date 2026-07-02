<?php 
require '../includes/db-connection-include.php'; 

// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// get current values for page
$sql = "SELECT device_type FROM device;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);
$device_type = $row['device_type'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) { // *** name of input or input group
    // variables
    $name = addcslashes($_POST['name'], "'"); // *** this is the custom value input
    $description = addcslashes($_POST['description'], "'"); // *** this is the custom value input
    
    // Handle thresholds as floats
    $threshold_low = !empty($_POST['threshold_low']) ? floatval($_POST['threshold_low']) : ($device_type == 0 ? 4.0 : 0.0);
    $threshold_high = !empty($_POST['threshold_high']) ? floatval($_POST['threshold_high']) : ($device_type == 0 ? 20.0 : 10.0);
    
    $threshold_start = !empty($_POST['threshold_start']) ? $_POST['threshold_start'] : null;
    $threshold_end = !empty($_POST['threshold_end']) ? $_POST['threshold_end'] : null;
    
    // Handle checkboxes
    $pair = isset($_POST['pair']) ? 1 : 0;
    $email = isset($_POST['email']) ? 1 : 0;
    $trap = isset($_POST['trap']) ? 1 : 0;
    $calibration = isset($_POST['calibration']) ? 1 : 0;
    
    // Prepare SQL statement with bound parameters
    $sql = "UPDATE analog_input SET 
                name = ?, 
                note = ?, 
                pair = ?, 
                email = ?, 
                trap = ?, 
                threshold_low = ?, 
                threshold_high = ?, 
                threshold_start = ?, 
                threshold_end = ?, 
                calibration = ? 
                WHERE id = 4";
                
    if ($stmt = mysqli_prepare($con, $sql)) {
        mysqli_stmt_bind_param($stmt, 'ssiiiddsss', $name, $description, $pair, $email, $trap, $threshold_low, $threshold_high, $threshold_start, $threshold_end, $calibration);
        
        if (mysqli_stmt_execute($stmt)) {
            $_SESSION['success_message_input_4'] = 'You successfully updated Analog Input 4.';
            $_SESSION['error_message_input_4'] = '';
        } else {
            $_SESSION['error_message_input_4'] = 'Failed to update Analog Input 4.';
        }
        
        mysqli_stmt_close($stmt);
    } else {
        $_SESSION['error_message_input_4'] = 'Database error: Could not prepare query.';
    } 
    
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
	$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Analog Input 4 configuration page')";
	mysqli_query($con, $sql);
    
    mysqli_close($con);
    header('Location: ../../analog-input-4.php'); // *** redirect back to page and show success message
    exit();
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message_input_4'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_input_4'] = ''; // *** success message is reset since this was a failure
    header('Location: ../../analog-input-4.php'); // *** redirect back to page and show error message
	exit();
}

mysqli_close($con);
?>