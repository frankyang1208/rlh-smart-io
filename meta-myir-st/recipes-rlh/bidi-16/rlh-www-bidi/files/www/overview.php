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

// Get ALL inputs (0-11 for 12 inputs)
$sql_input = "SELECT * FROM input ORDER BY id LIMIT 12";
$results_input = mysqli_query($con, $sql_input);

$result_array_in = array();
while($row = mysqli_fetch_array($results_input)) {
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

// Get ALL outputs (0-11 for 12 outputs/relays)
$sql_output = "SELECT * FROM output ORDER BY id LIMIT 12";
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
    /* Card Container Styles */
    .overview-container {
        display: flex;
        flex-wrap: wrap;
        justify-content: flex-start;
        gap: 12px;
        padding: 15px 0;
    }

    .overview-item {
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

    .overview-item.on {
        border-left: 4px solid #28a745;
        background: #f8fff8;
    }

    .overview-item.off {
        border-left: 4px solid #dc3545;
        background: #fff8f8;
    }

    .overview-item:hover {
        transform: translateY(-3px);
        box-shadow: 0 6px 12px rgba(0,0,0,0.15);
        text-decoration: none;
        color: inherit;
    }

    .overview-number {
        font-size: 0.8em;
        color: #6c757d;
        margin-bottom: 8px;
        font-weight: 500;
        letter-spacing: 1px;
    }

    /* Industrial Channel Strip Indicator */
    .channel-strip {
        width: 100%;
        height: 4px;
        margin: 8px 0;
        border-radius: 2px;
    }
    
    .channel-strip.on {
        background: #28a745;
        box-shadow: 0 0 4px #28a745;
    }
    
    .channel-strip.off {
        background: #dc3545;
    }

    .status-badge {
        display: inline-block;
        padding: 3px 10px;
        border-radius: 14px;
        font-size: 0.7em;
        font-weight: 600;
        margin: 6px 0;
        font-family: 'Courier New', monospace;
        letter-spacing: 1px;
    }

    .overview-item.on .status-badge {
        background: #28a745;
        color: white;
    }

    .overview-item.off .status-badge {
        background: #dc3545;
        color: white;
    }

    .overview-name {
        font-size: 0.7em;
        color: #495057;
        margin: 4px 0 2px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
        font-weight: 500;
    }

    .overview-description {
        font-size: 0.65em;
        color: #6c757d;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
    }

    /* Section Header Styles */
    .section-header {
        margin-top: 20px;
        margin-bottom: 10px;
        padding-bottom: 8px;
        border-bottom: 2px solid #dee2e6;
    }
    
    .section-header:first-of-type {
        margin-top: 0;
    }

    .section-header h3 {
        font-size: 1.3rem;
        margin: 0;
        color: #495057;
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

    /* Industrial LED strip for table */
    .led-strip {
        display: inline-block;
        width: 20px;
        height: 20px;
        vertical-align: middle;
        margin-right: 8px;
        border-radius: 2px;
    }
    
    .led-strip.on {
        background: #28a745;
        box-shadow: 0 0 3px #28a745;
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
        
        .led-strip {
            width: 14px;
            height: 14px;
        }
        
        .table-view .table td:nth-child(3),
        .table-view .table td:nth-child(4) {
            max-width: 120px;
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

    @media (max-width: 1400px) {
        .overview-item {
            flex: 0 0 calc((100% - 72px) / 7);
        }
    }

    @media (max-width: 1200px) {
        .overview-item {
            flex: 0 0 calc((100% - 60px) / 6);
        }
    }

    @media (max-width: 992px) {
        .overview-item {
            flex: 0 0 calc((100% - 48px) / 5);
        }
    }

    @media (max-width: 768px) {
        .view-selector {
            flex-direction: column;
            align-items: flex-start;
        }
        .overview-item {
            flex: 0 0 calc((100% - 36px) / 4);
        }
    }

    @media (max-width: 576px) {
        .overview-item {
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
                        <!-- Card View -->
                        <div id="gaugeView" class="gauge-view active">
                            
                            <!-- Inputs Section -->
                            <div class="section-header">
                                <h3><i class="fa fa-fw fa-arrow-down"></i> Inputs</h3>
                            </div>
                            <div id="inputContainer" class="overview-container">
                                <?php for ($i = 0; $i < 12; $i++): 
                                    $input = isset($result_array_in[$i]) ? $result_array_in[$i] : null;
                                    $status = $input ? $input['status_value'] : 0;
                                    $name = $input ? htmlspecialchars($input['name']) : "Input " . ($i + 1);
                                    $note = $input ? htmlspecialchars($input['note']) : "No description";
                                    $statusClass = $status ? 'on' : 'off';
                                    $configPage = 'input-config.php?ch=' . ($i + 1);
                                ?>
                                <a href="<?= $configPage ?>" class="overview-item <?= $statusClass ?>" id="input_<?= $i + 1 ?>">
                                    <div class="overview-number">IN<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?></div>
                                    <div class="channel-strip <?= $statusClass ?>" id="input_strip_<?= $i + 1 ?>"></div>
                                    <div class="status-badge">
                                        <?= $status ? 'ON' : 'OFF' ?>
                                    </div>
                                    <div class="overview-name" title="<?= $name ?>"><?= $name ?></div>
                                    <div class="overview-description" title="<?= $note ?>"><?= $note ?></div>
                                </a>
                                <?php endfor; ?>
                            </div>
                            
                            <!-- Outputs Section -->
                            <div class="section-header">
                                <h3><i class="fa fa-fw fa-arrow-up"></i> Relays</h3>
                            </div>
                            <div id="outputContainer" class="overview-container">
                                <?php for ($i = 0; $i < 12; $i++): 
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
                                        <?= $status ? 'ON' : 'OFF' ?>
                                    </div>
                                    <div class="overview-name" title="<?= $name ?>"><?= $name ?></div>
                                    <div class="overview-description" title="<?= $note ?>"><?= $note ?></div>
                                </a>
                                <?php endfor; ?>
                            </div>
                        </div>

                        <!-- Table View -->
                        <div id="tableView" class="table-view">
                            <div class="table-responsive">
                                <!-- Inputs Table -->
                                <h3 style="margin-top: 0; margin-bottom: 10px;"><i class="fa fa-fw fa-arrow-down"></i> Inputs</h3>
                                <table class="table" id="input-table">
                                    <thead>
                                        <tr>
                                            <th>Channel</th>
                                            <th>Status</th>
                                            <th>Name</th>
                                            <th>Description</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <?php for ($i = 0; $i < 12; $i++): 
                                            $input = isset($result_array_in[$i]) ? $result_array_in[$i] : null;
                                            $status_value = $input ? $input['status_value'] : 0;
                                            $name = $input ? htmlspecialchars($input['name']) : "Input " . ($i + 1);
                                            $note = $input ? htmlspecialchars($input['note']) : "No description";
                                            $configPage = 'input-config.php?ch=' . ($i + 1);
                                        ?>
                                        <tr>
                                            <td>
                                                <a href="<?= $configPage ?>" class="channel-link">
                                                    <i class="fa fa-fw fa-arrow-down"></i> IN<?= str_pad($i + 1, 2, '0', STR_PAD_LEFT) ?>
                                                </a>
                                            </td>
                                            <td id="input_status_<?= $i + 1 ?>">
                                                <div style="display: flex; align-items: center;">
                                                    <div class="led-strip <?= $status_value ? 'on' : 'off' ?>" id="input_led_<?= $i + 1 ?>"></div>
                                                    <span style="font-weight: 600;"><?= $status_value ? 'ON' : 'OFF' ?></span>
                                                </div>
                                             </td>
                                            <td id="input_name_<?= $i + 1 ?>" title="<?= $name ?>"><?= $name ?></td>
                                            <td id="input_note_<?= $i + 1 ?>" title="<?= $note ?>"><?= $note ?></td>
                                        </tr>
                                        <?php endfor; ?>
                                    </tbody>
                                </table>
                                
                                <!-- Outputs Table -->
                                <h3 style="margin-top: 20px; margin-bottom: 10px;"><i class="fa fa-fw fa-arrow-up"></i> Relays</h3>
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
                                        <?php for ($i = 0; $i < 12; $i++): 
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
                                            <td id="output_name_<?= $i + 1 ?>" title="<?= $name ?>"><?= $name ?></td>
                                            <td id="output_note_<?= $i + 1 ?>" title="<?= $note ?>"><?= $note ?></td>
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
        // Fetch input status
        fetch('get-input-status.php')
            .then(response => response.json())
            .then(inputData => {
                if (inputData && inputData.length > 0) {
                    inputData.forEach((input, index) => {
                        const inputNumber = index + 1;
                        const isOn = input.status == 1;
                        
                        // Update card view - strip
                        const inputStrip = document.getElementById(`input_strip_${inputNumber}`);
                        if (inputStrip) {
                            if (isOn) {
                                inputStrip.classList.remove('off');
                                inputStrip.classList.add('on');
                            } else {
                                inputStrip.classList.remove('on');
                                inputStrip.classList.add('off');
                            }
                        }
                        
                        const inputItem = document.getElementById(`input_${inputNumber}`);
                        if (inputItem) {
                            if (!isOn) {
                                inputItem.classList.remove('on');
                                inputItem.classList.add('off');
                            } else {
                                inputItem.classList.remove('off');
                                inputItem.classList.add('on');
                            }
                            
                            const statusBadge = inputItem.querySelector('.status-badge');
                            if (statusBadge) {
                                statusBadge.textContent = !isOn ? 'OFF' : 'ON';
                            }
                            
                            const nameDiv = inputItem.querySelector('.overview-name');
                            const descDiv = inputItem.querySelector('.overview-description');
                            if (nameDiv && input.name) {
                                nameDiv.textContent = input.name;
                                nameDiv.title = input.name;
                            }
                            if (descDiv && input.note) {
                                descDiv.textContent = input.note;
                                descDiv.title = input.note;
                            }
                        }
                        
                        // Update table view - LED strip
                        const inputLed = document.getElementById(`input_led_${inputNumber}`);
                        if (inputLed) {
                            if (isOn) {
                                inputLed.classList.remove('off');
                                inputLed.classList.add('on');
                            } else {
                                inputLed.classList.remove('on');
                                inputLed.classList.add('off');
                            }
                        }
                        
                        const statusCell = document.getElementById(`input_status_${inputNumber}`);
                        if (statusCell) {
                            const statusSpan = statusCell.querySelector('span');
                            if (statusSpan) {
                                statusSpan.textContent = !isOn ? 'OFF' : 'ON';
                            }
                        }
                        
                        const nameCell = document.getElementById(`input_name_${inputNumber}`);
                        const noteCell = document.getElementById(`input_note_${inputNumber}`);
                        if (nameCell && input.name) {
                            nameCell.textContent = input.name;
                            nameCell.title = input.name;
                        }
                        if (noteCell && input.note) {
                            noteCell.textContent = input.note;
                            noteCell.title = input.note;
                        }
                    });
                }
            })
            .catch(error => {
                console.error('Error refreshing input status:', error);
            });
        
        // Fetch output status
        fetch('get-output-status.php')
            .then(response => response.json())
            .then(outputData => {
                if (outputData && outputData.length > 0) {
                    outputData.forEach((output, index) => {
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
                                statusBadge.textContent = !isOn ? 'OFF' : 'ON';
                            }
                            
                            const nameDiv = outputItem.querySelector('.overview-name');
                            const descDiv = outputItem.querySelector('.overview-description');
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