<?php
session_start();

// Define the files to be downloaded
$files = [
    '/etc/ssl/certs/ca.crt' => 'ca.crt',
    '/etc/ssl/certs/ca.key' => 'ca.key',
    '/etc/ssl/certs/client.crt' => 'client.crt',
    '/etc/ssl/certs/client.key' => 'client.key',
    '/etc/ssl/certs/server.crt' => 'server.crt',
    '/etc/ssl/certs/server.key' => 'server.key',
    '/etc/mosquitto/broker-server.cnf' => 'broker-server.cnf',
    '/etc/snmp/RLH-INPUT.txt' => 'RLH-INPUT.txt'
];

// Check if a specific file is requested for download
if (isset($_GET['file']) && array_key_exists($_GET['file'], $files)) {
    $file = $_GET['file']; // The file to download
    $filePath = $files[$file]; // Get the file path
    $fullPath = '/etc/ssl/certs/' . $filePath; // Full path to the file
    
    // Check if the file exists
    if (file_exists($fullPath)) {
        // Set the headers for file download
        header('Content-Type: application/octet-stream');
        header('Content-Disposition: attachment; filename="' . basename($fullPath) . '"');
        header('Content-Length: ' . filesize($fullPath));
        header('Pragma: no-cache');
        header('Expires: 0');
        
        // Read the file and output it
        readfile($fullPath);
        exit;
    } else {
        echo "File not found.";
    }
} else {
    // If no file is requested, display the links to download the files
    echo "<h3>Download SSL Certificates:</h3>";
    foreach ($files as $key => $file) {
        echo "<a href='?file=" . $key . "'>" . $file . "</a><br>";
    }
}
?>
