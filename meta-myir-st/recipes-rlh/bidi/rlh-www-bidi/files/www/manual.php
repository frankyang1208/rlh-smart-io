<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

session_start();

// Refresh the session cookie to extend expiration
setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// If the user is not logged in redirect to the login page...
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ============================================================
// GET OUTPUT DATA FOR OVERVIEW DASHBOARD
// ============================================================
$sql_input = "SELECT * FROM output ORDER BY id LIMIT 8";
$results_output = mysqli_query($con, $sql_input);

$result_array_in = array();
while($row = mysqli_fetch_array($results_output)) {
    $result_array_in[] = $row;
}

// Add status_value for inputs
foreach($result_array_in as &$value) {
    if($value['status'] == 0) {
        $value['status'] = '<span class="status-off"><i class="fa fa-fw fa-times-circle"></i> OFF</span>';
        $value['status_value'] = 0;
    } else {
        $value['status'] = '<span class="status-on"><i class="fa fa-fw fa-check-circle"></i> ON</span>';
        $value['status_value'] = 1;
    }
}

// ============================================================
// GET EVENT LOG DATA
// ============================================================
$event_log_rows = '';
try {
    $sql = "SELECT * FROM event_log ORDER BY id DESC LIMIT 10";
    $results = mysqli_query($con, $sql);
    if ($results && mysqli_num_rows($results) > 0) {
        while ($row = mysqli_fetch_assoc($results)) {
            $event_log_rows .= '<tr><td>' . htmlspecialchars($row['date_time']) . '</td><td>' . htmlspecialchars($row['log_text']) . '</td></tr>';
        }
    } else {
        $event_log_rows = '<tr><td colspan="2">No event log data available.</td></tr>';
    }
} catch (Throwable $e) {
    $event_log_rows = '<tr><td colspan="2">Unable to load event log.</td></tr>';
}

// Read firmware version from /var/version for display
$firmware_version = '2.0.0';
if (file_exists('/var/version')) {
    $version_content = file_get_contents('/var/version');
    if ($version_content !== false) {
        $full_version = trim($version_content);
        if (preg_match('/(\d{12})/', $full_version, $matches)) {
            $firmware_version = $matches[1];
        } else {
            $firmware_version = $full_version;
        }
    }
}

// Get the page parameter to determine which documentation page to load
$doc_page = isset($_GET['page']) ? $_GET['page'] : 'index.html';

// Security: Only allow specific files
$allowed_pages = [
    'index.html',
    'overview.html',
    'getting-started.html',
    'networking.html',
    'input-conf.html',
    'output-conf.html',
    'cle.html',
    'email.html', 
    'console.html',
    'tunnel.html',
    'certificate.html',
    'snmp.html',
    'modbus.html',
    'dnp.html',
    'mqtt-sub.html',
    'mqtt-pub.html',
    'mqtt-broker.html',
    'dds-pub.html',
    'dds-sub.html',
    'opcua-client.html',
    'opcua-server.html',
    'rest-api.html',
    'firmwareupgrade.html',
    'connection-alarm.html',
    'protocol-status.html',
    'protocol-selection-guide.html',
    'release-note.html',
    'faq.html'
];

// Validate the requested page
if (!in_array($doc_page, $allowed_pages)) {
    $doc_page = 'index.html';
}

// Get the current page for sidebar highlighting
$current_page = 57; // Manual page ID

// Get the base URL for links (current server address)
$base_url = (isset($_SERVER['HTTPS']) && $_SERVER['HTTPS'] === 'on' ? "https" : "http") . "://" . $_SERVER['HTTP_HOST'];
?>

<?php require '_assets/includes/head-include.php'; ?>
<!DOCTYPE html>

