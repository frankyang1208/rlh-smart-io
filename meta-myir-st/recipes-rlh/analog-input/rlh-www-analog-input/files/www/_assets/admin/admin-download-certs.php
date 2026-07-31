<?php
session_start();

// Initialize files array
$files = [];

// Add OPCUA Server certificates from /etc/ssl/opcua/certs/
$opcua_certs_dir = '/etc/ssl/opcua/certs/';
if (is_dir($opcua_certs_dir) && is_readable($opcua_certs_dir)) {
    $dir_handle = opendir($opcua_certs_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            // Skip . and .., skip directories
            if ($file != '.' && $file != '..' && !is_dir($opcua_certs_dir . $file)) {
                // Only include .der files
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files[$file] = $opcua_certs_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// Add OPCUA trustlist certificates from /etc/ssl/opcua/certs/trustlist/
$opcua_trustlist_dir = '/etc/ssl/opcua/certs/trustlist/';
if (is_dir($opcua_trustlist_dir) && is_readable($opcua_trustlist_dir)) {
    $dir_handle = opendir($opcua_trustlist_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            // Skip . and .., skip directories
            if ($file != '.' && $file != '..' && !is_dir($opcua_trustlist_dir . $file)) {
                // Only include .der files
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files[$file] = $opcua_trustlist_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// Add OPCUA Certificate Tool files from /etc/ssl/opcua/certs/tool/
$opcua_tool_dir = '/etc/ssl/opcua/certs/tool/';
if (is_dir($opcua_tool_dir) && is_readable($opcua_tool_dir)) {
    $dir_handle = opendir($opcua_tool_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            // Skip . and .., skip directories
            if ($file != '.' && $file != '..' && !is_dir($opcua_tool_dir . $file)) {
                // Include Python script, config file, and ZIP files
                $ext = pathinfo($file, PATHINFO_EXTENSION);
                if ($ext === 'py' || $ext === 'cnf' || $ext === 'zip') {
                    $files[$file] = $opcua_tool_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// Add DDS certificates from /etc/ssl/dds/certs/ (excluding default subdirectory and .csr files)
$dds_certs_dir = '/etc/ssl/dds/certs/';
if (is_dir($dds_certs_dir) && is_readable($dds_certs_dir)) {
    $dir_handle = opendir($dds_certs_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            // Skip . and .., skip the 'default' subdirectory, and skip directories
            if ($file != '.' && $file != '..' && $file != 'default' && !is_dir($dds_certs_dir . $file)) {
                // Skip files with .csr extension
                if (pathinfo($file, PATHINFO_EXTENSION) !== 'csr') {
                    // Add file with its real name (including publisher_ prefix)
                    $files[$file] = $dds_certs_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// Add standard SSL certificates and SNMP MIB file
$standard_files = [
    'ca.crt' => '/etc/ssl/certs/ca.crt',
    'ca.key' => '/etc/ssl/certs/ca.key',
    'client.crt' => '/etc/ssl/certs/client.crt',
    'client.key' => '/etc/ssl/certs/client.key',
    'server.crt' => '/etc/ssl/certs/server.crt',
    'server.key' => '/etc/ssl/certs/server.key',
    'broker-server.cnf' => '/etc/ssl/certs/broker-server.cnf',
    'RLH-ANALOG-INPUT.mib' => '/etc/snmp/RLH-ANALOG-INPUT.txt',
];

// Merge standard files with DDS files
$files = array_merge($files, $standard_files);

// Check if a specific file is requested
if (isset($_GET['file'])) {
    $requestedFile = basename($_GET['file']);
    
    if (array_key_exists($requestedFile, $files)) {
        $fullPath = $files[$requestedFile];
        
        if (file_exists($fullPath) && is_readable($fullPath)) {
            // Set appropriate content type based on file extension
            $ext = pathinfo($requestedFile, PATHINFO_EXTENSION);
            switch($ext) {
                case 'crt':
                case 'pem':
                case 'der':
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
                case 'py':
                    $contentType = 'text/x-python';
                    break;
                case 'zip':
                    $contentType = 'application/zip';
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
            echo "File not found or not readable: " . htmlspecialchars($requestedFile);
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
                max-width: 900px;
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
            .badge {
                display: inline-block;
                padding: 2px 8px;
                font-size: 0.7em;
                border-radius: 3px;
                margin-left: 8px;
                font-weight: bold;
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
            .badge-opcua {
                background-color: #e91e63;
                color: white;
            }
            .badge-trustlist {
                background-color: #00bcd4;
                color: white;
            }
            .badge-tool {
                background-color: #795548;
                color: white;
            }
            .badge-script {
                background-color: #607d8b;
                color: white;
            }
            .badge-zip {
                background-color: #f44336;
                color: white;
            }
            .badge-config {
                background-color: #3f51b5;
                color: white;
            }
            .tool-usage {
                margin-top: 10px;
                padding: 10px;
                background-color: #f5f5f5;
                border-radius: 4px;
                border-left: 3px solid #4CAF50;
                font-size: 0.85em;
            }
            .tool-usage code {
                background-color: #e8e8e8;
                padding: 2px 6px;
                border-radius: 3px;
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
        $opcua_files = [];
        $opcua_trustlist_files = [];
        $opcua_tool_files = [];
        $dds_files = [];
        $ssl_files = [];
        $snmp_files = [];
        
        foreach ($files as $name => $path) {
            // Check if file is from OPCUA tool directory
            if (strpos($path, '/etc/ssl/opcua/certs/tool/') === 0) {
                $opcua_tool_files[$name] = $path;
            } elseif (strpos($path, '/etc/ssl/opcua/certs/trustlist/') === 0) {
                $opcua_trustlist_files[$name] = $path;
            } elseif (strpos($path, '/etc/ssl/opcua/certs/') === 0) {
                $opcua_files[$name] = $path;
            } elseif (strpos($path, '/etc/ssl/dds/certs/') === 0) {
                $dds_files[$name] = $path;
            } elseif (strpos($name, '.mib') !== false || strpos($name, '.txt') !== false) {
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
                    $badge = '<span class="badge badge-config">Config</span>';
                }
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span>$badge</li>";
            }
            echo "</ul></div>";
        }
        
        // Display OPCUA Certificate Tool
        if (!empty($opcua_tool_files)) {
            echo "<div class='category'>
                    <h4>🛠️ OPCUA Certificate Generation Tool</h4>
                    <p style='font-size: 0.9em; color: #666; margin-bottom: 10px;'>Download the official certificate generation tools for creating valid self-signed certificates compatible with open62541.</p>
                    <ul class='file-list'>";
            foreach ($opcua_tool_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                $badge = '';
                $ext = pathinfo($name, PATHINFO_EXTENSION);
                if ($ext === 'zip') {
                    $badge = '<span class="badge badge-zip">ZIP Package</span>';
                } elseif ($ext === 'py') {
                    $badge = '<span class="badge badge-script">Python Script</span>';
                } elseif ($ext === 'cnf') {
                    $badge = '<span class="badge badge-config">Config File</span>';
                }
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-tool'>Tool</span>$badge</li>";
            }
            echo "</ul>";
            
            // Add usage instructions
            echo "<div class='tool-usage'>
                    <strong>Quick Usage:</strong><br>
                    <code>pip3 install netifaces</code><br>
                    <code>python3 create_self-signed.py ./ -u urn:opcua:server -c server</code>
                    <br><small>• <code>-u</code>: Application URI (must match server configuration)</small><br>
                    <small>• <code>-c</code>: Output filename prefix (generates server_cert.der and server_key.der)</small>
                  </div>";
            echo "</div>";
        }
        
        // Display OPCUA Server Certificates
        if (!empty($opcua_files)) {
            echo "<div class='category'>
                    <h4>🔐 OPCUA Server Certificates</h4>
                    <ul class='file-list'>";
            foreach ($opcua_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                $badge = '';
                if (strpos($name, 'server_cert') !== false || strpos($name, 'ca_cert') !== false) {
                    $badge = '<span class="badge badge-cert">Certificate</span>';
                } elseif (strpos($name, 'server_key') !== false) {
                    $badge = '<span class="badge badge-key">Private Key</span>';
                }
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-opcua'>OPCUA</span>$badge</li>";
            }
            echo "</ul></div>";
        }
        
        // Display OPCUA Trustlist Certificates
        if (!empty($opcua_trustlist_files)) {
            echo "<div class='category'>
                    <h4>🔐 OPCUA Trustlist Client Certificates</h4>
                    <ul class='file-list'>";
            foreach ($opcua_trustlist_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-trustlist'>Trustlist</span><span class='badge badge-cert'>Certificate</span></li>";
            }
            echo "</ul></div>";
        }
        
        // Display DDS Certificates
        if (!empty($dds_files)) {
            echo "<div class='category'>
                    <h4>🔐 DDS Certificates</h4>
                    <ul class='file-list'>";
            foreach ($dds_files as $name => $path) {
                $size = file_exists($path) ? filesize($path) : 0;
                $size_str = $size ? " (" . round($size/1024, 2) . " KB)" : "";
                $badge = '';
                if (strpos($name, '.crt') !== false || strpos($name, '.pem') !== false) {
                    $badge = '<span class="badge badge-cert">Certificate</span>';
                } elseif (strpos($name, '.key') !== false) {
                    $badge = '<span class="badge badge-key">Private Key</span>';
                }
                echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($name) . "</a><span class='file-size'>$size_str</span><span class='badge badge-dds'>DDS</span>$badge</li>";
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