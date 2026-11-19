<?php
header('Content-Type: application/json');

$logFile = '/var/log/mqtt_app.log';
$logContent = '';

if (file_exists($logFile) && is_readable($logFile)) {
    $logContent = file_get_contents($logFile);
    if ($logContent === false) {
        $logContent = ''; // fallback if read fails
    }
}

// Always return a success response with the log content (empty if missing)
echo json_encode(["log" => htmlspecialchars($logContent)]);
?>