<html>
<head>
    <title>Smart Bidi Series - Manual</title>
    <!-- Local Font Awesome -->
    <link rel="stylesheet" href="_assets/font-awesome/css/font-awesome.min.css">
    
    <!-- Documentation Styles -->
    <link rel="stylesheet" href="documentation/assets/css/style.css">
    
    <style>
        /* ============================================================
           OVERRIDE FOR PHP INTEGRATION
           ============================================================ */
        .doc-content-wrapper {
            flex: 1;
            padding: 0;
            max-width: 100%;
            background: #f7f9fc;
        }
        
        .doc-content-wrapper .main-content {
            padding: 40px 48px;
            max-width: 1200px;
            margin: 0 auto;
        }
        
        /* Hide the default sidebar and use the documentation sidebar */
        .doc-content-wrapper .sidebar {
            display: none;
        }
        
        /* Ensure the documentation sidebar works */
        .doc-main-wrapper {
            display: flex;
            min-height: calc(100vh - 64px);
        }
        
        .doc-main-wrapper .doc-main-content {
            flex: 1;
            padding: 40px 48px;
            max-width: 1200px;
        }
        
        /* Override some styles to work with existing theme */
        .top-nav {
            background: #1a1a2e;
            color: white;
            padding: 0 32px;
            height: 64px;
            display: flex;
            align-items: center;
            justify-content: space-between;
            position: sticky;
            top: 0;
            z-index: 1000;
            box-shadow: 0 2px 8px rgba(0,0,0,0.15);
        }
        
        .top-nav .logo {
            font-size: 1.2rem;
            font-weight: 700;
            letter-spacing: 0.5px;
            display: flex;
            align-items: center;
            gap: 10px;
        }
        
        .top-nav .logo i {
            color: #00d2ff;
        }
        
        .top-nav .nav-links {
            display: flex;
            gap: 24px;
            align-items: center;
        }
        
        .top-nav .nav-links a {
            color: rgba(255,255,255,0.7);
            text-decoration: none;
            font-size: 0.9rem;
            transition: color 0.2s;
            padding: 6px 0;
        }
        
        .top-nav .nav-links a:hover {
            color: white;
        }
        
        .top-nav .nav-links a.active {
            color: #00d2ff;
            border-bottom: 2px solid #00d2ff;
        }
        
        .top-nav .user-info {
            display: flex;
            align-items: center;
            gap: 12px;
            font-size: 0.85rem;
            color: rgba(255,255,255,0.6);
        }
        
        .top-nav .user-info i {
            color: #00d2ff;
        }
        
        /* Content area */
        .content {
            padding: 0;
        }
        
        /* Hide the original sidebar */
        .d-flex .sidebar {
            display: none !important;
        }
        
        /* Documentation sidebar */
        .doc-sidebar {
            width: 300px;
            background: white;
            border-right: 1px solid #e9ecef;
            padding: 24px 0;
            height: calc(100vh - 64px);
            position: sticky;
            top: 64px;
            overflow-y: auto;
            flex-shrink: 0;
        }
        
        .doc-sidebar .sidebar-title {
            padding: 0 24px 16px 24px;
            font-size: 0.7rem;
            text-transform: uppercase;
            letter-spacing: 1.5px;
            color: #6c757d;
            font-weight: 700;
            border-bottom: 1px solid #e9ecef;
            display: flex;
            align-items: center;
            gap: 8px;
        }
        
        .doc-sidebar .sidebar-title i {
            color: #007bff;
        }
        
        .doc-sidebar ul {
            list-style: none;
            padding: 8px 0;
        }
        
        .doc-sidebar ul li a {
            display: flex;
            align-items: center;
            gap: 12px;
            padding: 10px 24px;
            color: #495057;
            text-decoration: none;
            font-size: 0.9rem;
            transition: all 0.15s;
            border-left: 3px solid transparent;
        }
        
        .doc-sidebar ul li a:hover {
            background: #f1f3f5;
            color: #1a1a2e;
        }
        
        .doc-sidebar ul li a.active {
            background: #e8f4fd;
            color: #007bff;
            border-left-color: #007bff;
            font-weight: 600;
        }
        
        .doc-sidebar ul li a i {
            width: 20px;
            color: #6c757d;
            font-size: 0.9rem;
        }
        
        .doc-sidebar ul li a.active i {
            color: #007bff;
        }
        
        .doc-sidebar ul li a .chapter-number {
            font-size: 0.7rem;
            color: #adb5bd;
            font-weight: 400;
            margin-left: auto;
        }
        
        .doc-sidebar ul li a.active .chapter-number {
            color: #007bff;
        }
        
        .doc-sidebar .sidebar-divider {
            height: 1px;
            background: #e9ecef;
            margin: 8px 24px;
        }
        
        .doc-sidebar .sidebar-footer {
            padding: 16px 24px;
            font-size: 0.75rem;
            color: #adb5bd;
            border-top: 1px solid #e9ecef;
            margin-top: 16px;
        }
        
        .doc-sidebar::-webkit-scrollbar {
            width: 4px;
        }
        
        .doc-sidebar::-webkit-scrollbar-track {
            background: #f1f3f5;
        }
        
        .doc-sidebar::-webkit-scrollbar-thumb {
            background: #ced4da;
            border-radius: 4px;
        }
        
        .doc-sidebar::-webkit-scrollbar-thumb:hover {
            background: #adb5bd;
        }
        
        /* Documentation content wrapper */
        .doc-content {
            flex: 1;
            padding: 0;
            max-width: 1200px;
        }
        
        .doc-content .main-content {
            padding: 40px 48px;
            max-width: 1200px;
        }
        
        /* Responsive */
        @media (max-width: 992px) {
            .doc-sidebar {
                display: none;
            }
            .doc-main-wrapper {
                display: block;
            }
            .doc-content .main-content {
                padding: 24px 28px;
            }
        }
        
        @media (max-width: 768px) {
            .top-nav {
                padding: 0 16px;
            }
            .top-nav .nav-links {
                display: none;
            }
            .doc-content .main-content {
                padding: 20px 16px;
            }
        }
        
        /* Back to documentation link */
        .back-to-doc {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            color: #007bff;
            text-decoration: none;
            font-weight: 600;
            font-size: 0.9rem;
        }
        
        .back-to-doc:hover {
            text-decoration: underline;
        }
        
        /* Back to Overview Dashboard link */
        .back-to-overview {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            color: #28a745;
            text-decoration: none;
            font-weight: 600;
            font-size: 0.9rem;
        }
        
        .back-to-overview:hover {
            text-decoration: underline;
        }
        
        .doc-nav-links {
            display: flex;
            align-items: center;
            flex-wrap: nowrap;
            gap: 24px;
            margin-bottom: 16px;
        }
    </style>
