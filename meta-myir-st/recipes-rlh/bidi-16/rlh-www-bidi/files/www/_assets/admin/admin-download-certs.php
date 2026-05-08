<?php
session_start();

// Initialize files array
$files = [];

// Add DDS publisher certificates
// Add DDS publisher certificates (excluding default subdirectory and .csr files)
$dds_pub_dir = '/etc/ssl/dds/certs/';
if (is_dir($dds_pub_dir) && is_readable($dds_pub_dir)) {
    $dir_handle = opendir($dds_pub_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            // Skip . and .., skip the 'default' subdirectory, and skip .csr files
            if ($file != '.' && $file != '..' && $file != 'default' && !is_dir($dds_pub_dir . $file)) {
                // Skip files with .csr extension
                if (pathinfo($file, PATHINFO_EXTENSION) !== 'csr') {
                    $files['publisher_' . $file] = $dds_pub_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// Add DDS subscriber certificates
// $dds_sub_dir = '/etc/ssl/dds/certs/default/subscriber/';
// if (is_dir($dds_sub_dir) && is_readable($dds_sub_dir)) {
//     $dir_handle = opendir($dds_sub_dir);
//     if ($dir_handle) {
//         while (($file = readdir($dir_handle)) !== false) {
//             if ($file != '.' && $file != '..') {
//                 $files['subscriber_' . $file] = $dds_sub_dir . $file;
//             }
//         }
//         closedir($dir_handle);
//     }
// }

// Add standard SSL certificates and SNMP MIB file
$standard_files = [
    'ca.crt' => '/etc/ssl/certs/ca.crt',
    'ca.key' => '/etc/ssl/certs/ca.key',
    'client.crt' => '/etc/ssl/certs/client.crt',
    'client.key' => '/etc/ssl/certs/client.key',
    'server.crt' => '/etc/ssl/certs/server.crt',
    'server.key' => '/etc/ssl/certs/server.key',
    'broker-server.cnf' => '/etc/ssl/certs/broker-server.cnf',
    'RLH-IO.mib' => '/etc/snmp/RLH-IO.txt',
];

// Merge standard files with DDS files
$files = array_merge($files, $standard_files);

// Check if a specific file is requested
if (isset($_GET['file'])) {
    $requestedFile = basename($_GET['file']); // sanitize user input
    
    if (array_key_exists($requestedFile, $files)) {
        $fullPath = $files[$requestedFile];
        
        if (file_exists($fullPath)) {
            // Set appropriate content type based on file extension
            $ext = pathinfo($requestedFile, PATHINFO_EXTENSION);
            switch($ext) {
                case 'crt':
                case 'pem':
                    $contentType = 'application/x-pem-file';
                    break;
                case 'key':
                    $contentType = 'application/x-pem-file';
                    break;
                case 'cnf':
                    $contentType = 'text/plain';
                    break;
                case 'mib':
                    $contentType = 'text/plain';
                    break;
                case 'txt':
                    $contentType = 'text/plain';
                    break;
                default:
                    $contentType = 'application/octet-stream';
            }
            
            header('Content-Type: ' . $contentType);
            header('Content-Disposition: attachment; filename="' . $requestedFile . '"');
            header('Content-Length: ' . filesize($fullPath));
            header('Pragma: no-cache');
            header('Expires: 0');
            
            // Clear output buffer before sending file
            if (ob_get_level()) {
                ob_end_clean();
            }
            
            readfile($fullPath);
            exit;
        } else {
            http_response_code(404);
            echo "File not found: " . htmlspecialchars($requestedFile);
        }
    } else {
        http_response_code(400);
        echo "Invalid file request.";
    }
} else {
    // List download links with categories
    echo "<!DOCTYPE html>
    <html>
    <head>
        <title>Certificate Download Portal</title>
        <style>
            body {
                font-family: Arial, sans-serif;
                margin: 20px;
                background-color: #f5f5f5;
            }
            .container {
                max-width: 800px;
                margin: 0 auto;
                background-color: white;
                padding: 20px;
                border-radius: 8px;
                box-shadow: 0 2px 4px rgba(0,0,0,0.1);
            }
            h3 {
                color: #333;
                border-bottom: 2px solid #4CAF50;
                padding-bottom: 10px;
            }
            .category {
                margin-bottom: 30px;
            }
            .category h4 {
                color: #666;
                margin-bottom: 10px;
                border-left: 4px solid #4CAF50;
                padding-left: 10px;
            }
            .file-list {
                list-style: none;
                padding: 0;
            }
            .file-list li {
                margin: 8px 0;
                padding: 8px;
                background-color: #f9f9f9;
                border-left: 3px solid #4CAF50;
            }
            .file-list a {
                text-decoration: none;
                color: #2196F3;
                font-family: monospace;
            }
            .file-list a:hover {
                text-decoration: underline;
            }
            .file-size {
                color: #999;
                font-size: 0.8em;
                margin-left: 10px;
            }
            .error {
                color: red;
                padding: 10px;
                background-color: #ffe6e6;
                border-radius: 4px;
            }
            .success {
                color: green;
                padding: 10px;
                background-color: #e6ffe6;
                border-radius: 4px;
            }
            .badge {
                display: inline-block;
                padding: 2px 6px;
                font-size: 0.7em;
                border-radius: 3px;
                margin-left: 8px;
            }
            .badge-cert {
                background-color: #4CAF50;
                color: white;
            }
            .badge-key {
                background-color: #ff9800;
                color: white;
            }
            .badge-mib {
                background-color: #9c27b0;
                color: white;
            }
            .badge-dds {
                background-color: #2196F3;
                color: white;
            }
        </style>
    </head>
    <body>
        <div class='container'>
            <h3>📥 Download Configuration Files</h3>";
    
    if (empty($files)) {
        echo "<div class='error'>No files available for download. Please check directory permissions.</div>";
    } else {
        // Separate files by category
        $publisher_files = [];
        $subscriber_files = [];
        $ssl_files = [];
        $snmp_files = [];
        
        foreach ($files as $name => $path) {
            if (strpos($name, 'publisher_') === 0) {
                $publisher_files[$name] = $path;
            } elseif (strpos($name, 'subscriber_') === 0) {
                $subscriber_files[$name] = $path;
            } elseif (strpos($name, '.mib') !== false) {
                $snmp_files[$name] = $path;
            } else {
                $ssl_files[$name] = $path;
            }
        }
        
        
        // Display SSL Certificates and Keys
        if (!empty($ssl_files)) {
            echo "<div class='category'>
                    <h4>🔒 Default SSL/TLS Certificates & Keys</h4>
                    <ul class='file-list'>";
            foreach ($ssl_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                $badge = '';
                if (strpos($name, '.crt') !== false) {
                    $badge = '<span class="badge badge-cert">Certificate</span>';
                } elseif (strpos($name, '.key') !== false) {
                    $badge = '<span class="badge badge-key">Private Key</span>';
                } elseif (strpos($name, '.cnf') !== false) {
                    $badge = '<span class="badge badge-cert">Config</span>';
                }
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span>$badge</li>";
            }
            echo "</ul></div>";
        }
        
        // Display DDS Publisher Certificates
        if (!empty($publisher_files)) {
            echo "<div class='category'>
                    <h4>🔐 DDS Security Artifacts</h4>
                    <ul class='file-list'>";
            foreach ($publisher_files as $name => $path) {
                $display_name = str_replace('publisher_', '', $name);
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display_name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-dds'>DDS</span></li>";
            }
            echo "</ul></div>";
        }
        
        // Display DDS Subscriber Certificates
        if (!empty($subscriber_files)) {
            echo "<div class='category'>
                    <h4>🔐 DDS Subscriber Certificates</h4>
                    <ul class='file-list'>";
            foreach ($subscriber_files as $name => $path) {
                $display_name = str_replace('subscriber_', '', $name);
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display_name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-dds'>DDS</span></li>";
            }
            echo "</ul></div>";
        }
        
        // Display SNMP MIB Files
        if (!empty($snmp_files)) {
            echo "<div class='category'>
                    <h4>📊 SNMP MIB Files</h4>
                    <ul class='file-list'>";
            foreach ($snmp_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-mib'>MIB</span></li>";
            }
            echo "</ul></div>";
        }
    }
    
    echo "</div></body></html>";
}
?>