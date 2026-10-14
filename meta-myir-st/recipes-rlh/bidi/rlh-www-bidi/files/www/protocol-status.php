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

// ============================================================
// MQTT PUBLISHER STATUS
// ============================================================
$mqtt_query = "SELECT publisher_name, status, topic, channel_count,
               last_port_status_bin, last_mapping_mask_bin, 
               messages_received, last_seen, first_seen 
               FROM mqtt_publisher_status 
               WHERE status IN ('online', 'stale')
               ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$mqtt_result = mysqli_query($con, $mqtt_query);

$mqtt_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                    FROM mqtt_publisher_status
                    WHERE status IN ('online', 'stale')";
$mqtt_stats_result = mysqli_query($con, $mqtt_stats_query);
$mqtt_stats = mysqli_fetch_assoc($mqtt_stats_result);
if (!$mqtt_stats) {
    $mqtt_stats = ['total' => 0, 'online' => 0, 'stale' => 0];
}

// ============================================================
// DDS PUBLISHER STATUS (with channel details)
// ============================================================
$dds_query = "SELECT publisher_name, status, domain_id, topic, channel_count,
               last_port_status_bin, last_mapping_mask_bin, 
               messages_received, last_seen, first_seen 
               FROM dds_publisher_status 
               WHERE status IN ('online', 'stale')
               ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$dds_result = mysqli_query($con, $dds_query);

$dds_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                    FROM dds_publisher_status
                    WHERE status IN ('online', 'stale')";
$dds_stats_result = mysqli_query($con, $dds_stats_query);
$dds_stats = mysqli_fetch_assoc($dds_stats_result);
if (!$dds_stats) {
    $dds_stats = ['total' => 0, 'online' => 0, 'stale' => 0];
}

// ============================================================
// DDS SUBSCRIBER STATUS (from output file)
// ============================================================
$dds_sub_query = "SELECT publisher_name, status, domain_id, topic,
               last_seen, first_seen 
               FROM dds_publisher_status 
               WHERE status IN ('online', 'stale')
               ORDER BY FIELD(status, 'online', 'stale'), last_seen DESC";
$dds_sub_result = mysqli_query($con, $dds_sub_query);

$dds_sub_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'stale' THEN 1 ELSE 0 END) as stale
                    FROM dds_publisher_status
                    WHERE status IN ('online', 'stale')";
$dds_sub_stats_result = mysqli_query($con, $dds_sub_stats_query);
$dds_sub_stats = mysqli_fetch_assoc($dds_sub_stats_result);
if (!$dds_sub_stats) {
    $dds_sub_stats = ['total' => 0, 'online' => 0, 'stale' => 0];
}

// ============================================================
// TCP/TLS TUNNEL STATUS — flat endpoint table (both sides)
// Gate:
//   (1) pair_io.mode == 1 -> suppress whole TCP/TLS section
//   (2) pair_i.link == 1  -> show INPUT block
//   (3) pair_o.link == 1  -> show OUTPUT block
//   (4) input_tcp_connector_status  -> INPUT rows  (NO bitmasks)
//   (5) output_tcp_connector_status -> OUTPUT rows (WITH bitmasks)
// ============================================================

$tcp_show_input     = false;
$tcp_show_output    = false;
$tcp_input_rows     = [];   // all rows (server and client) for INPUT
$tcp_output_rows    = [];   // all rows (server and client) for OUTPUT

// --- (1) pair_io.mode gate -----------------------------------
$mode_row  = mysqli_fetch_assoc(mysqli_query($con, "SELECT mode FROM pair_io LIMIT 1"));
$pair_mode = $mode_row ? (int)$mode_row['mode'] : 0;