</head>

<body class="bg-light manual_page">
    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4" style="padding: 0 !important;">

            <!-- ============================================================
            DOCUMENTATION MAIN WRAPPER
            ============================================================ -->
            <div class="doc-main-wrapper">

                <!-- ============================================================
                DOCUMENTATION SIDEBAR
                ============================================================ -->
                <aside class="doc-sidebar">
                    <div class="sidebar-title">
                        <i class="fa fa-list"></i> TABLE OF CONTENTS
                    </div>

                    <ul>
                        <li>
                            <a href="manual.php?page=index.html" class="<?php echo $doc_page == 'index.html' ? 'active' : ''; ?>">
                                <i class="fa fa-info-circle"></i>
                                Introduction
                                <span class="chapter-number">Ch. 1</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=overview.html" class="<?php echo $doc_page == 'overview.html' ? 'active' : ''; ?>">
                                <i class="fa fa-tachometer-alt"></i>
                                Overview Dashboard
                                <span class="chapter-number">Ch. 2</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=getting-started.html" class="<?php echo $doc_page == 'getting-started.html' ? 'active' : ''; ?>">
                                <i class="fa fa-rocket"></i>
                                Getting Started
                                <span class="chapter-number">Ch. 3</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=email.html" class="<?php echo $doc_page == 'email.html' ? 'active' : ''; ?>">
                                <i class="fa fa-envelope"></i>
                                Email Notifications
                                <span class="chapter-number">Ch.4</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=console.html" class="<?php echo $doc_page == 'console.html' ? 'active' : ''; ?>">
                                <i class="fa fa-terminal"></i>
                                Linux Console
                                <span class="chapter-number">Ch.5</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=protocol-selection-guide.html" class="<?php echo $doc_page == 'protocol-selection-guide.html' ? 'active' : ''; ?>">
                                <i class="fa fa-sitemap"></i>
                                Protocol Selection Guide
                                <span class="chapter-number">Ch.6</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=certificate.html" class="<?php echo $doc_page == 'certificate.html' ? 'active' : ''; ?>">
                                <i class="fa fa-certificate"></i>
                                Certificate Management
                                <span class="chapter-number">Ch.7</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=input-conf.html" class="<?php echo $doc_page == 'input-conf.html' ? 'active' : ''; ?>">
                                <i class="fa fa-cog"></i>
                                Input Configuration
                                <span class="chapter-number">Ch. 8</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=output-conf.html" class="<?php echo $doc_page == 'output-conf.html' ? 'active' : ''; ?>">
                                <i class="fa fa-cog"></i>
                                Output Configuration
                                <span class="chapter-number">Ch. 9</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=cle.html" class="<?php echo $doc_page == 'cle.html' ? 'active' : ''; ?>">
                                <i class="fa fa-code-branch"></i>
                                Conditional Logic Engine
                                <span class="chapter-number">Ch. 10</span>
                            </a>
                        </li>
                        
                        <li>
                            <a href="manual.php?page=tunnel.html" class="<?php echo $doc_page == 'tunnel.html' ? 'active' : ''; ?>">
                                <i class="fa fa-network-wired"></i>
                                TCP/TLS Tunnel
                                <span class="chapter-number">Ch. 11</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=snmp.html" class="<?php echo $doc_page == 'snmp.html' ? 'active' : ''; ?>">
                                <i class="fa fa-bug"></i>
                                SNMP 
                                <span class="chapter-number">Ch. 12</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=modbus.html" class="<?php echo $doc_page == 'modbus.html' ? 'active' : ''; ?>">
                                <i class="fa fa-plug"></i>
                                Modbus
                                <span class="chapter-number">Ch.13</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=dnp.html" class="<?php echo $doc_page == 'dnp.html' ? 'active' : ''; ?>">
                                <i class="fa fa-bolt"></i>
                                DNPv3
                                <span class="chapter-number">Ch.14</span>
                            </a>
                        </li>  
                        <li>
                            <a href="manual.php?page=mqtt-broker.html" class="<?php echo $doc_page == 'mqtt-broker.html' ? 'active' : ''; ?>">
                                <i class="fa fa-project-diagram"></i>
                                MQTT Broker
                                <span class="chapter-number">Ch.15</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=mqtt-pub.html" class="<?php echo $doc_page == 'mqtt-pub.html' ? 'active' : ''; ?>">
                                <i class="fa fa-project-diagram"></i>
                                MQTT Publisher
                                <span class="chapter-number">Ch.16</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=mqtt-sub.html" class="<?php echo $doc_page == 'mqtt-sub.html' ? 'active' : ''; ?>">
                                <i class="fa fa-project-diagram"></i>
                                MQTT Subscriber
                                <span class="chapter-number">Ch.17</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=dds-pub.html" class="<?php echo $doc_page == 'dds-pub.html' ? 'active' : ''; ?>">
                                <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span>
                                DDS Publisher 
                                <span class="chapter-number">Ch.18</span>
                            </a>
                        </li> 
                        <li>
                            <a href="manual.php?page=dds-sub.html" class="<?php echo $doc_page == 'dds-sub.html' ? 'active' : ''; ?>">
                                <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span>
                                DDS Subscriber
                                <span class="chapter-number">Ch.19</span>
                            </a>
                        </li> 
                        <li>
                            <a href="manual.php?page=opcua-server.html" class="<?php echo $doc_page == 'opcua-server.html' ? 'active' : ''; ?>">
                                <i class="fa fa-industry"></i>
                                OPC UA Server 
                                <span class="chapter-number">Ch.20</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=opcua-client.html" class="<?php echo $doc_page == 'opcua-client.html' ? 'active' : ''; ?>">
                                <i class="fa fa-industry"></i>
                                OPC UA Client 
                                <span class="chapter-number">Ch.21</span>
                            </a>
                        </li>                         
                        <li>
                            <a href="manual.php?page=rest-api.html" class="<?php echo $doc_page == 'rest-api.html' ? 'active' : ''; ?>">
                                <i class="fa fa-cloud"></i>
                                REST API 
                                <span class="chapter-number">Ch.22</span>
                            </a>
                        </li>  
                        <li>
                            <a href="manual.php?page=connection-alarm.html" class="<?php echo $doc_page == 'connection-alarm.html' ? 'active' : ''; ?>">
                                <i class="fa fa-network-wired"></i>
                                Connection monitor & Alarm
                                <span class="chapter-number">Ch.23</span>
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=protocol-status.html" class="<?php echo $doc_page == 'protocol-status.html' ? 'active' : ''; ?>">
                                <i class="fa fa-network-wired"></i>
                                Protocol Status monitor 
                                <span class="chapter-number">Ch.24</span>
                            </a>
                        </li>                          
                        <li>
                            <a href="manual.php?page=firmwareupgrade.html" class="<?php echo $doc_page == 'firmwareupgrade.html' ? 'active' : ''; ?>">
                                <i class="fa fa-wrench"></i>
                                Fimware Upgrade   
                                <span class="chapter-number">Ch.25</span>
                            </a>
                        </li>
                    </ul>

                    <!-- ============================================================
                    RESOURCES SECTION
                    ============================================================ -->
                    <div class="sidebar-divider"></div>
                    
                    <div class="resources-header">
                        <i class="fa fa-fw fa-life-ring"></i> RESOURCES
                    </div>
                    
                    <ul>
                        <li>
                            <a href="manual.php?page=release-note.html" class="<?php echo $doc_page == 'release-note.html' ? 'active' : ''; ?>">
                                <i class="fa fa-file-alt"></i>
                                Release Notes
                            </a>
                        </li>
                        <li>
                            <a href="manual.php?page=faq.html" class="<?php echo $doc_page == 'faq.html' ? 'active' : ''; ?>">
                                <i class="fa fa-question-circle"></i>
                                FAQ
                            </a>
                        </li>
                    </ul>

                    <div class="sidebar-footer">
                        <i class="fa fa-version"></i> Documentation v2.0.0<br>
                        &copy; 2026 RLH Industries, Inc.
                    </div>
                </aside>

                <!-- ============================================================
                DOCUMENTATION CONTENT
                ============================================================ -->
                <div class="doc-content">
                    <div class="main-content">
                        
                        <!-- Navigation links -->
                        <div class="doc-nav-links">
                            <a href="overview.php" class="back-to-overview">
                                <i class="fa fa-arrow-left"></i> Back to Overview Dashboard
                            </a>
                            <a href="manual.php" class="back-to-doc">
                                <i class="fa fa-arrow-left"></i> Back to Documentation Home
                            </a>
                        </div>

                        <!-- ============================================================
                        LOAD THE DOCUMENTATION PAGE
                        ============================================================ -->
                        <?php
                        $doc_file = 'documentation/' . $doc_page;
                        if (file_exists($doc_file)) {
                            // Read the file and extract the main content
                            $content = file_get_contents($doc_file);
                            
                            // Remove header, sidebar, and footer includes
                            $content = preg_replace('/<div id="header"><\/div>/', '', $content);
                            $content = preg_replace('/<div id="sidebar"><\/div>/', '', $content);
                            $content = preg_replace('/<div id="footer"><\/div>/', '', $content);
                            
                            // Remove script includes that load header/sidebar/footer
                            $content = preg_replace('/<script[^>]*>.*?<\/script>/s', '', $content);
                            
                            // Remove the breadcrumb from the loaded content
                            $content = preg_replace('/<div class="breadcrumb">.*?<\/div>/s', '', $content);
                            
                            // Remove the main-wrapper div (we have our own wrapper)
                            $content = preg_replace('/<div class="main-wrapper">/', '', $content);
                            $content = preg_replace('/<\/div>\s*<!--\s*END\s*MAIN\s*WRAPPER\s*-->/', '', $content);
                            
                            // If this is the overview page, replace placeholders with actual data
                            if ($doc_page == 'overview.html') {
                                // Build the input cards HTML
                                $cards_html = '';
                                foreach ($result_array_in as $index => $input) {
                                    $i = $index + 1;
                                    $status = $input['status_value'];
                                    $name = htmlspecialchars($input['name']);
                                    $note = htmlspecialchars($input['note']);
                                    $statusClass = $status ? 'on' : 'off';
                                    $statusText = $status ? 'ON' : 'OFF';
                                    $icon = $status ? 'fa-check-circle' : 'fa-times-circle';
                                    $configPage = 'input-config.php?ch=' . $i;
                                    
                                    $cards_html .= '
                                        <a href="' . $configPage . '" class="overview-item ' . $statusClass . '" id="input_' . $i . '">
                                            <div class="overview-number">IN' . str_pad($i, 2, '0', STR_PAD_LEFT) . '</div>
                                            <div class="channel-strip ' . $statusClass . '" id="input_strip_' . $i . '"></div>
                                            <div class="status-badge">
                                                <i class="fa fa-fw ' . $icon . '"></i> ' . $statusText . '
                                            </div>
                                            <div class="overview-name" title="' . $name . '">
                                                <i class="fa fa-fw fa-tag"></i> ' . $name . '
                                            </div>
                                            <div class="overview-description" title="' . $note . '">
                                                <i class="fa fa-fw fa-info-circle"></i> ' . $note . '
                                            </div>
                                        </a>
                                    ';
                                }
                                
                                // Build the table rows HTML
                                $table_rows = '';
                                foreach ($result_array_in as $index => $input) {
                                    $i = $index + 1;
                                    $status = $input['status_value'];
                                    $name = htmlspecialchars($input['name']);
                                    $note = htmlspecialchars($input['note']);
                                    $statusClass = $status ? 'on' : 'off';
                                    $statusText = $status ? 'ON' : 'OFF';
                                    $configPage = 'input-config.php?ch=' . $i;
                                    
                                    $table_rows .= '
                                        <tr>
                                            <td>
                                                <a href="' . $configPage . '" class="channel-link">
                                                    <i class="fa fa-fw fa-arrow-down"></i> IN' . str_pad($i, 2, '0', STR_PAD_LEFT) . '
                                                </a>
                                            </td>
                                            <td id="input_status_' . $i . '">
                                                <div style="display: flex; align-items: center;">
                                                    <div class="led-strip ' . $statusClass . '" id="input_led_' . $i . '"></div>
                                                    <span style="font-weight: 600;">' . $statusText . '</span>
                                                </div>
                                            </td>
                                            <td id="input_name_' . $i . '" title="' . $name . '">
                                                <i class="fa fa-fw fa-tag"></i> ' . $name . '
                                            </td>
                                            <td id="input_note_' . $i . '" title="' . $note . '">
                                                <i class="fa fa-fw fa-info-circle"></i> ' . $note . '
                                            </td>
                                        </tr>
                                    ';
                                }
                                
                                // Replace placeholders with actual data
                                $content = str_replace('<!-- INPUT_CARDS_PLACEHOLDER -->', $cards_html, $content);
                                $content = str_replace('<!-- TABLE_ROWS_PLACEHOLDER -->', $table_rows, $content);
                                
                                // Replace the event log placeholder with actual data
                                $content = str_replace('<!-- EVENT_LOG_ROWS_PLACEHOLDER -->', $event_log_rows, $content);
                            }
                            
                            // Output the content
                            echo $content;
                        } else {
                            echo '<div class="coming-soon">';
                            echo '<i class="fa fa-exclamation-triangle"></i>';
                            echo '<h3>Page Not Found</h3>';
                            echo '<p>The requested documentation page could not be found.</p>';
                            echo '</div>';
                        }
                        ?>

                    </div>
                </div>
            </div>

        </div>
    </div>

    <?php $con->close(); ?>
    <?php require '_assets/includes/foot-include.php'; ?>

    <!-- ============================================================
    SCRIPTS
    ============================================================ -->
    <script src="https://code.jquery.com/jquery-3.6.0.min.js"></script>
    <script src="documentation/assets/js/main.js"></script>

    <script>
        $(function() {
            // Update active sidebar links based on current page
            var currentPage = '<?php echo $doc_page; ?>';
            $('.doc-sidebar ul li a').each(function() {
                var href = $(this).attr('href');
                if (href && href.indexOf(currentPage) !== -1) {
                    $(this).addClass('active');
                }
            });
        });
    </script>

</body>
</html>