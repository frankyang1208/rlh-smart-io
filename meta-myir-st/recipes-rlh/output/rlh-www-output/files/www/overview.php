<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),  // true if HTTPS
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

// Get ALL outputs (0-7 for 8 outputs/relays)
$sql_output = "SELECT * FROM output ORDER BY id LIMIT 8";
$results_output = mysqli_query($con, $sql_output);

$result_array_out = array();
while($row = mysqli_fetch_array($results_output)) {
    $result_array_out[] = $row;
}

// Add status_value for outputs
foreach($result_array_out as &$value) {
    if($value['status'] == 0) {
        $value['status'] = '<span class="status-off"><i class="fa fa-fw fa-times-circle"></i> OFF</span>';
        $value['status_value'] = 0;
    } else {
        $value['status'] = '<span class="status-on"><i class="fa fa-fw fa-check-circle"></i> ON</span>';
        $value['status_value'] = 1;
    }
}
?>

<?php require '_assets/includes/head-include.php'; ?>
<!DOCTYPE html>

<html>
<head>
    <title>Overview</title>
    <!-- Local Font Awesome -->
    <link rel="stylesheet" href="_assets/font-awesome/css/font-awesome.min.css">
    <style>
    /* Card Container Styles - Optimized for 8 items */
    .overview-container {
        display: flex;
        flex-wrap: wrap;
        justify-content: center;
        gap: 20px;
        padding: 20px 0;
    }

    .overview-item {
        flex: 0 0 calc((100% - 140px) / 8);
        width: calc((100% - 140px) / 8);
        min-width: 130px;
        max-width: 160px;
        text-align: center;
        background: white;
        border-radius: 12px;
        padding: 20px 10px 15px;
        box-shadow: 0 4px 8px rgba(0,0,0,0.1);
        transition: all 0.3s ease;
        border: 1px solid #e0e0e0;
        box-sizing: border-box;
        cursor: pointer;
        text-decoration: none;
        color: inherit;
        display: block;
    }

    .overview-item.on {
        border-left: 5px solid #28a745;
        background: linear-gradient(135deg, #f8fff8 0%, #ffffff 100%);
        box-shadow: 0 6px 12px rgba(40,167,69,0.15);
    }

    .overview-item.off {
        border-left: 5px solid #dc3545;
        background: linear-gradient(135deg, #fff8f8 0%, #ffffff 100%);
        box-shadow: 0 6px 12px rgba(220,53,69,0.1);
    }

    .overview-item:hover {
        transform: translateY(-5px);
        box-shadow: 0 12px 20px rgba(0,0,0,0.15);
        text-decoration: none;
        color: inherit;
    }

    .overview-number {
        font-size: 1.1em;
        color: #495057;
        margin-bottom: 12px;
        font-weight: 700;
        letter-spacing: 1px;
        text-transform: uppercase;
    }

    /* Industrial Channel Strip Indicator - Larger */
    .channel-strip {
        width: 100%;
        height: 6px;
        margin: 12px 0;
        border-radius: 3px;
        transition: all 0.2s ease;
    }
    
    .channel-strip.on {
        background: #28a745;
        box-shadow: 0 0 6px #28a745;
    }
    
    .channel-strip.off {
        background: #dc3545;
    }

    .status-badge {
        display: inline-block;
        padding: 6px 16px;
        border-radius: 20px;
        font-size: 0.85em;
        font-weight: 700;
        margin: 10px 0 8px;
        font-family: 'Courier New', monospace;
        letter-spacing: 1px;
        transition: all 0.2s ease;
    }

    .overview-item.on .status-badge {
        background: #28a745;
        color: white;
        box-shadow: 0 2px 6px rgba(40,167,69,0.3);
    }

    .overview-item.off .status-badge {
        background: #dc3545;
        color: white;
        box-shadow: 0 2px 6px rgba(220,53,69,0.3);
    }

    .overview-name {
        font-size: 0.85em;
        color: #495057;
        margin: 8px 0 4px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
        font-weight: 600;
    }

    .overview-description {
        font-size: 0.75em;
        color: #6c757d;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
        margin-top: 4px;
    }

    /* Section Header Styles */
    .section-header {
        margin-top: 20px;
        margin-bottom: 15px;
        padding-bottom: 10px;
        border-bottom: 2px solid #dee2e6;
    }
    
    .section-header:first-of-type {
        margin-top: 0;
    }

    .section-header h3 {
        font-size: 1.5rem;
        margin: 0;
        color: #2c3e50;
        font-weight: 600;
    }

    .section-header h3 i {
        margin-right: 10px;
        color: #007bff;
    }

    /* View selector styles */
    .view-selector {
        display: flex;
        align-items: center;
        gap: 10px;
    }

    .view-selector .btn-group {
        margin-left: 10px;
    }

    .view-selector .btn.active {
        background-color: #007bff;
        color: white;
        border-color: #0056b3;
    }

    .card-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
    }

    /* View containers */
    .gauge-view, .table-view {
        display: none;
    }

    .gauge-view.active, .table-view.active {
        display: block;
    }

    .content {
        padding: 1.5rem;
    }

    .mb-4 {
        margin-bottom: 1.5rem;
    }

    /* Table Styles - Industrial Control Theme */
    .table-view .table {
        width: 100%;
        background: white;
        border-radius: 10px;
        overflow: hidden;
        box-shadow: 0 4px 12px rgba(0,0,0,0.08);
        border-collapse: separate;
        border-spacing: 0;
        font-size: 0.95rem;
    }

    .table-view .table thead th {
        background: linear-gradient(135deg, #2c3e50, #1e2a36);
        color: white;
        font-weight: 600;
        text-transform: uppercase;
        font-size: 0.85rem;
        letter-spacing: 0.5px;
        padding: 14px 12px;
        border: none;
        position: sticky;
        top: 0;
        z-index: 10;
    }

    .table-view .table thead th:first-child {
        border-top-left-radius: 10px;
    }

    .table-view .table thead th:last-child {
        border-top-right-radius: 10px;
    }

    .table-view .table tbody tr {
        transition: all 0.2s ease;
        border-bottom: 1px solid #e9ecef;
    }

    .table-view .table tbody tr:nth-child(even) {
        background-color: #f8f9fa;
    }

    .table-view .table tbody tr:hover {
        background-color: #e3f2fd;
        transform: scale(1.002);
        box-shadow: 0 2px 8px rgba(0,123,255,0.1);
    }

    .table-view .table td {
        padding: 12px;
        vertical-align: middle;
        border: none;
        color: #495057;
    }

    .channel-link {
        display: inline-flex;
        align-items: center;
        background: #e9ecef;
        color: #495057;
        font-weight: 600;
        padding: 8px 16px;
        border-radius: 25px;
        text-decoration: none;
        transition: all 0.2s ease;
        font-size: 0.9rem;
        border: 1px solid #dee2e6;
    }

    .channel-link i {
        margin-right: 8px;
        font-size: 1rem;
        color: #6c757d;
    }

    .channel-link:hover {
        background: #007bff;
        color: white;
        border-color: #007bff;
        transform: translateY(-2px);
        box-shadow: 0 4px 8px rgba(0,123,255,0.2);
    }

    .channel-link:hover i {
        color: white;
    }

    /* Industrial LED strip for table */
    .led-strip {
        display: inline-block;
        width: 24px;
        height: 24px;
        vertical-align: middle;
        margin-right: 10px;
        border-radius: 3px;
    }
    
    .led-strip.on {
        background: #28a745;
        box-shadow: 0 0 4px #28a745;
    }
    
    .led-strip.off {
        background: #dc3545;
    }

    .status-on, .status-off {
        display: inline-flex;
        align-items: center;
        padding: 6px 14px;
        border-radius: 30px;
        font-weight: 600;
        font-size: 0.85rem;
        letter-spacing: 0.3px;
        box-shadow: 0 2px 4px rgba(0,0,0,0.05);
    }

    .status-on {
        background: #d4edda;
        color: #155724;
        border-left: 3px solid #28a745;
    }

    .status-off {
        background: #f8d7da;
        color: #721c24;
        border-left: 3px solid #dc3545;
    }

    .status-on i, .status-off i {
        margin-right: 6px;
        font-size: 0.9rem;
    }

    .status-on i {
        color: #28a745;
    }

    .status-off i {
        color: #dc3545;
    }

    .table-view .table td:nth-child(3),
    .table-view .table td:nth-child(4) {
        font-weight: 500;
        max-width: 200px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
    }

    .table-view .table td:nth-child(3) {
        color: #2c3e50;
        font-weight: 600;
    }

    .table-view .table td:nth-child(4) {
        color: #6c757d;
        font-style: italic;
    }

    @keyframes status-pulse {
        0% { transform: scale(1); }
        50% { transform: scale(1.02); }
        100% { transform: scale(1); }
    }

    .status-on, .status-off {
        animation: status-pulse 0.3s ease;
    }

    @media (max-width: 1400px) {
        .overview-item {
            flex: 0 0 calc((100% - 100px) / 6);
            min-width: 120px;
        }
    }

    @media (max-width: 1200px) {
        .overview-item {
            flex: 0 0 calc((100% - 80px) / 5);
            min-width: 110px;
        }
    }

    @media (max-width: 992px) {
        .overview-item {
            flex: 0 0 calc((100% - 60px) / 4);
            min-width: 100px;
        }
        
        .overview-number {
            font-size: 0.95em;
        }
        
        .status-badge {
            padding: 5px 12px;
            font-size: 0.75em;
        }
    }

    @media (max-width: 768px) {
        .view-selector {
            flex-direction: column;
            align-items: flex-start;
        }
        .overview-item {
            flex: 0 0 calc((100% - 40px) / 3);
            min-width: 95px;
            padding: 15px 8px 12px;
        }
        
        .overview-number {
            font-size: 0.85em;
        }
        
        .status-badge {
            padding: 4px 10px;
            font-size: 0.7em;
        }
        
        .overview-name {
            font-size: 0.75em;
        }
        
        .overview-description {
            font-size: 0.65em;
        }
    }

    @media (max-width: 576px) {
        .overview-item {
            flex: 0 0 calc((100% - 30px) / 2);
            min-width: 85px;
        }
    }

    .table-responsive {
        border-radius: 10px;
        max-height: 600px;
        overflow-y: auto;
        scrollbar-width: thin;
        scrollbar-color: #007bff #e9ecef;
    }

    .table-responsive::-webkit-scrollbar {
        width: 8px;
        height: 8px;
    }

    .table-responsive::-webkit-scrollbar-track {
        background: #e9ecef;
        border-radius: 4px;
    }

    .table-responsive::-webkit-scrollbar-thumb {
        background: #007bff;
        border-radius: 4px;
    }

    .table-responsive::-webkit-scrollbar-thumb:hover {
        background: #0056b3;
    }
    </style>
</head>

<body class="bg-light overview_page">
    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">

            <div class="mb-4">
                <div class="card">
                    <div class="card-header bg-white font-weight-bold">
                        <div class="view-selector">
                            <span>View Mode:</span>
                            <div class="btn-group" role="group">
                                <button type="button" class="btn btn-sm btn-outline-primary active" id="gaugeViewBtn" onclick="switchView('gauge')">
                                    <i class="fa fa-fw fa-th"></i> Card View
                                </button>
                                <button type="button" class="btn btn-sm btn-outline-primary" id="tableViewBtn" onclick="switchView('table')">
                                    <i class="fa fa-fw fa-table"></i> Table View
                                </button>
                            </div>
                            <form class="form-inline ml-3">
                                <label for="updateInterval" class="mb-0 mr-2">Refresh:</label>
                                <input type="number" id="updateInterval" class="form-control form-control-sm mr-2" min="500" value="2000" style="width: 70px;">
                                <button type="button" class="btn btn-sm btn-outline-primary" onclick="changeInterval()">Apply</button>
                            </form>
                        </div>
                    </div>
                    <div class="card-body">
                        <!-- Card View -->
                        <div id="gaugeView" class="gauge-view active">
                            
                            <!-- Relays Section Only -->
                            <div class="section-header">
                                <h3><i class="fa fa-fw fa-arrow-up"></i> Relays (1-8)</h3>
                            </div>
                            <div id="outputContainer" class="overview-container">
                                <?php for ($i = 0; $i < 8; $i++): 
                                    $output = isset($result_array_out[$i]) ? $result_array_out[$i] : null;
                                    $status = $output ? $output['status_value'] : 0;
                                    $name = $output ? htmlspecialchars($output['name']) : "Relay " . ($i + 1);
                                    $note = $output ? htmlspecialchars($output['note']) : "No description";
                                    $statusClass = $status ? 'on' : 'off';
                                    $configPage = 'relay-config.php?ch=' . ($i + 1);
                                ?>
                                <a href="<?= $configPage ?>" class="overview-item <?= $statusClass ?>" id="output_<?= $i + 1 ?>">
                                    <div class="overview-number">OUT<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?></div>
                                    <div class="channel-strip <?= $statusClass ?>" id="output_strip_<?= $i + 1 ?>"></div>
                                    <div class="status-badge">
                                        <i class="fa fa-fw <?= $status ? 'fa-check-circle' : 'fa-times-circle' ?>"></i>
                                        <?= $status ? 'ON' : 'OFF' ?>
                                    </div>
                                    <div class="overview-name" title="<?= $name ?>">
                                        <i class="fa fa-fw fa-tag"></i> <?= $name ?>
                                    </div>
                                    <div class="overview-description" title="<?= $note ?>">
                                        <i class="fa fa-fw fa-info-circle"></i> <?= $note ?>
                                    </div>
                                </a>
                                <?php endfor; ?>
                            </div>
                        </div>

                        <!-- Table View -->
                        <div id="tableView" class="table-view">
                            <div class="table-responsive">
                                <!-- Relays Table Only -->
                                <h3 style="margin-top: 0; margin-bottom: 10px;"><i class="fa fa-fw fa-arrow-up"></i> Relays (1-8)</h3>
                                <table class="table" id="output-table">
                                    <thead>
                                        <tr>
                                            <th>Channel</th>
                                            <th>Status</th>
                                            <th>Name</th>
                                            <th>Description</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <?php for ($i = 0; $i < 8; $i++): 
                                            $output = isset($result_array_out[$i]) ? $result_array_out[$i] : null;
                                            $status_value = $output ? $output['status_value'] : 0;
                                            $name = $output ? htmlspecialchars($output['name']) : "Relay " . ($i + 1);
                                            $note = $output ? htmlspecialchars($output['note']) : "No description";
                                            $configPage = 'relay-config.php?ch=' . ($i + 1);
                                        ?>
                                        <tr>
                                            <td>
                                                <a href="<?= $configPage ?>" class="channel-link">
                                                    <i class="fa fa-fw fa-arrow-up"></i> OUT<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?>
                                                </a>
                                            </td>
                                            <td id="output_status_<?= $i + 1 ?>">
                                                <div style="display: flex; align-items: center;">
                                                    <div class="led-strip <?= $status_value ? 'on' : 'off' ?>" id="output_led_<?= $i + 1 ?>"></div>
                                                    <span style="font-weight: 600;"><?= $status_value ? 'ON' : 'OFF' ?></span>
                                                </div>
                                              </td>
                                            <td id="output_name_<?= $i + 1 ?>" title="<?= $name ?>">
                                                <i class="fa fa-fw fa-tag"></i> <?= $name ?>
                                            </td>
                                            <td id="output_note_<?= $i + 1 ?>" title="<?= $note ?>">
                                                <i class="fa fa-fw fa-info-circle"></i> <?= $note ?>
                                            </td>
                                        </tr>
                                        <?php endfor; ?>
                                    </tbody>
                                </table>
                            </div>
                        </div>
                    </div>
                </div>
            </div>

            <!-- Event Log Snapshot -->
            <?php if ($_SESSION['id'] != 2): ?>
            <div class="mb-4">
                <div class="card">
                    <div class="card-header bg-white font-weight-bold d-flex justify-content-between align-items-center">
                        <span>Event Log Snapshot</span>
                        <div class="d-flex align-items-center gap-2">
                            <a href="event-log.php" class="btn btn-sm btn-outline-secondary">
                                <i class="fa fa-fw fa-file-alt"></i> See Full Event Log
                            </a>
                            <a href="export-event-log.php" class="btn btn-sm btn-outline-success">
                                Save Event Log (CSV)
                            </a>
                        </div>
                    </div>
                    <div class="card-body table-responsive">
                        <table id="event_log_table_overview" class="table table-striped mb-0">
                            <thead class="bg-dark text-light">
                                <tr><th>Date/Time</th><th>Message</th></tr>
                            </thead>
                            <tbody>
                                <?php
                                try {
                                    $sql = "SELECT * FROM event_log ORDER BY id DESC LIMIT 10";
                                    $results = mysqli_query($con, $sql);
                                    if ($results && mysqli_num_rows($results) > 0) {
                                        while ($row = mysqli_fetch_assoc($results)) {
                                            echo '<tr><td>' . htmlspecialchars($row['date_time']) . '</td><td>' . htmlspecialchars($row['log_text']) . '</td></tr>';
                                        }
                                    } else {
                                        echo '<tr><td colspan="2">No event log data available.</td></tr>';
                                    }
                                } catch (Throwable $e) {
                                    try {
                                        mysqli_query($con, "REPAIR TABLE event_log");
                                        $results = mysqli_query($con, $sql);
                                        if ($results && mysqli_num_rows($results) > 0) {
                                            while ($row = mysqli_fetch_assoc($results)) {
                                                echo '<tr><td>' . htmlspecialchars($row['date_time']) . '</td><td>' . htmlspecialchars($row['log_text']) . '</td></tr>';
                                            }
                                        } else {
                                            echo '<tr><td colspan="2">No event log data after repair.</td></tr>';
                                        }
                                    } catch (Throwable $repairException) {
                                        echo "<script>console.error('Repair failed: " . addslashes($repairException->getMessage()) . "');</script>";
                                        $con->query("UPDATE updated SET restore_factory=1");
                                        echo "<script>console.warn('Restore factory flag set in database.');</script>";
                                    }
                                }
                                ?>
                            </tbody>
                        </table>
                    </div>
                </div>
            </div>
            <?php endif; ?>
        </div>
    </div>
    
    <?php $con->close(); ?> 
    
    <?php require '_assets/includes/foot-include.php'; ?>
    
<script>
    let currentView = 'gauge';
    
    function switchView(view) {
        currentView = view;
        
        document.getElementById('gaugeViewBtn').classList.remove('active');
        document.getElementById('tableViewBtn').classList.remove('active');
        document.getElementById('gaugeView').classList.remove('active');
        document.getElementById('tableView').classList.remove('active');
        
        if (view === 'gauge') {
            document.getElementById('gaugeViewBtn').classList.add('active');
            document.getElementById('gaugeView').classList.add('active');
        } else {
            document.getElementById('tableViewBtn').classList.add('active');
            document.getElementById('tableView').classList.add('active');
        }
        
        localStorage.setItem('overviewViewPreference', view);
    }
    
    function refreshAllStatus() {
        // Fetch output status only (8 relays)
        fetch('get-output-status.php')
            .then(response => response.json())
            .then(outputData => {
                if (outputData && outputData.length > 0) {
                    outputData.forEach((output, index) => {
                        if (index >= 8) return; // Only process first 8 relays
                        const outputNumber = index + 1;
                        const isOn = output.status == 1;
                        
                        // Update card view
                        const outputStrip = document.getElementById(`output_strip_${outputNumber}`);
                        if (outputStrip) {
                            if (isOn) {
                                outputStrip.classList.remove('off');
                                outputStrip.classList.add('on');
                            } else {
                                outputStrip.classList.remove('on');
                                outputStrip.classList.add('off');
                            }
                        }
                        
                        const outputItem = document.getElementById(`output_${outputNumber}`);
                        if (outputItem) {
                            if (!isOn) {
                                outputItem.classList.remove('on');
                                outputItem.classList.add('off');
                            } else {
                                outputItem.classList.remove('off');
                                outputItem.classList.add('on');
                            }
                            
                            const statusBadge = outputItem.querySelector('.status-badge');
                            if (statusBadge) {
                                statusBadge.innerHTML = isOn ? 
                                    '<i class="fa fa-fw fa-check-circle"></i> ON' : 
                                    '<i class="fa fa-fw fa-times-circle"></i> OFF';
                            }
                            
                            const nameDiv = outputItem.querySelector('.overview-name');
                            const descDiv = outputItem.querySelector('.overview-description');
                            if (nameDiv && output.name) {
                                nameDiv.innerHTML = `<i class="fa fa-fw fa-tag"></i> ${output.name}`;
                                nameDiv.title = output.name;
                            }
                            if (descDiv && output.note) {
                                descDiv.innerHTML = `<i class="fa fa-fw fa-info-circle"></i> ${output.note}`;
                                descDiv.title = output.note;
                            }
                        }
                        
                        // Update table view
                        const outputLed = document.getElementById(`output_led_${outputNumber}`);
                        if (outputLed) {
                            if (isOn) {
                                outputLed.classList.remove('off');
                                outputLed.classList.add('on');
                            } else {
                                outputLed.classList.remove('on');
                                outputLed.classList.add('off');
                            }
                        }
                        
                        const statusCell = document.getElementById(`output_status_${outputNumber}`);
                        if (statusCell) {
                            const statusSpan = statusCell.querySelector('span');
                            if (statusSpan) {
                                statusSpan.textContent = !isOn ? 'OFF' : 'ON';
                            }
                        }
                        
                        const nameCell = document.getElementById(`output_name_${outputNumber}`);
                        const noteCell = document.getElementById(`output_note_${outputNumber}`);
                        if (nameCell && output.name) {
                            nameCell.innerHTML = `<i class="fa fa-fw fa-tag"></i> ${output.name}`;
                            nameCell.title = output.name;
                        }
                        if (noteCell && output.note) {
                            noteCell.innerHTML = `<i class="fa fa-fw fa-info-circle"></i> ${output.note}`;
                            noteCell.title = output.note;
                        }
                    });
                }
            })
            .catch(error => {
                console.error('Error refreshing output status:', error);
            });
    }
    
    let intervalId = null;
    let currentInterval = 2000;
    
    function startAutoRefresh(interval) {
        if (intervalId) {
            clearInterval(intervalId);
        }
        refreshAllStatus();
        intervalId = setInterval(refreshAllStatus, interval);
        currentInterval = interval;
    }
    
    function changeInterval() {
        const input = document.getElementById('updateInterval');
        const newInterval = parseInt(input.value);
        if (!isNaN(newInterval) && newInterval >= 500) {
            startAutoRefresh(newInterval);
        } else {
            alert("Please enter a valid interval (minimum 500 ms).");
        }
    }
    
    function loadViewPreference() {
        const savedView = localStorage.getItem('overviewViewPreference');
        if (savedView) {
            switchView(savedView);
        } else {
            switchView('gauge');
        }
    }
    
    document.addEventListener('DOMContentLoaded', function() {
        loadViewPreference();
        startAutoRefresh(2000);
    });
</script>
    
</body>
</html>