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

// Get MQTT publisher status
$mqtt_query = "SELECT publisher_name, status, topic, channel_count,
               last_port_status_bin, last_mapping_mask_bin, 
               messages_received, last_seen, first_seen 
               FROM mqtt_publisher_status 
               WHERE status IN ('online', 'stale')
               ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$mqtt_result = mysqli_query($con, $mqtt_query);

// Get MQTT summary statistics
$mqtt_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                    FROM mqtt_publisher_status
                    WHERE status IN ('online', 'stale')";
$mqtt_stats_result = mysqli_query($con, $mqtt_stats_query);
$mqtt_stats = mysqli_fetch_assoc($mqtt_stats_result);

// Get DDS publisher status
$dds_query = "SELECT publisher_name, status, domain_id, topic, channel_count,
               last_port_status_bin, last_mapping_mask_bin, 
               messages_received, last_seen, first_seen 
               FROM dds_publisher_status 
               WHERE status IN ('online', 'stale')
               ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$dds_result = mysqli_query($con, $dds_query);

// Get DDS summary statistics
$dds_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                    FROM dds_publisher_status
                    WHERE status IN ('online', 'stale')";
$dds_stats_result = mysqli_query($con, $dds_stats_query);
$dds_stats = mysqli_fetch_assoc($dds_stats_result);
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Protocol Status Monitor - MQTT | DDS</title>
<style>
    :root {
        --industrial-bg: #1a1a2e;
        --industrial-card: #16213e;
        --industrial-border: #0f3460;
        --industrial-success: #00ff88;
        --industrial-warning: #ffaa00;
        --industrial-danger: #ff4444;
        --industrial-info: #00aaff;
        --industrial-mqtt: #00aaff;
        --industrial-dds: #ff6600;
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
    
    .timestamp {
        font-family: 'Courier New', monospace;
        font-size: 11px;
        color: var(--industrial-text-dim);
    }
    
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
    
    .protocol-section {
        margin-bottom: 50px;
    }
    
    .protocol-header {
        display: flex;
        align-items: center;
        gap: 15px;
        margin-bottom: 15px;
        padding-bottom: 10px;
        border-bottom: 2px solid var(--industrial-border);
    }
    
    .protocol-icon {
        font-size: 24px;
    }
    
    .protocol-title {
        font-size: 18px;
        font-weight: bold;
        letter-spacing: 2px;
    }
    
    .protocol-stats {
        display: flex;
        gap: 20px;
        margin-left: auto;
    }
    
    .protocol-stat {
        display: flex;
        align-items: center;
        gap: 8px;
        font-size: 12px;
    }
    
    .protocol-stat-value {
        font-size: 18px;
        font-weight: bold;
        font-family: monospace;
    }
    
    .mqtt-header {
        border-bottom-color: var(--industrial-mqtt);
    }
    
    .dds-header {
        border-bottom-color: var(--industrial-dds);
    }
</style>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    <div class="content p-4" style="width: 100%;">
        
        <div class="control-panel">
            <div class="panel-title">
                📡 PROTOCOL STATUS MONITOR
                <small>MQTT | DDS - Real-time Status</small>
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
        
        <!-- MQTT Section -->
        <div class="protocol-section">
            <div class="protocol-header mqtt-header">
                <div class="protocol-icon">📡</div>
                <div class="protocol-title">MQTT PUBLISHERS</div>
                <div class="protocol-stats">
                    <div class="protocol-stat"><span>📡 Total:</span><span class="protocol-stat-value" id="mqttTotal"><?php echo $mqtt_stats['total']; ?></span></div>
                    <div class="protocol-stat"><span>🟢 Online:</span><span class="protocol-stat-value" style="color: var(--industrial-success);" id="mqttOnline"><?php echo $mqtt_stats['online']; ?></span></div>
                    <div class="protocol-stat"><span>🟡 Stale:</span><span class="protocol-stat-value" style="color: var(--industrial-warning);" id="mqttStale"><?php echo $mqtt_stats['stale']; ?></span></div>
                </div>
            </div>
            
            <div class="industrial-card" style="padding: 0; overflow-x: auto;">
                <table class="industrial-table">
                    <thead><tr><th>PUBLISHER NAME</th><th>STATUS</th><th>TOPIC</th><th>CHANNELS</th><th>ACTIVE INPUTS</th><th>LAST SEEN</th><th>FIRST SEEN</th></table></thead>
                    <tbody id="mqttTableBody">
                        <?php 
                        if (mysqli_num_rows($mqtt_result) > 0):
                            while ($row = mysqli_fetch_assoc($mqtt_result)): 
                                $channel_count = isset($row['channel_count']) ? (int)$row['channel_count'] : 0;
                                $port_bin = $row['last_port_status_bin'] ?? '';
                                $mask_bin = $row['last_mapping_mask_bin'] ?? '';
                                
                                $active_inputs = [];
                                if ($channel_count > 0 && !empty($mask_bin) && !empty($port_bin)) {
                                    $bits_to_show = min($channel_count, strlen($mask_bin), strlen($port_bin));
                                    for ($i = 0; $i < $bits_to_show; $i++) {
                                        if ($mask_bin[$i] == '1') {
                                            $active_inputs[] = ['num' => $i + 1, 'value' => $port_bin[$i]];
                                        }
                                    }
                                }
                                
                                $active_count = 0;
                                foreach ($active_inputs as $input) {
                                    if ($input['value'] == '1') $active_count++;
                                }
                                $active_percentage = ($channel_count > 0) ? round(($active_count / $channel_count) * 100) : 0;
                        ?>
                        <tr>
                            <td><strong style="font-family: monospace;"><?php echo htmlspecialchars($row['publisher_name']); ?></strong></td>
                            <td><div class="status-badge status-<?php echo $row['status']; ?>"><span class="led led-<?php echo $row['status']; ?>"></span><?php echo strtoupper($row['status']); ?></div></td>
                            <td style="font-family: monospace;"><?php echo htmlspecialchars($row['topic']); ?></td>
                            <td><div class="channel-details"><span class="channel-badge">🔢 <?php echo $channel_count; ?> CH</span><?php if ($channel_count > 0): ?><div class="channel-progress"><div class="channel-fill" style="width: <?php echo $active_percentage; ?>%;"></div></div><span style="font-size: 10px;"><?php echo $active_count; ?>/<?php echo $channel_count; ?></span><?php endif; ?></div></td>
                            <td><?php if (empty($active_inputs)): ?><span style="color: var(--industrial-text-dim);">—</span><?php else: ?><div style="display: flex; flex-wrap: wrap; gap: 5px;"><?php foreach ($active_inputs as $input): ?><div style="display: inline-flex; flex-direction: column; align-items: center;"><div style="font-size: 20px;"><?php echo ($input['value'] == '1') ? '<span style="color: var(--industrial-success);">●</span>' : '<span style="color: var(--industrial-danger); opacity: 0.6;">●</span>'; ?></div><span style="font-family: monospace; font-size: 8px;"><?php echo str_pad($input['num'], 2, '0', STR_PAD_LEFT); ?></span></div><?php endforeach; ?></div><?php endif; ?></td>
                            <td class="timestamp"><?php echo date('H:i:s', strtotime($row['last_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['last_seen'])); ?></small></td>
                            <td class="timestamp"><?php echo date('H:i:s', strtotime($row['first_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['first_seen'])); ?></small></td>
                        </tr>
                        <?php endwhile; else: ?>
                        <tr><td colspan="7" style="text-align: center; padding: 40px;">🔍 No active MQTT publishers discovered yet<br><small>Waiting for MQTT publishers to connect...</small></td></tr>
                        <?php endif; ?>
                    </tbody>
                </table>
            </div>
        </div>
        
        <!-- DDS Section -->
        <div class="protocol-section">
            <div class="protocol-header dds-header">
                <div class="protocol-icon">📊</div>
                <div class="protocol-title">DDS PUBLISHERS</div>
                <div class="protocol-stats">
                    <div class="protocol-stat"><span>📊 Total:</span><span class="protocol-stat-value" id="ddsTotal"><?php echo $dds_stats['total']; ?></span></div>
                    <div class="protocol-stat"><span>🟢 Online:</span><span class="protocol-stat-value" style="color: var(--industrial-success);" id="ddsOnline"><?php echo $dds_stats['online']; ?></span></div>
                    <div class="protocol-stat"><span>🟡 Stale:</span><span class="protocol-stat-value" style="color: var(--industrial-warning);" id="ddsStale"><?php echo $dds_stats['stale']; ?></span></div>
                </div>
            </div>
            
            <div class="industrial-card" style="padding: 0; overflow-x: auto;">
                <table class="industrial-table">
                    <thead><tr><th>PUBLISHER NAME</th><th>STATUS</th><th>DOMAIN</th><th>TOPIC</th><th>CHANNELS</th><th>ACTIVE INPUTS</th><th>LAST SEEN</th><th>FIRST SEEN</th></tr></thead>
                    <tbody id="ddsTableBody">
                        <?php 
                        if (mysqli_num_rows($dds_result) > 0):
                            while ($row = mysqli_fetch_assoc($dds_result)): 
                                $channel_count = isset($row['channel_count']) ? (int)$row['channel_count'] : 0;
                                $port_bin = $row['last_port_status_bin'] ?? '';
                                $mask_bin = $row['last_mapping_mask_bin'] ?? '';
                                
                                $active_inputs = [];
                                if ($channel_count > 0 && !empty($mask_bin) && !empty($port_bin)) {
                                    $bits_to_show = min($channel_count, strlen($mask_bin), strlen($port_bin));
                                    for ($i = 0; $i < $bits_to_show; $i++) {
                                        if ($mask_bin[$i] == '1') {
                                            $active_inputs[] = ['num' => $bits_to_show - $i, 'value' => $port_bin[$i]];
                                        }
                                    }
                                }
                                
                                $active_count = 0;
                                foreach ($active_inputs as $input) {
                                    if ($input['value'] == '1') $active_count++;
                                }
                                $active_percentage = ($channel_count > 0) ? round(($active_count / $channel_count) * 100) : 0;
                        ?>
                        <tr>
                            <td><strong style="font-family: monospace;"><?php echo htmlspecialchars($row['publisher_name']); ?></strong></td>
                            <td><div class="status-badge status-<?php echo $row['status']; ?>"><span class="led led-<?php echo $row['status']; ?>"></span><?php echo strtoupper($row['status']); ?></div></td>
                            <td style="font-family: monospace;"><?php echo $row['domain_id']; ?></td>
                            <td style="font-family: monospace;"><?php echo htmlspecialchars($row['topic']); ?></td>
                            <td><div class="channel-details"><span class="channel-badge">🔢 <?php echo $channel_count; ?> CH</span><?php if ($channel_count > 0): ?><div class="channel-progress"><div class="channel-fill" style="width: <?php echo $active_percentage; ?>%;"></div></div><span style="font-size: 10px;"><?php echo $active_count; ?>/<?php echo $channel_count; ?></span><?php endif; ?></div></td>
                            <td><?php if (empty($active_inputs)): ?><span style="color: var(--industrial-text-dim);">—</span><?php else: ?><div style="display: flex; flex-wrap: wrap; gap: 5px;"><?php foreach ($active_inputs as $input): ?><div style="display: inline-flex; flex-direction: column; align-items: center;"><div style="font-size: 20px;"><?php echo ($input['value'] == '1') ? '<span style="color: var(--industrial-success);">●</span>' : '<span style="color: var(--industrial-danger); opacity: 0.6;">●</span>'; ?></div><span style="font-family: monospace; font-size: 8px;"><?php echo str_pad($input['num'], 2, '0', STR_PAD_LEFT); ?></span></div><?php endforeach; ?></div><?php endif; ?></td>
                            <td class="timestamp"><?php echo date('H:i:s', strtotime($row['last_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['last_seen'])); ?></small></td>
                            <td class="timestamp"><?php echo date('H:i:s', strtotime($row['first_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['first_seen'])); ?></small></td>
                        </tr>
                        <?php endwhile; else: ?>
                        <tr><td colspan="8" style="text-align: center; padding: 40px;">🔍 No active DDS publishers discovered yet<br><small>Waiting for DDS publishers to connect...</small></td></tr>
                        <?php endif; ?>
                    </tbody>
                </table>
            </div>
        </div>
        
        <!-- Status Legend -->
        <div class="industrial-card">
            <div style="display: flex; gap: 30px; justify-content: center; flex-wrap: wrap;">
                <div><span class="led led-online" style="width: 12px; height: 12px;"></span> Online/Connected</div>
                <div><span class="led led-stale" style="width: 12px; height: 12px;"></span> Stale - No data for 30+ seconds</div>
                <div><span style="color: var(--industrial-success); font-size: 16px;">●</span> Active/High (1)</div>
                <div><span style="color: var(--industrial-danger); font-size: 16px; opacity: 0.6;">●</span> Inactive/Low (0)</div>
                <div><span style="color: var(--industrial-mqtt);">📡</span> MQTT | <span style="color: var(--industrial-dds);">📊</span> DDS</div>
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
            
            // Update MQTT
            const newMqttBody = doc.querySelector('#mqttTableBody');
            const oldMqttBody = document.querySelector('#mqttTableBody');
            if (newMqttBody && oldMqttBody) oldMqttBody.innerHTML = newMqttBody.innerHTML;
            
            const newMqttTotal = doc.querySelector('#mqttTotal');
            const oldMqttTotal = document.querySelector('#mqttTotal');
            if (newMqttTotal && oldMqttTotal) oldMqttTotal.innerHTML = newMqttTotal.innerHTML;
            
            const newMqttOnline = doc.querySelector('#mqttOnline');
            const oldMqttOnline = document.querySelector('#mqttOnline');
            if (newMqttOnline && oldMqttOnline) oldMqttOnline.innerHTML = newMqttOnline.innerHTML;
            
            const newMqttStale = doc.querySelector('#mqttStale');
            const oldMqttStale = document.querySelector('#mqttStale');
            if (newMqttStale && oldMqttStale) oldMqttStale.innerHTML = newMqttStale.innerHTML;
            
            // Update DDS
            const newDdsBody = doc.querySelector('#ddsTableBody');
            const oldDdsBody = document.querySelector('#ddsTableBody');
            if (newDdsBody && oldDdsBody) oldDdsBody.innerHTML = newDdsBody.innerHTML;
            
            const newDdsTotal = doc.querySelector('#ddsTotal');
            const oldDdsTotal = document.querySelector('#ddsTotal');
            if (newDdsTotal && oldDdsTotal) oldDdsTotal.innerHTML = newDdsTotal.innerHTML;
            
            const newDdsOnline = doc.querySelector('#ddsOnline');
            const oldDdsOnline = document.querySelector('#ddsOnline');
            if (newDdsOnline && oldDdsOnline) oldDdsOnline.innerHTML = newDdsOnline.innerHTML;
            
            const newDdsStale = doc.querySelector('#ddsStale');
            const oldDdsStale = document.querySelector('#ddsStale');
            if (newDdsStale && oldDdsStale) oldDdsStale.innerHTML = newDdsStale.innerHTML;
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

autoRefreshInterval = setInterval(refreshData, 5000);
</script>

<?php
mysqli_close($con);
?>
<?php require '_assets/includes/foot-include.php'; ?>