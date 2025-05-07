<?php
header('Content-Type: application/json');

$logFile = '/var/log/mqtt_app.log';

if (file_exists($logFile)) {
    $logContent = file_get_contents($logFile);
    echo json_encode(["log" => htmlspecialchars($logContent)]);
} else {
    echo json_encode(["error" => "Log file not found"]);
}
?>
