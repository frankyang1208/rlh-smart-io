<?php
require '_assets/includes/db-connection-include.php';
session_start();

if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get all publisher status - Only online and stale
$query = "SELECT publisher_name, status, topic, channel_count,
          last_port_status_bin, last_mapping_mask_bin, 
          messages_received, last_seen, first_seen 
          FROM mqtt_publisher_status 
          WHERE status IN ('online', 'stale')
          ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$result = mysqli_query($con, $query);

// Get summary statistics - Only online and stale
$stats_query = "SELECT 
                    COUNT(*) as total,
                    SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                    SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                FROM mqtt_publisher_status
                WHERE status IN ('online', 'stale')";
$stats_result = mysqli_query($con, $stats_query);
$stats = mysqli_fetch_assoc($stats_result);
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>MQTT Publisher Status - Industrial Control</title>
<style>
    :root {
        --industrial-bg: #1a1a2e;
        --industrial-card: #16213e;
        --industrial-border: #0f3460;
        --industrial-success: #00ff88;
        --industrial-warning: #ffaa00;
        --industrial-danger: #ff4444;
        --industrial-info: #00aaff;
        --industrial-text: #e0e0e0;
        --industrial-text-dim: #888888;
    }
    
    body {
        background: var(--industrial-bg);
        font-family: 'Segoe UI', 'Courier New', monospace;
    }
    
    .content {
        background: var(--industrial-bg);
        color: var(--industrial-text);
    }
    
    /* Industrial Dashboard Cards */
    .industrial-card {
        background: var(--industrial-card);
        border: 1px solid var(--industrial-border);
        border-radius: 8px;
        padding: 20px;
        margin-bottom: 20px;
        box-shadow: 0 2px 10px rgba(0,0,0,0.3);
    }
    
    .industrial-card h5 {
        color: var(--industrial-text-dim);
        font-size: 12px;
        text-transform: uppercase;
        letter-spacing: 2px;
        margin-bottom: 10px;
    }
    
    .industrial-card h2 {
        color: var(--industrial-text);
        font-size: 36px;
        font-weight: bold;
        margin: 0;
        font-family: 'Courier New', monospace;
    }
    
    /* Status Badges */
    .status-badge {
        display: inline-flex;
        align-items: center;
        padding: 4px 12px;
        border-radius: 20px;
        font-size: 11px;
        font-weight: bold;
        text-transform: uppercase;
        letter-spacing: 1px;
    }
    
    .status-online {
        background: rgba(0, 255, 136, 0.15);
        color: var(--industrial-success);
        border: 1px solid var(--industrial-success);
    }
    
    .status-stale {
        background: rgba(255, 170, 0, 0.15);
        color: var(--industrial-warning);
        border: 1px solid var(--industrial-warning);
    }
    
    /* Channel Badge */
    .channel-badge {
        display: inline-flex;
        align-items: center;
        background: var(--industrial-border);
        color: var(--industrial-info);
        padding: 2px 6px;
        border-radius: 4px;
        font-size: 10px;
        font-family: 'Courier New', monospace;
        font-weight: bold;
        margin-left: 8px;
    }
    
    /* LED Indicator */
    .led {
        display: inline-block;
        width: 10px;
        height: 10px;
        border-radius: 50%;
        margin-right: 8px;
        animation: pulse 2s infinite;
    }
    
    .led-online {
        background: var(--industrial-success);
        box-shadow: 0 0 5px var(--industrial-success);
    }
    
    .led-stale {
        background: var(--industrial-warning);
        box-shadow: 0 0 5px var(--industrial-warning);
    }
    
    @keyframes pulse {
        0% { opacity: 1; }
        50% { opacity: 0.5; }
        100% { opacity: 1; }
    }
    
    /* Industrial Table */
    .industrial-table {
        width: 100%;
        border-collapse: collapse;
        font-size: 13px;
    }
    
    .industrial-table th {
        background: var(--industrial-card);
        color: var(--industrial-text-dim);
        padding: 12px;
        text-align: left;
        font-weight: normal;
        text-transform: uppercase;
        letter-spacing: 1px;
        font-size: 11px;
        border-bottom: 1px solid var(--industrial-border);
    }
    
    .industrial-table td {
        padding: 12px;
        border-bottom: 1px solid rgba(15, 52, 96, 0.5);
        vertical-align: middle;
    }
    
    .industrial-table tr:hover {
        background: rgba(15, 52, 96, 0.3);
    }
    
    /* Timestamp */
    .timestamp {
        font-family: 'Courier New', monospace;
        font-size: 11px;
        color: var(--industrial-text-dim);
    }
    
    /* Auto-refresh Switch (Industrial Style) */
    .switch-label {
        display: flex;
        align-items: center;
        gap: 10px;
        cursor: pointer;
    }
    
    .switch-input {
        display: none;
    }
    
    .switch-slider {
        width: 44px;
        height: 22px;
        background: var(--industrial-border);
        border-radius: 22px;
        position: relative;
        transition: 0.3s;
    }
    
    .switch-slider:before {
        content: "";
        width: 18px;
        height: 18px;
        background: var(--industrial-text-dim);
        border-radius: 50%;
        position: absolute;
        top: 2px;
        left: 3px;
        transition: 0.3s;
    }
    
    .switch-input:checked + .switch-slider {
        background: var(--industrial-success);
    }
    
    .switch-input:checked + .switch-slider:before {
        transform: translateX(20px);
        background: white;
    }
    
    /* Control Panel Header */
    .control-panel {
        background: var(--industrial-card);
        border-left: 4px solid var(--industrial-success);
        padding: 15px 20px;
        margin-bottom: 20px;
        display: flex;
        justify-content: space-between;
        align-items: center;
    }
    
    .panel-title {
        font-size: 18px;
        font-weight: bold;
        letter-spacing: 2px;
    }
    
    .panel-title small {
        font-size: 11px;
        color: var(--industrial-text-dim);
        margin-left: 10px;
    }
    
    /* Refresh Button */
    .refresh-btn {
        background: var(--industrial-border);
        border: none;
        color: var(--industrial-text);
        padding: 8px 16px;
        border-radius: 4px;
        cursor: pointer;
        font-family: monospace;
        transition: 0.3s;
    }
    
    .refresh-btn:hover {
        background: var(--industrial-success);
        color: var(--industrial-bg);
    }
    
    /* Channel indicator progress bar */
    .channel-progress {
        background: var(--industrial-border);
        border-radius: 3px;
        overflow: hidden;
        margin-top: 5px;
        width: 100px;
    }
    
    .channel-fill {
        background: var(--industrial-info);
        height: 3px;
        transition: width 0.3s ease;
    }
    
    .channel-details {
        display: flex;
        align-items: center;
        gap: 10px;
        flex-wrap: wrap;
    }
