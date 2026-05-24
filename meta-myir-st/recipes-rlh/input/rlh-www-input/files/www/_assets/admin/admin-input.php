<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Get IDs from POST
$channel_display = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
$input_id = isset($_POST['input_id']) ? (int)$_POST['input_id'] : 0;

// Validate display channel (1-24)
if ($channel_display < 1 || $channel_display > 12) {
    $_SESSION['error_message_input'] = "Invalid channel number.";
    header("Location: ../../input-config.php?ch=$channel_display");
    exit();
}

// Validate input_id (should be 0-23)
if ($input_id < 0 || $input_id > 11) {
    $_SESSION['error_message_input'] = "Invalid input ID.";
    header("Location: ../../input-config.php?ch=$channel_display");
    exit();
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    // If there is an error with the connection, stop the script and display the error.
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) {
    
    // variables
    $input_name = addcslashes($_POST['input_name'], "'");
    $input_description = addcslashes($_POST['input_description'], "'");
    
    // Process checkboxes
    $pair = isset($_POST['input_pair']) ? 1 : 0;
    $email = isset($_POST['input_email']) ? 1 : 0;
    $trap = isset($_POST['input_trap']) ? 1 : 0;
    $invert = isset($_POST['input_invert']) ? 1 : 0;
    
    // Update input table using input_id (0-23)
    $sql = "UPDATE input SET 
            name = '$input_name', 
            note = '$input_description',
            pair = $pair,
            email = $email,
            trap = $trap,
            invert = $invert
            WHERE id = $input_id";
    
    // Update updated table
    $sql2 = "UPDATE updated SET input = 1";
    
    // Insert event log using display channel for user-friendly message
    $log_text = "System: Configuration change submitted from web interface Input " . $channel_display . " configuration page";
    $sql3 = "INSERT INTO event_log (log_text) VALUES ('$log_text')";
    
    // Delete old log entries (keep last 150)
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
    
    // Execute all queries
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) {
        $_SESSION['success_message_input'] = 'You successfully updated Input ' . $channel_display . '.';
        $_SESSION['error_message_input'] = '';
    } else {
        $_SESSION['error_message_input'] = 'Error updating Input ' . $channel_display . '.';
        echo "ERROR: Was not able to execute queries. " . mysqli_error($con);
    }
    
    mysqli_close($con);
    
    // Redirect back using display channel
    header('Location: ../../input-config.php?ch=' . $channel_display);
    exit();
    
} else {
    // Could not get the data that should have been sent.
    $_SESSION['error_message_input'] = 'Your update failed. Please reload the page and try again.';
    $_SESSION['success_message_input'] = '';
    header('Location: ../../input-config.php?ch=' . $channel_display);
    exit();
}

mysqli_close($con);
?>