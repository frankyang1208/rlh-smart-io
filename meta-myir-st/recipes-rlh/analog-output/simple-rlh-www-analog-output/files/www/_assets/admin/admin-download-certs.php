<?php
session_start();

// Define the files to be downloaded with full source path
$files = [
    'ca.crt' => '/etc/ssl/certs/ca.crt',
    'ca.key' => '/etc/ssl/certs/ca.key',
    'client.crt' => '/etc/ssl/certs/client.crt',
    'client.key' => '/etc/ssl/certs/client.key',
    'server.crt' => '/etc/ssl/certs/server.crt',
    'server.key' => '/etc/ssl/certs/server.key',
    'broker-server.cnf' => '/etc/ssl/certs/broker-server.cnf',
    'RLH-ANALOG-OUTPUT.mib' => '/etc/snmp/RLH-ANALOG-OUTPUT.txt',
];

// Check if a specific file is requested
if (isset($_GET['file'])) {
    $requestedFile = basename($_GET['file']); // sanitize user input

    if (array_key_exists($requestedFile, $files)) {
        $fullPath = $files[$requestedFile];

        if (file_exists($fullPath)) {
            header('Content-Type: application/octet-stream');
            header('Content-Disposition: attachment; filename="' . $requestedFile . '"');
            header('Content-Length: ' . filesize($fullPath));
            header('Pragma: no-cache');
            header('Expires: 0');
            readfile($fullPath);
            exit;
        } else {
            echo "File not found.";
        }
    } else {
        echo "Invalid file request.";
    }
} else {
    // List download links
    echo "<h3>Download Configuration Files:</h3>";
    foreach ($files as $name => $path) {
        echo "<a href='?file=" . urlencode($name) . "'>$name</a><br>";
    }
}
?>