</style>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    <div class="content p-4" style="width: 100%;">
        
        <!-- Industrial Control Panel Header -->
        <div class="control-panel">
            <div class="panel-title">
                📡 MQTT PUBLISHER STATUS MONITOR
                <small>Active Publishers Only (Online & Stale)</small>
            </div>
            <div style="display: flex; gap: 15px; align-items: center;">
                <label class="switch-label">
                    <span style="font-size: 11px;">AUTO REFRESH</span>
                    <input type="checkbox" id="autoRefresh" class="switch-input" checked>
                    <span class="switch-slider"></span>
                </label>
                <button onclick="refreshData()" class="refresh-btn">⟳ REFRESH</button>
            </div>
        </div>
        
        <!-- KPI Dashboard Cards - Removed AVG CHANNELS -->
        <div class="row mb-3">
            <div class="col-md-4">
                <div class="industrial-card" style="text-align: center; height: 60px; display: flex; align-items: center; justify-content: space-between; padding: 0 20px;">
                    <h5 style="margin: 0; font-size: 11px;">📡 TOTAL ACTIVE</h5>
                    <h2 style="font-size: 28px; margin: 0; line-height: 1;"><?php echo $stats['total']; ?></h2>
                </div>
            </div>
            <div class="col-md-4">
                <div class="industrial-card" style="text-align: center; height: 60px; display: flex; align-items: center; justify-content: space-between; padding: 0 20px;">
                    <h5 style="margin: 0; font-size: 11px;">🟢 ONLINE</h5>
                    <h2 style="color: var(--industrial-success); font-size: 28px; margin: 0; line-height: 1;"><?php echo $stats['online']; ?></h2>
                </div>
            </div>
            <div class="col-md-4">
                <div class="industrial-card" style="text-align: center; height: 60px; display: flex; align-items: center; justify-content: space-between; padding: 0 20px;">
                    <h5 style="margin: 0; font-size: 11px;">🟡 STALE</h5>
                    <h2 style="color: var(--industrial-warning); font-size: 28px; margin: 0; line-height: 1;"><?php echo $stats['stale']; ?></h2>
                </div>
            </div>
        </div>
        
        <!-- Publishers Table - Removed MESSAGES column -->
        <div class="industrial-card" style="padding: 0; overflow-x: auto;">
            <table class="industrial-table">
                <thead>
                    <tr>
                        <th>PUBLISHER NAME</th>
                        <th>STATUS</th>
                        <th>TOPIC</th>
                        <th>CHANNELS</th>
                        <th>ACTIVE INPUTS</th>
                        <th>LAST SEEN</th>
                        <th>FIRST SEEN</th>
                    </tr>
                </thead>
                <tbody id="publisherTableBody">
                    <?php 
                    mysqli_data_seek($result, 0); // Reset result pointer
                    while ($row = mysqli_fetch_assoc($result)): 
                        $channel_count = isset($row['channel_count']) ? (int)$row['channel_count'] : 0;
                        
                        // Get the binary strings based on actual channel count
                        $port_bin = $row['last_port_status_bin'] ?? '';
                        $mask_bin = $row['last_mapping_mask_bin'] ?? '';
                        
                        // Calculate active channels from mask
                        $active_inputs = [];
                        if ($channel_count > 0 && !empty($mask_bin) && !empty($port_bin)) {
                            // Ensure strings have the correct length
                            $mask_bin_len = strlen($mask_bin);
                            $port_bin_len = strlen($port_bin);
                            
                            // Use the actual channel count to determine how many bits to show
                            $bits_to_show = min($channel_count, $mask_bin_len, $port_bin_len);
                            
                            for ($i = 0; $i < $bits_to_show; $i++) {
                                $input_num = $i + 1; // Channel numbers: 1, 2, 3, ...
                                
                                // Check if this input is masked (should be shown)
                                if ($mask_bin[$i] == '1') {
                                    $value = $port_bin[$i];
                                    $active_inputs[] = [
                                        'num' => $input_num,
                                        'value' => $value
                                    ];
                                }
                            }
                        } else if ($channel_count > 0 && empty($mask_bin)) {
                            // No mask data available, assume all channels are active but unknown status
                            for ($i = 0; $i < $channel_count; $i++) {
                                $active_inputs[] = [
                                    'num' => $i + 1,
                                    'value' => '?',
                                    'unknown' => true
                                ];
                            }
                        }
                        
                        // Calculate percentage of active channels (value=1)
                        $active_count = 0;
                        foreach ($active_inputs as $input) {
                            if ($input['value'] == '1') {
                                $active_count++;
                            }
                        }
                        $active_percentage = ($channel_count > 0) ? round(($active_count / $channel_count) * 100) : 0;
                    ?>
                    <tr>
                        <td>
                            <strong style="font-family: monospace;"><?php echo htmlspecialchars($row['publisher_name']); ?></strong>
                        </td>
                        <td>
                            <div class="status-badge status-<?php echo $row['status']; ?>">
                                <span class="led led-<?php echo $row['status']; ?>"></span>
                                <?php echo strtoupper($row['status']); ?>
                            </div>
                        </td>
                        <td style="font-family: monospace; max-width: 200px; word-break: break-all;"><?php echo htmlspecialchars($row['topic']); ?></td>
                        <td>
                            <div class="channel-details">
                                <span class="channel-badge">
                                    🔢 <?php echo $channel_count; ?> CH
                                </span>
                                <?php if ($channel_count > 0): ?>
                                <div class="channel-progress" title="<?php echo $active_percentage; ?>% active">
                                    <div class="channel-fill" style="width: <?php echo $active_percentage; ?>%;"></div>
                                </div>
                                <span style="font-size: 10px; color: var(--industrial-text-dim);">
                                    <?php echo $active_count; ?>/<?php echo $channel_count; ?>
                                </span>
                                <?php endif; ?>
                            </div>
                        </td>
                        <td>
                            <?php if (empty($active_inputs)): ?>
                                <span style="color: var(--industrial-text-dim); font-size: 11px;">— No active inputs —</span>
                            <?php else: ?>
                                <div style="display: flex; flex-wrap: wrap; gap: 5px; max-width: 350px;">
                                    <?php foreach ($active_inputs as $input): ?>
                                        <div style="display: inline-flex; flex-direction: column; align-items: center;">
                                            <div style="font-size: 20px; line-height: 1;">
                                                <?php if (isset($input['unknown']) && $input['unknown']): ?>
                                                    <span style="color: var(--industrial-text-dim);">❓</span>
                                                <?php elseif ($input['value'] == '1'): ?>
                                                    <span style="color: var(--industrial-success); text-shadow: 0 0 5px var(--industrial-success);">●</span>
                                                <?php else: ?>
                                                    <span style="color: var(--industrial-danger); opacity: 0.6;">●</span>
                                                <?php endif; ?>
                                            </div>
                                            <span style="font-family: monospace; font-size: 8px; color: var(--industrial-text-dim); margin-top: 2px;">
                                                <?php echo str_pad($input['num'], 2, '0', STR_PAD_LEFT); ?>
                                            </span>
                                        </div>
                                    <?php endforeach; ?>
                                </div>
                            <?php endif; ?>
                        </td>
                        <td class="timestamp">
                            <?php echo date('H:i:s', strtotime($row['last_seen'])); ?><br>
                            <small><?php echo date('Y-m-d', strtotime($row['last_seen'])); ?></small>
                        </td>
                        <td class="timestamp">
                            <?php echo date('H:i:s', strtotime($row['first_seen'])); ?><br>
                            <small><?php echo date('Y-m-d', strtotime($row['first_seen'])); ?></small>
                        </td>
                    </tr>
                    <?php endwhile; ?>
                    <?php if (mysqli_num_rows($result) == 0): ?>
                    <tr>
                        <td colspan="7" style="text-align: center; padding: 40px;">
                            <div style="color: var(--industrial-text-dim);">
                                🔍 No active MQTT publishers discovered yet<br>
                                <small>Waiting for MQTT publishers to connect...</small>
                            </div>
                        </td>
                    </tr>
                    <?php endif; ?>
                </tbody>
            </table>
        </div>
        
        <!-- Status Legend and Information -->
        <div class="industrial-card" style="margin-top: 20px;">
            <div style="display: flex; justify-content: space-between; align-items: start; flex-wrap: wrap; gap: 20px;">
                <div>
                    <h5 style="margin-bottom: 10px;">📊 STATUS LEGEND</h5>
                    <div style="display: flex; gap: 30px; flex-wrap: wrap;">
                        <div><span class="led led-online" style="width: 12px; height: 12px;"></span> Online - Actively publishing</div>
                        <div><span class="led led-stale" style="width: 12px; height: 12px;"></span> Stale - No data for 30+ seconds</div>
                        <div><span style="color: var(--industrial-success); font-size: 16px;">●</span> Active/High (1)</div>
                        <div><span style="color: var(--industrial-danger); font-size: 16px; opacity: 0.6;">●</span> Inactive/Low (0)</div>
                        <div><span style="color: var(--industrial-text-dim);">❓</span> Unknown Status</div>
                    </div>
                </div>
                <div>
                    <h5 style="margin-bottom: 10px;">ℹ️ INFORMATION</h5>
                    <div style="font-size: 11px; color: var(--industrial-text-dim);">
                        <div>• Each publisher can have variable number of channels (1-32)</div>
                        <div>• Channel count is automatically detected from MQTT messages</div>
                        <div>• Progress bar shows percentage of active (HIGH) channels</div>
                        <div>• Data auto-refreshes every 5 seconds</div>
                    </div>
                </div>
            </div>
        </div>
        
    </div>
