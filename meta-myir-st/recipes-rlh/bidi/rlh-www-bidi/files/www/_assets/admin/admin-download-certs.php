<?php
session_start();

// Initialize files array
$files = [];

// ============================================================================
// Scan all directories.
//
// IMPORTANT: Every category uses a namespaced key ("<prefix>/<filename>") so
// that identical basenames in different directories (e.g. server_key.der in
// both server/ and server/trustlist/) don't overwrite each other.
// ============================================================================

// --- OPC UA Server certificates ---
$opcua_certs_server_dir = '/etc/ssl/opcua/certs/server/';
if (is_dir($opcua_certs_server_dir) && is_readable($opcua_certs_server_dir)) {
    $dir_handle = opendir($opcua_certs_server_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && !is_dir($opcua_certs_server_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files['opcua_server/' . $file] = $opcua_certs_server_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- OPC UA Server trustlist ---
$opcua_trustlist_server_dir = '/etc/ssl/opcua/certs/server/trustlist/';
if (is_dir($opcua_trustlist_server_dir) && is_readable($opcua_trustlist_server_dir)) {
    $dir_handle = opendir($opcua_trustlist_server_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && !is_dir($opcua_trustlist_server_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files['opcua_server_trustlist/' . $file] = $opcua_trustlist_server_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- OPC UA Client certificates ---
$opcua_certs_client_dir = '/etc/ssl/opcua/certs/client/';
if (is_dir($opcua_certs_client_dir) && is_readable($opcua_certs_client_dir)) {
    $dir_handle = opendir($opcua_certs_client_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && !is_dir($opcua_certs_client_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files['opcua_client/' . $file] = $opcua_certs_client_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- OPC UA Client trustlist (bug fix: was opendir($opcua_trustlist_server_dir)) ---
$opcua_trustlist_client_dir = '/etc/ssl/opcua/certs/client/trustlist/';
if (is_dir($opcua_trustlist_client_dir) && is_readable($opcua_trustlist_client_dir)) {
    $dir_handle = opendir($opcua_trustlist_client_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && !is_dir($opcua_trustlist_client_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) === 'der') {
                    $files['opcua_client_trustlist/' . $file] = $opcua_trustlist_client_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- OPC UA Certificate Tool ---
$opcua_tool_dir = '/etc/ssl/opcua/certs/tool/';
if (is_dir($opcua_tool_dir) && is_readable($opcua_tool_dir)) {
    $dir_handle = opendir($opcua_tool_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && !is_dir($opcua_tool_dir . $file)) {
                $ext = pathinfo($file, PATHINFO_EXTENSION);
                if ($ext === 'py' || $ext === 'cnf' || $ext === 'zip') {
                    $files['opcua_tool/' . $file] = $opcua_tool_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- DDS publisher ---
$dds_certs_pub_dir = '/etc/ssl/dds/certs/pub/';
if (is_dir($dds_certs_pub_dir) && is_readable($dds_certs_pub_dir)) {
    $dir_handle = opendir($dds_certs_pub_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && $file != 'default' && !is_dir($dds_certs_pub_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) !== 'csr') {
                    $files['dds_pub/' . $file] = $dds_certs_pub_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- DDS subscriber ---
$dds_certs_sub_dir = '/etc/ssl/dds/certs/sub/';
if (is_dir($dds_certs_sub_dir) && is_readable($dds_certs_sub_dir)) {
    $dir_handle = opendir($dds_certs_sub_dir);
    if ($dir_handle) {
        while (($file = readdir($dir_handle)) !== false) {
            if ($file != '.' && $file != '..' && $file != 'default' && !is_dir($dds_certs_sub_dir . $file)) {
                if (pathinfo($file, PATHINFO_EXTENSION) !== 'csr') {
                    $files['dds_sub/' . $file] = $dds_certs_sub_dir . $file;
                }
            }
        }
        closedir($dir_handle);
    }
}

// --- Standard SSL certificates + SNMP MIB (no prefix; unique basenames) ---
$standard_files = [
    'ca.crt'            => '/etc/ssl/certs/ca.crt',
    'ca.key'            => '/etc/ssl/certs/ca.key',
    'client.crt'        => '/etc/ssl/certs/client.crt',
    'client.key'        => '/etc/ssl/certs/client.key',
    'server.crt'        => '/etc/ssl/certs/server.crt',
    'server.key'        => '/etc/ssl/certs/server.key',
    'broker-server.cnf' => '/etc/ssl/certs/broker-server.cnf',
    'RLH-IO.mib'        => '/etc/snmp/RLH-IO.txt',
];
$files = array_merge($files, $standard_files);

// ============================================================================
// Download handler — runs before any HTML output.
// Looks up by the FULL key (e.g. "opcua_server/server_key.der").
// ============================================================================
if (isset($_GET['file'])) {
    $requestedKey = $_GET['file'];

    // Reject path traversal
    if (strpos($requestedKey, '..') !== false || strpos($requestedKey, "\0") !== false) {
        http_response_code(400);
        echo "Invalid file request.";
        exit;
    }

    if (array_key_exists($requestedKey, $files)) {
        $fullPath     = $files[$requestedKey];
        $downloadName = basename($requestedKey);   // bare filename shown to the user

        if (file_exists($fullPath) && is_readable($fullPath)) {
            $ext = strtolower(pathinfo($downloadName, PATHINFO_EXTENSION));
            switch ($ext) {
                case 'crt':
                case 'pem':
                case 'der':
                case 'key':
                    $contentType = 'application/x-pem-file';
                    break;
                case 'cnf':
                case 'mib':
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
            header('Content-Disposition: attachment; filename="' . $downloadName . '"');
            header('Content-Length: ' . filesize($fullPath));
            header('Pragma: no-cache');
            header('Expires: 0');

            if (ob_get_level()) {
                ob_end_clean();
            }

            readfile($fullPath);
            exit;
        } else {
            http_response_code(404);
            echo "File not found or not readable: " . htmlspecialchars($downloadName)
               . " (looked at: " . htmlspecialchars($fullPath) . ")";
            exit;
        }
    } else {
        http_response_code(400);
        echo "Invalid file request.";
        exit;
    }
}

// ============================================================================
// No file requested → render listing page
// ============================================================================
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
    // ------------------------------------------------------------------------
    // Categorise by KEY prefix (order matters: longer prefixes first)
    // ------------------------------------------------------------------------
    $opcua_server_files           = [];
    $opcua_server_trustlist_files = [];
    $opcua_client_files           = [];
    $opcua_client_trustlist_files = [];
    $opcua_tool_files             = [];
    $dds_pub_files                = [];
    $dds_sub_files                = [];
    $ssl_files                    = [];
    $snmp_files                   = [];

    foreach ($files as $name => $path) {
        if (strpos($name, 'dds_pub/') === 0) {
            $dds_pub_files[$name] = $path;
        } elseif (strpos($name, 'dds_sub/') === 0) {
            $dds_sub_files[$name] = $path;
        } elseif (strpos($name, 'opcua_server_trustlist/') === 0) {
            $opcua_server_trustlist_files[$name] = $path;
        } elseif (strpos($name, 'opcua_client_trustlist/') === 0) {
            $opcua_client_trustlist_files[$name] = $path;
        } elseif (strpos($name, 'opcua_server/') === 0) {
            $opcua_server_files[$name] = $path;
        } elseif (strpos($name, 'opcua_client/') === 0) {
            $opcua_client_files[$name] = $path;
        } elseif (strpos($name, 'opcua_tool/') === 0) {
            $opcua_tool_files[$name] = $path;
        } elseif (strpos($name, '.mib') !== false || strpos($name, '.txt') !== false) {
            $snmp_files[$name] = $path;
        } else {
            $ssl_files[$name] = $path;
        }
    }

    // ------------------------------------------------------------------------
    // Render: SSL / TLS
    // ------------------------------------------------------------------------
    if (!empty($ssl_files)) {
        echo "<div class='category'>
                <h4>🔒 Default SSL/TLS Certificates & Keys</h4>
                <ul class='file-list'>";
        foreach ($ssl_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            $badge = '';
            if (strpos($display, '.crt') !== false) {
                $badge = '<span class="badge badge-cert">Certificate</span>';
            } elseif (strpos($display, '.key') !== false) {
                $badge = '<span class="badge badge-key">Private Key</span>';
            } elseif (strpos($display, '.cnf') !== false) {
                $badge = '<span class="badge badge-config">Config</span>';
            }
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span>$badge</li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: OPC UA Certificate Tool
    // ------------------------------------------------------------------------
    if (!empty($opcua_tool_files)) {
        echo "<div class='category'>
                <h4>🛠️ OPCUA Certificate Generation Tool</h4>
                <p style='font-size: 0.9em; color: #666; margin-bottom: 10px;'>Download the official certificate generation tools for creating valid self-signed certificates compatible with open62541.</p>
                <ul class='file-list'>";
        foreach ($opcua_tool_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            $badge = '';
            $ext = pathinfo($display, PATHINFO_EXTENSION);
            if ($ext === 'zip') {
                $badge = '<span class="badge badge-zip">ZIP Package</span>';
            } elseif ($ext === 'py') {
                $badge = '<span class="badge badge-script">Python Script</span>';
            } elseif ($ext === 'cnf') {
                $badge = '<span class="badge badge-config">Config File</span>';
            }
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-tool'>Tool</span>$badge</li>";
        }
        echo "</ul>";

        echo "<div class='tool-usage'>
                <strong>Quick Usage:</strong><br>
                <code>pip3 install netifaces</code><br>
                <code>python3 create_self-signed.py ./ -u urn:opcua:server -c server</code>
                <br><small>• <code>-u</code>: Application URI (must match server configuration)</small><br>
                <small>• <code>-c</code>: Output filename prefix (generates server_cert.der and server_key.der)</small>
              </div>";
        echo "</div>";
    }

    // ------------------------------------------------------------------------
    // Render: OPC UA Server Certificates
    // ------------------------------------------------------------------------
    if (!empty($opcua_server_files)) {
        echo "<div class='category'>
                <h4>🔐 OPCUA Server Certificates</h4>
                <ul class='file-list'>";
        foreach ($opcua_server_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            $badge = '';
            if (strpos($display, 'server_cert') !== false || strpos($display, 'ca_cert') !== false) {
                $badge = '<span class="badge badge-cert">Certificate</span>';
            } elseif (strpos($display, 'server_key') !== false) {
                $badge = '<span class="badge badge-key">Private Key</span>';
            }
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-opcua'>OPCUA</span>$badge</li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: OPC UA Server Trustlist
    // ------------------------------------------------------------------------
    if (!empty($opcua_server_trustlist_files)) {
        echo "<div class='category'>
                <h4>🔐 OPCUA Trustlist Client Certificates</h4>
                <ul class='file-list'>";
        foreach ($opcua_server_trustlist_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-trustlist'>Trustlist</span><span class='badge badge-cert'>Certificate</span></li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: OPC UA Client Certificate
    // ------------------------------------------------------------------------
    if (!empty($opcua_client_files)) {
        echo "<div class='category'>
                <h4>🔐 OPCUA Client Certificate</h4>
                <ul class='file-list'>";
        foreach ($opcua_client_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-opcua'>OPCUA</span><span class='badge badge-cert'>Certificate</span></li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: OPC UA Client Trustlist
    // ------------------------------------------------------------------------
    if (!empty($opcua_client_trustlist_files)) {
        echo "<div class='category'>
                <h4>🔐 OPCUA Trustlist Server Certificates</h4>
                <ul class='file-list'>";
        foreach ($opcua_client_trustlist_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-trustlist'>Trustlist</span><span class='badge badge-cert'>Certificate</span></li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: DDS Publisher
    // ------------------------------------------------------------------------
    if (!empty($dds_pub_files)) {
        echo "<div class='category'>
                <h4>🔐 DDS Publisher Certificates</h4>
                <ul class='file-list'>";
        foreach ($dds_pub_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            $badge = '';
            if (strpos($display, '.crt') !== false || strpos($display, '.pem') !== false) {
                $badge = '<span class="badge badge-cert">Certificate</span>';
            } elseif (strpos($display, '.key') !== false) {
                $badge = '<span class="badge badge-key">Private Key</span>';
            }
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-dds'>DDS</span>$badge</li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: DDS Subscriber
    // ------------------------------------------------------------------------
    if (!empty($dds_sub_files)) {
        echo "<div class='category'>
                <h4>🔐 DDS Subscriber Certificates</h4>
                <ul class='file-list'>";
        foreach ($dds_sub_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            $badge = '';
            if (strpos($display, '.crt') !== false || strpos($display, '.pem') !== false) {
                $badge = '<span class="badge badge-cert">Certificate</span>';
            } elseif (strpos($display, '.key') !== false) {
                $badge = '<span class="badge badge-key">Private Key</span>';
            }
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-dds'>DDS</span>$badge</li>";
        }
        echo "</ul></div>";
    }

    // ------------------------------------------------------------------------
    // Render: SNMP MIB
    // ------------------------------------------------------------------------
    if (!empty($snmp_files)) {
        echo "<div class='category'>
                <h4>📊 SNMP MIB Files</h4>
                <ul class='file-list'>";
        foreach ($snmp_files as $name => $path) {
            $display  = basename($name);
            $size     = file_exists($path) ? filesize($path) : 0;
            $size_str = $size ? " (" . round($size / 1024, 2) . " KB)" : "";
            echo "<li><a href='?file=" . urlencode($name) . "'>" . htmlspecialchars($display) . "</a><span class='file-size'>$size_str</span><span class='badge badge-mib'>MIB</span></li>";
        }
        echo "</ul></div>";
    }
}

echo "</div></body></html>";
?>