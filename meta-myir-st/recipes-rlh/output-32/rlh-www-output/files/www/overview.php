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

if ($_SESSION['id'] == 2) { // user is the guest and can only view the overview page
	header('Location: overview.php');
	exit();
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// get current values for page
$sql2 = "SELECT * FROM output ORDER BY id LIMIT 32";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array[] = $row2;
}

// replace status value with ON or OFF
foreach($result_array as &$value) {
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
	<title>Output Overview</title>
    <!-- Local Font Awesome -->
    <link rel="stylesheet" href="_assets/font-awesome/css/font-awesome.min.css">
    <style>
    /* Simple Card Style - Slightly Larger */
    .output-container {
        display: flex;
        flex-wrap: wrap;
        justify-content: flex-start;
        gap: 12px;
        padding: 15px 0;
    }

    .output-item {
        flex: 0 0 calc((100% - 84px) / 8);
        width: calc((100% - 84px) / 8);
        min-width: 105px;
        max-width: 125px;
        text-align: center;
        background: white;
        border-radius: 8px;
        padding: 12px 6px 10px;
        box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        transition: all 0.2s ease;
        border: 1px solid #e0e0e0;
        box-sizing: border-box;
        cursor: pointer;
        text-decoration: none;
        color: inherit;
        display: block;
    }

    .output-item.output-on {
        border-left: 4px solid #28a745;
        background: #f8fff8;
    }

    .output-item.output-off {
        border-left: 4px solid #dc3545;
        background: #fff8f8;
    }

    .output-item:hover {
        transform: translateY(-3px);
        box-shadow: 0 6px 12px rgba(0,0,0,0.15);
        text-decoration: none;
        color: inherit;
    }

    .output-number {
        font-size: 0.8em;
        color: #6c757d;
        margin-bottom: 6px;
        font-weight: 500;
    }

    .status-badge {
        display: inline-block;
        padding: 3px 10px;
        border-radius: 14px;
        font-size: 0.7em;
        font-weight: 600;
        margin: 6px 0;
    }

    .output-item.output-on .status-badge {
        background: #28a745;
        color: white;
    }

    .output-item.output-off .status-badge {
        background: #dc3545;
        color: white;
    }

    .output-name {
        font-size: 0.7em;
        color: #495057;
        margin: 4px 0 2px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
        font-weight: 500;
    }

    .output-description {
        font-size: 0.65em;
        color: #6c757d;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
    }

    .output-icon {
        font-size: 1.2em;
        margin: 4px 0;
    }

    .output-item.output-on .output-icon {
        color: #28a745;
    }

    .output-item.output-off .output-icon {
        color: #dc3545;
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

    /* ===== IMPROVED TABLE STYLES ===== */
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

    /* Channel column styling */
    .channel-link {
        display: inline-flex;
        align-items: center;
        background: #e9ecef;
        color: #495057;
        font-weight: 600;
        padding: 6px 12px;
        border-radius: 20px;
        text-decoration: none;
        transition: all 0.2s ease;
        font-size: 0.85rem;
        border: 1px solid #dee2e6;
    }

    .channel-link i {
        margin-right: 6px;
        font-size: 0.8rem;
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

    /* Status column styling */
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

    /* Name and description columns */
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

    /* Add subtle animation to status changes */
    @keyframes status-pulse {
        0% { transform: scale(1); }
        50% { transform: scale(1.02); }
        100% { transform: scale(1); }
    }

    .status-on, .status-off {
        animation: status-pulse 0.3s ease;
    }

    /* Responsive table */
    @media (max-width: 768px) {
        .table-view .table {
            font-size: 0.85rem;
        }
        
        .table-view .table td {
            padding: 8px 6px;
        }
        
        .channel-link {
            padding: 4px 8px;
            font-size: 0.75rem;
        }
        
        .status-on, .status-off {
            padding: 4px 8px;
            font-size: 0.75rem;
        }
        
        .table-view .table td:nth-child(3),
        .table-view .table td:nth-child(4) {
            max-width: 120px;
        }
    }

    /* Scrollable table container */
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

    /* Responsive */
    @media (max-width: 1400px) {
        .output-item {
            flex: 0 0 calc((100% - 72px) / 7);
        }
    }

    @media (max-width: 1200px) {
        .output-item {
            flex: 0 0 calc((100% - 60px) / 6);
        }
    }

    @media (max-width: 992px) {
        .output-item {
            flex: 0 0 calc((100% - 48px) / 5);
        }
    }

    @media (max-width: 768px) {
        .view-selector {
            flex-direction: column;
            align-items: flex-start;
        }
        .output-item {
            flex: 0 0 calc((100% - 36px) / 4);
        }
    }

    @media (max-width: 576px) {
        .output-item {
            flex: 0 0 calc((100% - 24px) / 3);
        }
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
                        <!-- Card View - Clickable cards linking to config pages -->
                        <div id="gaugeView" class="gauge-view active">
                            <div id="gaugeContainer" class="output-container">
                                <?php for ($i = 0; $i < 24; $i++): 
                                    $output = isset($result_array[$i]) ? $result_array[$i] : null;
                                    $status = $output ? $output['status_value'] : 0;
                                    $name = $output ? htmlspecialchars($output['name']) : "Output " . ($i + 1);
                                    $note = $output ? htmlspecialchars($output['note']) : "No description";
                                    $statusClass = $status ? 'output-on' : 'output-off';
                                    $configPage = 'relay-config.php?ch=' . ($i + 1);
                                ?>
                                <a href="<?= $configPage ?>" class="output-item <?= $statusClass ?>" id="output_<?= $i + 1 ?>">
                                    <div class="output-number">CH<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?></div>
                                    <div class="output-icon">
                                        <i class="fa <?= $status ? 'fa-toggle-on' : 'fa-toggle-off' ?>"></i>
                                    </div>
                                    <div class="status-badge">
                                        <?= $status ? 'ON' : 'OFF' ?>
                                    </div>
                                    <div class="output-name" title="<?= $name ?>"><?= $name ?></div>
                                    <div class="output-description" title="<?= $note ?>"><?= $note ?></div>
                                </a>
                                <?php endfor; ?>
                            </div>
                        </div>

                        <!-- IMPROVED Table View -->
                        <div id="tableView" class="table-view">
                            <div class="table-responsive">
                                <table class="table">
                                    <thead>
                                        <tr>
                                            <th>Channel</th>
                                            <th>Status</th>
                                            <th>Name</th>
                                            <th>Description</th>
                                         </tr>
                                    </thead>
                                    <tbody>
                                        <?php for ($i = 0; $i < 24; $i++): 
                                            $output = isset($result_array[$i]) ? $result_array[$i] : null;
                                            $status_value = $output ? $output['status_value'] : 0;
                                            $name = $output ? htmlspecialchars($output['name']) : "Output " . ($i + 1);
                                            $note = $output ? htmlspecialchars($output['note']) : "No description";
                                            $configPage = 'relay-config.php?ch=' . ($i + 1);
                                        ?>
                                        <tr>
                                            <td>
                                                <a href="<?= $configPage ?>" class="channel-link">
                                                    CH<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?>
                                                </a>
                                            </td>
                                            <td id="status_<?= $i + 1 ?>">
                                                <?php if ($status_value): ?>
                                                    <span class="status-on">
                                                        <i class="fa fa-check-circle"></i> ON
                                                    </span>
                                                <?php else: ?>
                                                    <span class="status-off">
                                                        <i class="fa fa-times-circle"></i> OFF
                                                    </span>
                                                <?php endif; ?>
                                            </td>
                                            <td id="name_<?= $i + 1 ?>" title="<?= $name ?>"><?= $name ?></td>
                                            <td id="note_<?= $i + 1 ?>" title="<?= $note ?>"><?= $note ?></td>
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
        
        localStorage.setItem('outputViewPreference', view);
    }
    
    function refreshOutputStatus() {
        fetch('get-output-status.php')
            .then(response => response.json())
            .then(data => {
                if (data && data.length > 0) {
                    data.forEach((output, index) => {
                        const outputNumber = index + 1;
                        
                        // Update card view
                        const outputItem = document.getElementById(`output_${outputNumber}`);
                        if (outputItem) {
                            if (output.status == 0) {
                                outputItem.classList.remove('output-on');
                                outputItem.classList.add('output-off');
                            } else {
                                outputItem.classList.remove('output-off');
                                outputItem.classList.add('output-on');
                            }
                            
                            const statusBadge = outputItem.querySelector('.status-badge');
                            if (statusBadge) {
                                statusBadge.textContent = output.status == 0 ? 'OFF' : 'ON';
                            }
                            
                            const icon = outputItem.querySelector('.output-icon i');
                            if (icon) {
                                icon.className = output.status == 0 ? 'fa fa-toggle-off' : 'fa fa-toggle-on';
                            }
                            
                            const nameDiv = outputItem.querySelector('.output-name');
                            const descDiv = outputItem.querySelector('.output-description');
                            if (nameDiv && output.name) {
                                nameDiv.textContent = output.name;
                                nameDiv.title = output.name;
                            }
                            if (descDiv && output.note) {
                                descDiv.textContent = output.note;
                                descDiv.title = output.note;
                            }
                        }
                        
                        // Update table view
                        const statusCell = document.getElementById(`status_${outputNumber}`);
                        if (statusCell) {
                            if (output.status == 0) {
                                statusCell.innerHTML = '<span class="status-off"><i class="fa fa-times-circle"></i> OFF</span>';
                            } else {
                                statusCell.innerHTML = '<span class="status-on"><i class="fa fa-check-circle"></i> ON</span>';
                            }
                        }
                        
                        const nameCell = document.getElementById(`name_${outputNumber}`);
                        const noteCell = document.getElementById(`note_${outputNumber}`);
                        if (nameCell && output.name) {
                            nameCell.textContent = output.name;
                            nameCell.title = output.name;
                        }
                        if (noteCell && output.note) {
                            noteCell.textContent = output.note;
                            noteCell.title = output.note;
                        }
                    });
                }
            })
            .catch(error => {
                console.error('Error:', error);
            });
    }
    
    let intervalId = null;
    let currentInterval = 2000;
    
    function startAutoRefresh(interval) {
        if (intervalId) {
            clearInterval(intervalId);
        }
        refreshOutputStatus();
        intervalId = setInterval(refreshOutputStatus, interval);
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
        const savedView = localStorage.getItem('outputViewPreference');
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