</div>

<script>
let autoRefreshInterval;
const autoRefreshCheckbox = document.getElementById('autoRefresh');

function refreshData() {
    fetch(window.location.href)
        .then(response => response.text())
        .then(html => {
            const parser = new DOMParser();
            const doc = parser.parseFromString(html, 'text/html');
            
            // Update table body
            const newTableBody = doc.querySelector('#publisherTableBody');
            const oldTableBody = document.querySelector('#publisherTableBody');
            if (newTableBody && oldTableBody) {
                oldTableBody.innerHTML = newTableBody.innerHTML;
            }
            
            // Update KPI cards
            const newStats = doc.querySelectorAll('.industrial-card h2');
            const oldStats = document.querySelectorAll('.industrial-card h2');
            if (newStats.length === oldStats.length) {
                for (let i = 0; i < newStats.length; i++) {
                    if (oldStats[i]) oldStats[i].innerHTML = newStats[i].innerHTML;
                }
            }
        })
        .catch(error => console.error('Refresh error:', error));
}

autoRefreshCheckbox.addEventListener('change', function() {
    if (this.checked) {
        autoRefreshInterval = setInterval(refreshData, 5000);
    } else {
        clearInterval(autoRefreshInterval);
    }
});

// Start auto-refresh by default
autoRefreshInterval = setInterval(refreshData, 5000);
</script>

<?php
mysqli_close($con);
?>
<?php require '_assets/includes/foot-include.php'; ?>