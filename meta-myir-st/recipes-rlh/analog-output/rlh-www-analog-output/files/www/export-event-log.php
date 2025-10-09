<?php
require '_assets/includes/db-connection-include.php'; // Ensure DB connection is set up

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Set headers to prompt download
header('Content-Type: text/csv; charset=utf-8');
header('Content-Disposition: attachment; filename=analog_output_event_log.csv');
header('Pragma: no-cache');
header('Expires: 0');

// Open output stream
$output = fopen('php://output', 'w');

// Write column headers
fputcsv($output, ['Date/Time', 'Message']);

// Query to get all event logs
$query = "SELECT date_time, log_text FROM event_log ORDER BY id DESC";

if ($result = mysqli_query($con, $query)) {
    while ($row = mysqli_fetch_assoc($result)) {
        // Write each row to the CSV
        fputcsv($output, [$row['date_time'], $row['log_text']]);
    }
    mysqli_free_result($result);
} else {
    // If query fails, output an error row
    fputcsv($output, ['Error fetching data', mysqli_error($con)]);
}

fclose($output);
exit;
?>
