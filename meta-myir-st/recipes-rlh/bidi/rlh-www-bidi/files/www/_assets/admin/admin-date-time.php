<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Connect to DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

if (isset($_POST['submit'])) {

    $time_mode = $_POST['time_mode'] ?? 'ntp';
    $time_zone = $_POST['time_zone'] ?? 0;

    if ($time_mode === 'ntp') {
        $ntp_server_1 = addcslashes($_POST['date_time_custom_1'] ?? '', "'");
        $ntp_server_2 = addcslashes($_POST['date_time_custom_2'] ?? '', "'");
        $sync = 1;

        $sql = "UPDATE ntp SET 
                    zone = '$time_zone',
                    sync = $sync,
                    primary_ntpserver = '$ntp_server_1',
                    secondary_ntpserver = '$ntp_server_2'";

    } else {  // manual mode

        $manual_date = $_POST['manual_date'] ?? '';
        $manual_time = $_POST['manual_time'] ?? '';

        // Combine manual date and time into a timestamp string
        $manual_datetime = $manual_date . ' ' . $manual_time . ':00';

        // Set sync=0 (manual mode)
        $sync = 0;

        // Update zone, sync, manual_date, and manual_time in DB
        $sql = "UPDATE ntp SET 
                    zone = '$time_zone',
                    sync = $sync,
                    manual_date = '$manual_date',
                    manual_time = '$manual_time'";

        // Optionally store manual datetime somewhere? (Your system may require additional handling)

        // If you want to store manual date/time, you need to add columns for them in your table and update here
        // For now, we'll just update zone and sync flag

        // Note: applying manual datetime to system time must be handled outside this DB update,
        // e.g., via a cron job or another script triggered on save.

    }

    // Mark update flag
    $sql2 = "UPDATE updated SET ntp = 1"; 

    // Log the change
    $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Date and Time page')";

    // Cleanup old logs, keep last 150 entries
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

    if (mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {
        $_SESSION['success_message'] = 'You successfully updated Date & Time configuration.'; 
        $_SESSION['error_message'] = '';
    } else {
        $_SESSION['error_message'] = 'Error updating Date & Time: ' . mysqli_error($con);
    }
}

header('Location: ../../date-time.php');
mysqli_close($con);
?>
