<?php 
require '../includes/db-connection-include.php'; 

session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get device type for default threshold values
$sql = "SELECT device_type FROM device;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);
$device_type = $row['device_type'] ?? 0;

// Now we check if the data was submitted
if (isset($_POST['submit'])) {
    // Get channel info from hidden fields
    $channel_display = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
    $analog_id = isset($_POST['analog_id']) ? (int)$_POST['analog_id'] : 1;

    // Sanitize inputs
    $name = addcslashes($_POST['name'], "'");
    $description = addcslashes($_POST['description'], "'");
    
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
    
    // Prepare SQL statement with bound parameters – update the row with the given ID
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
            WHERE id = ?";
                
    if ($stmt = mysqli_prepare($con, $sql)) {
        // Bind: s=string, i=integer, d=double, s for dates too
        mysqli_stmt_bind_param($stmt, 'ssiiiddsssi', 
            $name, 
            $description, 
            $pair, 
            $email, 
            $trap, 
            $threshold_low, 
            $threshold_high, 
            $threshold_start, 
            $threshold_end, 
            $calibration,
            $analog_id
        );
        
        if (mysqli_stmt_execute($stmt)) {
            $_SESSION['success_message_analog'] = "You successfully updated Analog Input {$channel_display}.";
            $_SESSION['error_message_analog'] = '';
        } else {
            $_SESSION['error_message_analog'] = "Failed to update Analog Input {$channel_display}.";
            $_SESSION['success_message_analog'] = '';
        }
        
        mysqli_stmt_close($stmt);
    } else {
        $_SESSION['error_message_analog'] = 'Database error: Could not prepare query.';
        $_SESSION['success_message_analog'] = '';
    } 
    
    // Trim event log
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
    $log_text = "System: Configuration change submitted from web interface Analog Input {$channel_display} configuration page";
    mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('" . mysqli_real_escape_string($con, $log_text) . "')");
    
    mysqli_close($con);
    // Redirect back to the same analog input page with the correct channel
    header("Location: ../../analog-input-config.php?ch={$channel_display}");
    exit();
} else {
    // Not submitted – redirect back with error
    $_SESSION['error_message_analog'] = 'Your update failed. Please reload the page and try again.';
    $_SESSION['success_message_analog'] = '';
    // Try to get the channel from referrer or default
    $channel_display = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
    header("Location: ../../analog-input-config.php?ch={$channel_display}");
    exit();
}

mysqli_close($con);
?>