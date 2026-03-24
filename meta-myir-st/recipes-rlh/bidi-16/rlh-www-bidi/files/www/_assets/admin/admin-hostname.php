<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current hostname
$sql = "SELECT * FROM device_hosts FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);
$pre_hostname = $row['name'];

if (isset($_POST['submit'])) {
    $hostname = trim($_POST['hostname']);

    // Validate hostname: only letters, numbers, and hyphens allowed
    if (!preg_match('/^[a-zA-Z0-9-]+$/', $hostname)) {
        $_SESSION['error_message_host'] = 'Invalid hostname. Use only letters, numbers, and hyphens. Do not use underscores or special characters.';
        $_SESSION['success_message_host'] = '';
    } elseif ($pre_hostname === $hostname) {
        $_SESSION['error_message_host'] = 'No changes were made because the submitted data is the same as the existing configuration.';
        $_SESSION['success_message_host'] = '';
    } else {
        // Sanitize for SQL (basic escaping, consider prepared statements in production)
        $hostname_safe = mysqli_real_escape_string($con, $hostname);

        $sql_update = "UPDATE device_hosts SET name = '$hostname_safe';";
        $sql_flag = "UPDATE updated SET hostname = 1;";
        $sql_log = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Hostname page')";
        $sql_clean = "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)";

        if (
            mysqli_query($con, $sql_update) &&
            mysqli_query($con, $sql_flag) &&
            mysqli_query($con, $sql_log)
        ) {
            mysqli_query($con, $sql_clean);
            $_SESSION['success_message_host'] = 'You successfully saved the host name configuration.';
            $_SESSION['error_message_host'] = '';
        } else {
            $_SESSION['error_message_host'] = 'Database error occurred. Please try again.';
            $_SESSION['success_message_host'] = '';
        }
    }
}

mysqli_close($con);
header('Location: ../../network-hostname.php');
exit();
?>