if ($pair_mode !== 1) {

    // --- (2) INPUT side gate ---------------------------------
    $pair_i = mysqli_fetch_assoc(mysqli_query($con, "SELECT link, type FROM pair_i LIMIT 1"));
    if ($pair_i && (int)$pair_i['link'] === 1) {
        $tcp_show_input = true;

        // INPUT side: NO bitmask columns
        $q = "SELECT id, connector_ip, connector_port, role, connection_type, status,
                     first_seen, last_seen
              FROM input_tcp_connector_status
              WHERE status IN ('online','stale')
              ORDER BY FIELD(role,'server','client'),
                       FIELD(status,'online','stale'),
                       last_seen DESC";
        $r = mysqli_query($con, $q);
        if ($r) {
            while ($row = mysqli_fetch_assoc($r)) {
                $tcp_input_rows[] = $row;
            }
        }
    }

    // --- (3) OUTPUT side gate --------------------------------
    $pair_o = mysqli_fetch_assoc(mysqli_query($con, "SELECT link, type FROM pair_o LIMIT 1"));
    if ($pair_o && (int)$pair_o['link'] === 1) {
        $tcp_show_output = true;

        // OUTPUT side: keep bitmask columns
        $q = "SELECT id, connector_ip, connector_port, role, connection_type, status,
                     first_seen, last_seen, last_status_bin, last_mapping_mask_bin
              FROM output_tcp_connector_status
              WHERE status IN ('online','stale')
              ORDER BY FIELD(role,'server','client'),
                       FIELD(status,'online','stale'),
                       last_seen DESC";
        $r = mysqli_query($con, $q);
        if ($r) {
            while ($row = mysqli_fetch_assoc($r)) {
                $tcp_output_rows[] = $row;
            }
        }
    }
}

