<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();


// Output CSV file path
$file = 'smart_db.csv';

try {
    // Export the entire database using mysqldump
    $command = escapeshellcmd("mysqldump --user={$DATABASE_USER} --password={$DATABASE_PASS} --host={$DATABASE_HOST} --no-create-info --tab=./ {$DATABASE_NAME} 2>&1");
    exec($command, $output, $return_var);

    // Check for errors during mysqldump execution
    if ($return_var !== 0) {
        throw new Exception('Error exporting database: ' . implode("\n", $output));
    }

    // Execute the command
    exec($command, $output, $return_var);

    // Check for errors in mysqldump execution
    if ($return_var !== 0) {
        throw new Exception('Error exporting database: ' . implode("\n", $output));
    }

// Verify that the exported file exists
    if (file_exists($file)) {
        // Serve the file for download
        header('Content-Description: File Transfer');
        header('Content-Type: text/csv');
        header('Content-Disposition: attachment; filename="' . basename($file) . '"');
        header('Expires: 0');
        header('Cache-Control: must-revalidate');
        header('Pragma: public');
        header('Content-Length: ' . filesize($file));

        // Output the file contents
        readfile($file);

        // Clean up: Optionally delete the file after serving
        unlink($file);
        exit;
    } else {
        throw new Exception('Exported file not found.');
    }
} catch (Exception $e) {
    // Handle exceptions and provide feedback
    http_response_code(500);
    echo 'Error: ' . htmlspecialchars($e->getMessage());
}
?>