// ------------------------------------------------------------
// Helper: render a flat endpoint table (server and/or client rows)
//   $title         = section title
//   $accent        = CSS color
//   $rows          = array of endpoint rows
//   $show_channels = true to render ACTIVE CHANNELS column
// ------------------------------------------------------------
function render_tcp_client_table($title, $accent, $rows, $show_channels = true) {
    ?>
    <div class="tcp-server-card" style="border-left: 4px solid <?php echo $accent; ?>;">
        <div class="tcp-server-header">
            <span class="tcp-server-title" style="color: <?php echo $accent; ?>;">
                <?php echo $title; ?>
            </span>
            <span class="tcp-server-sub">
                <?php echo count($rows); ?> endpoint<?php echo count($rows) === 1 ? '' : 's'; ?>
            </span>
        </div>

        <table class="industrial-table tcp-client-table">
            <thead>
                <tr>
                    <th>IP</th>
                    <th>PORT</th>
                    <th>ROLE</th>
                    <th>TYPE</th>
                    <th>STATUS</th>
                    <?php if ($show_channels): ?><th>ACTIVE CHANNELS</th><?php endif; ?>
                    <th>LAST SEEN</th>
                    <th>FIRST SEEN</th>
                </tr>
            </thead>
            <tbody>
            <?php if (empty($rows)): ?>
                <tr>
                    <td colspan="<?php echo $show_channels ? 8 : 7; ?>"
                        style="text-align:center; padding:30px; color:var(--industrial-text-dim);">
                        No endpoints reported
                    </td>
                </tr>
            <?php else: foreach ($rows as $c):

                $active_inputs = [];
                $active_count  = 0;
                $mapped_count  = 0;
                $pct           = 0;

                if ($show_channels) {
                    // Reverse bit order to match channel numbering (bit 0 = channel 1)
                    $status_bin = strrev($c['last_status_bin'] ?? '');
                    $mask_bin   = strrev($c['last_mapping_mask_bin'] ?? '');
                    $ch_count   = max(strlen($status_bin), strlen($mask_bin));
                    for ($i = 0; $i < $ch_count; $i++) {
                        $m = $mask_bin[$i]   ?? '0';
                        $s = $status_bin[$i] ?? '0';
                        if ($m === '1') {
                            $mapped_count++;
                            if ($s === '1') $active_count++;
                            $active_inputs[] = ['num' => $i + 1, 'value' => $s];
                        }
                    }
                    $pct = $mapped_count > 0 ? round(($active_count / $mapped_count) * 100) : 0;
                }

                $role_class = ($c['role'] === 'server') ? 'connector-server' : 'connector-client';
                $role_icon  = ($c['role'] === 'server') ? '🖥️' : '💻';
                $type_class = ($c['connection_type'] === 'TLS') ? 'conn-tls' : 'conn-tcp';
                $type_icon  = ($c['connection_type'] === 'TLS') ? '🔒' : '🔓';
            ?>
                <tr>
                    <td><strong style="font-family: monospace;"><?php echo htmlspecialchars($c['connector_ip']); ?></strong></td>
                    <td style="font-family: monospace;"><?php echo (int)$c['connector_port']; ?></td>
                    <td>
                        <span class="connector-type <?php echo $role_class; ?>">
                            <?php echo $role_icon; ?> <?php echo strtoupper($c['role']); ?>
                        </span>
                    </td>
                    <td>
                        <span class="connection-type <?php echo $type_class; ?>">
                            <?php echo $type_icon; ?> <?php echo htmlspecialchars($c['connection_type']); ?>
                        </span>
                    </td>
                    <td>
                        <div class="status-badge status-<?php echo $c['status']; ?>">
                            <span class="led led-<?php echo $c['status']; ?>"></span><?php echo strtoupper($c['status']); ?>
                        </div>
                    </td>
                    <?php if ($show_channels): ?>
                    <td>
                        <div class="channel-details">
                            <?php if (!empty($active_inputs)): ?>
                                <div style="display: flex; flex-wrap: wrap; gap: 4px;">
                                <?php foreach ($active_inputs as $inp): ?>
                                    <div class="tcp-dot">
                                        <div style="font-size: 18px; line-height: 1;">
                                            <?php echo ($inp['value'] === '1')
                                                ? '<span style="color: var(--industrial-success);">●</span>'
                                                : '<span style="color: var(--industrial-danger); opacity:.6;">●</span>'; ?>
                                        </div>
                                        <span class="tcp-dot-label"><?php echo str_pad($inp['num'], 2, '0', STR_PAD_LEFT); ?></span>
                                    </div>
                                <?php endforeach; ?>
                                </div>
                                <div class="channel-progress" style="width:60px;">
                                    <div class="channel-fill" style="width: <?php echo $pct; ?>%;"></div>
                                </div>
                                <span style="font-size: 10px; color: var(--industrial-text-dim);">
                                    <?php echo $active_count; ?>/<?php echo $mapped_count; ?>
                                </span>
                            <?php else: ?>
                                <span style="color: var(--industrial-text-dim);">—</span>
                            <?php endif; ?>
                        </div>
                    </td>
                    <?php endif; ?>
                    <td class="timestamp">
                        <?php echo date('H:i:s', strtotime($c['last_seen'])); ?><br>
                        <small><?php echo date('Y-m-d', strtotime($c['last_seen'])); ?></small>
                    </td>
                    <td class="timestamp">
                        <?php echo date('H:i:s', strtotime($c['first_seen'])); ?><br>
                        <small><?php echo date('Y-m-d', strtotime($c['first_seen'])); ?></small>
                    </td>
                </tr>
            <?php endforeach; endif; ?>
            </tbody>
        </table>
    </div>
    <?php
}

// ============================================================
// OPC UA CLIENT CONNECTIONS STATUS
// ============================================================
$opcua_query = "SELECT client_application, status, first_seen, last_seen 
                FROM opcua_client_connections 
                ORDER BY FIELD(status, 'online', 'offline'), last_seen DESC";
$opcua_result = mysqli_query($con, $opcua_query);

$opcua_stats_query = "SELECT 
                        COUNT(*) as total,
                        SUM(CASE WHEN status = 'online' THEN 1 ELSE 0 END) as online,
                        SUM(CASE WHEN status = 'offline' THEN 1 ELSE 0 END) as offline
                      FROM opcua_client_connections";
$opcua_stats_result = mysqli_query($con, $opcua_stats_query);
$opcua_stats = mysqli_fetch_assoc($opcua_stats_result);
if (!$opcua_stats) {
    $opcua_stats = ['total' => 0, 'online' => 0, 'offline' => 0];
}

// ============================================================
// DETERMINE WHICH SECTIONS TO SHOW
// ============================================================
$mqtt_row_count     = ($mqtt_result)     ? mysqli_num_rows($mqtt_result)     : 0;
$dds_row_count      = ($dds_result)      ? mysqli_num_rows($dds_result)      : 0;
$dds_sub_row_count  = ($dds_sub_result)  ? mysqli_num_rows($dds_sub_result)  : 0;
$opcua_row_count    = ($opcua_result)    ? mysqli_num_rows($opcua_result)    : 0;

$show_mqtt_section      = $mqtt_row_count > 0;
$show_dds_section       = $dds_row_count > 0;
$show_dds_sub_section   = $dds_sub_row_count > 0;
$show_tcp_section       = ($tcp_show_input && !empty($tcp_input_rows)) 
                          || ($tcp_show_output && !empty($tcp_output_rows));
$show_opcua_section     = $opcua_row_count > 0;

// Show a global "no data" message if absolutely nothing is available
$show_any_section = $show_mqtt_section || $show_dds_section || $show_dds_sub_section 
                    || $show_tcp_section || $show_opcua_section;
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Protocol Status Monitor - MQTT | DDS | TCP/TLS | OPC UA</title>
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
        --industrial-tcp: #aa44ff;
        --industrial-opcua: #00aaff;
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
    
    .status-offline {
        background: rgba(255, 68, 68, 0.15);
        color: var(--industrial-danger);
        border: 1px solid var(--industrial-danger);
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
    
    .led-offline {
        background: var(--industrial-danger);
        box-shadow: 0 0 5px var(--industrial-danger);
        animation: none;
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
    
    .tcp-header {
        border-bottom-color: var(--industrial-tcp);
    }
    
    .opcua-header {
        border-bottom-color: var(--industrial-opcua);
    }
    
    .connector-type {
        display: inline-flex;
        align-items: center;
        gap: 5px;
        padding: 4px 10px;
        border-radius: 4px;
        font-size: 11px;
        font-weight: bold;
    }
    
    .connector-server {
        background: rgba(0, 170, 255, 0.2);
        color: var(--industrial-mqtt);
    }
    
    .connector-client {
        background: rgba(170, 68, 255, 0.2);
        color: var(--industrial-tcp);
    }
    
    .connection-type {
        display: inline-flex;
        align-items: center;
        gap: 5px;
        padding: 4px 8px;
        border-radius: 4px;
        font-size: 10px;
        font-weight: bold;
    }
    
    .conn-tcp {
        background: rgba(0, 170, 255, 0.15);
        color: var(--industrial-mqtt);
    }
    
    .conn-tls {
        background: rgba(170, 68, 255, 0.15);
        color: var(--industrial-tcp);
    }
    
    .dds-badge {
        background: rgba(255, 102, 0, 0.2);
        color: var(--industrial-dds);
        border: 1px solid var(--industrial-dds);
    }
    
    .info-note {
        background: rgba(255, 102, 0, 0.1);
        border-left: 3px solid var(--industrial-dds);
        padding: 8px 12px;
        margin-bottom: 15px;
        font-size: 12px;
        color: var(--industrial-text-dim);
    }
    
    /* ---- TCP endpoint tables ---- */
    .tcp-server-card {
        background: var(--industrial-card);
        border: 1px solid var(--industrial-border);
        border-radius: 8px;
        margin-bottom: 20px;
        overflow: hidden;
        box-shadow: 0 2px 10px rgba(0,0,0,0.3);
    }
    
    .tcp-server-header {
        display: flex;
        align-items: center;
        flex-wrap: wrap;
        gap: 12px;
        padding: 14px 20px;
        background: rgba(15, 52, 96, 0.35);
        border-bottom: 1px solid var(--industrial-border);
    }
    
    .tcp-server-title {
        font-size: 13px;
        font-weight: bold;
        letter-spacing: 2px;
        font-family: 'Courier New', monospace;
    }
    
    .tcp-server-sub {
        margin-left: auto;
        font-size: 11px;
        color: var(--industrial-text-dim);
        font-family: 'Courier New', monospace;
    }
    
    .tcp-client-table {
        margin: 0;
    }
    
    .tcp-client-table th {
        background: transparent;
        border-bottom: 1px solid var(--industrial-border);
    }
    
    .tcp-client-table td {
        border-bottom: 1px solid rgba(15, 52, 96, 0.35);
    }
    
    .tcp-dot {
        display: inline-flex;
        flex-direction: column;
        align-items: center;
    }
    
    .tcp-dot-label {
        font-family: 'Courier New', monospace;
        font-size: 8px;
        color: var(--industrial-text-dim);
    }

    .empty-state-card {
        background: var(--industrial-card);
        border: 1px dashed var(--industrial-border);
        border-radius: 8px;
        padding: 60px 20px;
        text-align: center;
        color: var(--industrial-text-dim);
    }
    
    .empty-state-card .empty-icon {
        font-size: 48px;
        margin-bottom: 20px;
        opacity: 0.5;
    }
    
    .empty-state-card .empty-title {
        font-size: 18px;
        font-weight: bold;
        letter-spacing: 2px;
        margin-bottom: 10px;
        color: var(--industrial-text);
    }
    
    .empty-state-card .empty-sub {
        font-size: 13px;
        font-family: 'Courier New', monospace;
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
                Protocol Status Monitor
                <small>MQTT | DDS | TCP/TLS | OPC UA - Real-time Status</small>
                <a href="manual.php?page=protocol-status.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </div>
            <div style="display: flex; gap: 15px; align-items: center;">
                <label class="switch-label">
                    <span style="font-size: 11px;">Auto Refresh</span>
                    <input type="checkbox" id="autoRefresh" class="switch-input" checked>
                    <span class="switch-slider"></span>
                </label>
                <button onclick="refreshData()" class="refresh-btn">⟳ Refresh</button>
            </div>
        </div>

        <?php if (!$show_any_section): ?>
            <div class="empty-state-card">
                <div class="empty-icon">📭</div>
                <div class="empty-title">No Protocol Activity Detected</div>
                <div class="empty-sub">
                    Waiting for MQTT, DDS, TCP/TLS, or OPC UA connections...<br>
                    This page will automatically refresh when data becomes available.
                </div>
            </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- MQTT PUBLISHERS SECTION                       -->
        <!-- ============================================ -->
        <?php if ($show_mqtt_section): ?>
        <div class="protocol-section">
            <div class="protocol-header mqtt-header">
                <i class="fa fa-fw fa-project-diagram"></i>
                <div class="protocol-title">MQTT Publishers</div>
                <div class="protocol-stats">
                    <div class="protocol-stat"><span>📡 Total:</span><span class="protocol-stat-value" id="mqttTotal"><?php echo $mqtt_stats['total']; ?></span></div>
                    <div class="protocol-stat"><span>🟢 Online:</span><span class="protocol-stat-value" style="color: var(--industrial-success);" id="mqttOnline"><?php echo $mqtt_stats['online']; ?></span></div>
                    <div class="protocol-stat"><span>🟡 Stale:</span><span class="protocol-stat-value" style="color: var(--industrial-warning);" id="mqttStale"><?php echo $mqtt_stats['stale']; ?></span></div>
                </div>
            </div>
            
            <div class="industrial-card" style="padding: 0; overflow-x: auto;">
                <table class="industrial-table">
                    <thead><tr><th>PUBLISHER NAME</th><th>STATUS</th><th>TOPIC</th><th>CHANNELS</th><th>ACTIVE INPUTS</th><th>LAST SEEN</th><th>FIRST SEEN</th></tr></thead>
                    <tbody id="mqttTableBody">
                        <?php 
                        mysqli_data_seek($mqtt_result, 0);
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
                    <?php endwhile; ?>
                    </tbody>
                </table>
            </div>
        </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- DDS PUBLISHERS SECTION                       -->
        <!-- ============================================ -->
        <?php if ($show_dds_section): ?>
        <div class="protocol-section">
            <div class="protocol-header dds-header">
                <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span>
                <div class="protocol-title">DDS Publishers</div>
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
                        mysqli_data_seek($dds_result, 0);
                        while ($row = mysqli_fetch_assoc($dds_result)): 
                            $channel_count = isset($row['channel_count']) ? (int)$row['channel_count'] : 0;
                            $port_bin = $row['last_port_status_bin'] ?? '';
                            $mask_bin = $row['last_mapping_mask_bin'] ?? '';
                            
                            $port_bin_reversed = strrev($port_bin);
                            $mask_bin_reversed = strrev($mask_bin);
                            $active_inputs = [];
                            if ($channel_count > 0 && !empty($mask_bin_reversed) && !empty($port_bin_reversed)) {
                                $bits_to_show = min($channel_count, strlen($mask_bin_reversed), strlen($port_bin_reversed));
                                for ($i = 0; $i < $bits_to_show; $i++) {
                                    if ($mask_bin_reversed[$i] == '1') {
                                        $active_inputs[] = ['num' => $i + 1, 'value' => $port_bin_reversed[$i]];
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
                    <?php endwhile; ?>
                    </tbody>
                </table>
            </div>
        </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- DDS SUBSCRIBERS SECTION (from output file)    -->
        <!-- ============================================ -->
        <?php if ($show_dds_sub_section): ?>
        <div class="protocol-section">
            <div class="protocol-header dds-header">
                <div class="protocol-icon">📊</div>
                <div class="protocol-title">DDS Subscribers</div>
                <div class="protocol-stats">
                    <div class="protocol-stat"><span>📊 Total:</span><span class="protocol-stat-value" id="ddsSubTotal"><?php echo $dds_sub_stats['total']; ?></span></div>
                    <div class="protocol-stat"><span>🟢 Online:</span><span class="protocol-stat-value" style="color: var(--industrial-success);" id="ddsSubOnline"><?php echo $dds_sub_stats['online']; ?></span></div>
                    <div class="protocol-stat"><span>🟡 Stale:</span><span class="protocol-stat-value" style="color: var(--industrial-warning);" id="ddsSubStale"><?php echo $dds_sub_stats['stale']; ?></span></div>
                </div>
            </div>
            
            <div class="industrial-card" style="padding: 0; overflow-x: auto;">
                <table class="industrial-table">
                    <thead>
                        <tr>
                            <th>SUBSCRIBER NAME</th>
                            <th>STATUS</th>
                            <th>DOMAIN ID</th>
                            <th>TOPIC</th>
                            <th>LAST SEEN</th>
                            <th>FIRST SEEN</th>
                        </tr>
                    </thead>
                    <tbody id="ddsSubTableBody">
                        <?php 
                        mysqli_data_seek($dds_sub_result, 0);
                        while ($row = mysqli_fetch_assoc($dds_sub_result)): 
                    ?>
                    <tr>
                        <td><strong style="font-family: monospace;"><?php echo htmlspecialchars($row['publisher_name']); ?></strong></td>
                        <td><div class="status-badge status-<?php echo $row['status']; ?>"><span class="led led-<?php echo $row['status']; ?>"></span><?php echo strtoupper($row['status']); ?></div></td>
                        <td style="font-family: monospace;"><?php echo $row['domain_id']; ?></td>
                        <td style="font-family: monospace;"><?php echo htmlspecialchars($row['topic']); ?></td>
                        <td class="timestamp"><?php echo date('H:i:s', strtotime($row['last_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['last_seen'])); ?></small></td>
                        <td class="timestamp"><?php echo date('H:i:s', strtotime($row['first_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['first_seen'])); ?></small></td>
                    </tr>
                    <?php endwhile; ?>
                    </tbody>
                </table>
            </div>
        </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- TCP/TLS TUNNEL SECTION                        -->
        <!-- Flat endpoint table on both sides             -->
        <!-- INPUT:  no ACTIVE CHANNELS column             -->
        <!-- OUTPUT: with ACTIVE CHANNELS column           -->
        <!-- ============================================ -->
        <?php if ($show_tcp_section): ?>
        <div class="protocol-section" id="tcpSection">
            <div class="protocol-header tcp-header">
                <i class="fa fa-fw fa-network-wired"></i>
                <div class="protocol-title">TCP/TLS Tunnels</div>
                <div class="protocol-stats">
                    <?php if ($tcp_show_input && !empty($tcp_input_rows)): ?>
                    <div class="protocol-stat">
                        <span>⬅ INPUT Endpoints:</span>
                        <span class="protocol-stat-value" style="color: var(--industrial-success);" id="tcpInputCount">
                            <?php echo count($tcp_input_rows); ?>
                        </span>
                    </div>
                    <?php endif; ?>
                    <?php if ($tcp_show_output && !empty($tcp_output_rows)): ?>
                    <div class="protocol-stat">
                        <span>➡ OUTPUT Endpoints:</span>
                        <span class="protocol-stat-value" style="color: var(--industrial-success);" id="tcpOutputCount">
                            <?php echo count($tcp_output_rows); ?>
                        </span>
                    </div>
                    <?php endif; ?>
                </div>
            </div>

            <?php if ($tcp_show_input && !empty($tcp_input_rows)): ?>
                <div id="tcpInputBlock">
                    <?php
                    render_tcp_client_table(
                        '⬅ INPUT ENDPOINTS',
                        'var(--industrial-mqtt)',
                        $tcp_input_rows,
                        false   // INPUT side: no ACTIVE CHANNELS column
                    );
                    ?>
                </div>
            <?php endif; ?>

            <?php if ($tcp_show_output && !empty($tcp_output_rows)): ?>
                <div id="tcpOutputBlock">
                    <?php
                    render_tcp_client_table(
                        '➡ OUTPUT ENDPOINTS',
                        'var(--industrial-dds)',
                        $tcp_output_rows,
                        true    // OUTPUT side: show ACTIVE CHANNELS column
                    );
                    ?>
                </div>
            <?php endif; ?>
        </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- OPC UA CLIENTS SECTION                        -->
        <!-- ============================================ -->
        <?php if ($show_opcua_section): ?>
        <div class="protocol-section">
            <div class="protocol-header opcua-header">
                <i class="fa fa-fw fa-industry"></i>
                <div class="protocol-title">OPC UA Clients</div>
                <div class="protocol-stats">
                    <div class="protocol-stat"><span>📊 Total:</span><span class="protocol-stat-value" id="opcuaTotal"><?php echo $opcua_stats['total']; ?></span></div>
                    <div class="protocol-stat"><span>🟢 Online:</span><span class="protocol-stat-value" style="color: var(--industrial-success);" id="opcuaOnline"><?php echo $opcua_stats['online']; ?></span></div>
                    <div class="protocol-stat"><span>🔴 Offline:</span><span class="protocol-stat-value" style="color: var(--industrial-danger);" id="opcuaOffline"><?php echo $opcua_stats['offline']; ?></span></div>
                </div>
            </div>
            
            <div class="industrial-card" style="padding: 0; overflow-x: auto;">
                <table class="industrial-table">
                    <thead>
                        <tr>
                            <th>APPLICATION</th>
                            <th>STATUS</th>
                            <th>FIRST SEEN</th>
                            <th>LAST SEEN</th>
                        </tr>
                    </thead>
                    <tbody id="opcuaTableBody">
                        <?php 
                        mysqli_data_seek($opcua_result, 0);
                        while ($row = mysqli_fetch_assoc($opcua_result)): 
                    ?>
                    <tr>
                        <td><strong style="font-family: monospace;"><?php echo htmlspecialchars($row['client_application']); ?></strong></td>
                        <td><div class="status-badge status-<?php echo $row['status']; ?>"><span class="led led-<?php echo $row['status']; ?>"></span><?php echo strtoupper($row['status']); ?></div></td>
                        <td class="timestamp"><?php echo date('H:i:s', strtotime($row['first_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['first_seen'])); ?></small></td>
                        <td class="timestamp"><?php echo date('H:i:s', strtotime($row['last_seen'])); ?><br><small><?php echo date('Y-m-d', strtotime($row['last_seen'])); ?></small></td>
                    </tr>
                    <?php endwhile; ?>
                    </tbody>
                </table>
            </div>
        </div>
        <?php endif; ?>
        
        <!-- ============================================ -->
        <!-- STATUS LEGEND                                 -->
        <!-- ============================================ -->
        <?php if ($show_any_section): ?>
        <div class="industrial-card">
            <div style="display: flex; gap: 30px; justify-content: center; flex-wrap: wrap;">
                <div><span class="led led-online" style="width: 12px; height: 12px;"></span> Online/Connected</div>
                <div><span class="led led-stale" style="width: 12px; height: 12px;"></span> Stale - No data for 30+ seconds</div>
                <div><span class="led led-offline" style="width: 12px; height: 12px;"></span> Offline</div>
                <div><span style="color: var(--industrial-success); font-size: 16px;">●</span> Active/High (1)</div>
                <div><span style="color: var(--industrial-danger); font-size: 16px; opacity: 0.6;">●</span> Inactive/Low (0)</div>
            </div>
        </div>
        <?php endif; ?>
        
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
            
            // ---- MQTT ----
            const newMqttBody = doc.querySelector('#mqttTableBody');
            const oldMqttBody = document.querySelector('#mqttTableBody');
            if (newMqttBody && oldMqttBody) oldMqttBody.innerHTML = newMqttBody.innerHTML;
            
            ['mqttTotal', 'mqttOnline', 'mqttStale'].forEach(id => {
                const newEl = doc.querySelector('#' + id);
                const oldEl = document.querySelector('#' + id);
                if (newEl && oldEl) oldEl.innerHTML = newEl.innerHTML;
            });
            
            // ---- DDS Publishers ----
            const newDdsBody = doc.querySelector('#ddsTableBody');
            const oldDdsBody = document.querySelector('#ddsTableBody');
            if (newDdsBody && oldDdsBody) oldDdsBody.innerHTML = newDdsBody.innerHTML;
            
            ['ddsTotal', 'ddsOnline', 'ddsStale'].forEach(id => {
                const newEl = doc.querySelector('#' + id);
                const oldEl = document.querySelector('#' + id);
                if (newEl && oldEl) oldEl.innerHTML = newEl.innerHTML;
            });
            
            // ---- DDS Subscribers ----
            const newDdsSubBody = doc.querySelector('#ddsSubTableBody');
            const oldDdsSubBody = document.querySelector('#ddsSubTableBody');
            if (newDdsSubBody && oldDdsSubBody) oldDdsSubBody.innerHTML = newDdsSubBody.innerHTML;
            
            ['ddsSubTotal', 'ddsSubOnline', 'ddsSubStale'].forEach(id => {
                const newEl = doc.querySelector('#' + id);
                const oldEl = document.querySelector('#' + id);
                if (newEl && oldEl) oldEl.innerHTML = newEl.innerHTML;
            });
            
            // ---- TCP/TLS (flat endpoint tables) ----
            const oldTcpSection = document.querySelector('#tcpSection');
            const newTcpSection = doc.querySelector('#tcpSection');

            if (oldTcpSection && newTcpSection) {
                oldTcpSection.innerHTML = newTcpSection.innerHTML;
            } else if (!oldTcpSection && newTcpSection) {
                location.reload();
            } else if (oldTcpSection && !newTcpSection) {
                oldTcpSection.remove();
            }
            
            // ---- OPC UA ----
            const newOpcuaBody = doc.querySelector('#opcuaTableBody');
            const oldOpcuaBody = document.querySelector('#opcuaTableBody');
            if (newOpcuaBody && oldOpcuaBody) oldOpcuaBody.innerHTML = newOpcuaBody.innerHTML;
            
            ['opcuaTotal', 'opcuaOnline', 'opcuaOffline'].forEach(id => {
                const newEl = doc.querySelector('#' + id);
                const oldEl = document.querySelector('#' + id);
                if (newEl && oldEl) oldEl.innerHTML = newEl.innerHTML;
            });

            // If protocol sections appeared/disappeared, reload the page for a clean layout
            const oldSections = document.querySelectorAll('.protocol-section').length;
            const newSections = doc.querySelectorAll('.protocol-section').length;
            if (oldSections !== newSections) {
                location.reload();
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

autoRefreshInterval = setInterval(refreshData, 5000);
</script>

<?php
mysqli_close($con);
?>
<?php require '_assets/includes/foot-include.php'; ?>