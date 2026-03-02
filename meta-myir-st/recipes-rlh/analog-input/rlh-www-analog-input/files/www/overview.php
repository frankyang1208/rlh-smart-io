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

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

$device_sql = "SELECT device_type FROM device LIMIT 1";
$device_result = mysqli_query($con, $device_sql);
$device_type = $device_result ? (int)mysqli_fetch_assoc($device_result)['device_type'] : 0;

$period_sql = "SELECT value FROM record_period LIMIT 1";
$period_result = $con->query($period_sql);
$period = $period_result ? (int)$period_result->fetch_assoc()['value'] : 0;

$sql2 = "SELECT * FROM analog_input";
$results2 = mysqli_query($con, $sql2);

$result_array = [];
while ($row = mysqli_fetch_assoc($results2)) {
    // Add threshold and alert settings to the result array
    $result_array[] = [
        'id' => $row['id'],
        'name' => $row['name'],
        'note' => $row['note'],
        'calibration' => $row['calibration'] ?? 0,
        'email' => $row['email'] ?? 0,
        'trap' => $row['trap'] ?? 0,
        'threshold_low' => $row['threshold_low'] ?? '',
        'threshold_high' => $row['threshold_high'] ?? ''
    ];
}
?>

<?php require '_assets/includes/head-include.php'; ?>
<!DOCTYPE html>
<html>
<head>
	<title>Analog Input Overview</title>
    <script src="_assets/js/chart.js"></script>
    <!-- Local gaugeJS library - no internet required -->
    <script src="_assets/js/gauge.min.js"></script>
    <!-- Fallback in case local file is missing -->
    <script>
    // Check if gauge library loaded properly
    window.addEventListener('load', function() {
        if (typeof Gauge === 'undefined') {
            console.error('Gauge library failed to load from local path');
            // You could show an error message to the user
            document.body.innerHTML += '<div style="color: red; padding: 10px; margin: 10px; border: 1px solid red; border-radius: 5px;">Warning: Gauge library failed to load. Please check that _assets/js/gauge.min.js exists.</div>';
        }
    });
    </script>
    <style>
    #voltageChart {
        background-color: #ffffff; /* Solid white background */
        border: 1px solid #ddd;
        border-radius: 6px;
        box-shadow: 0 0 6px rgba(0, 0, 0, 0.1);
        width: 100%;
        height: 400px;
    }

    /* Gauge container styles */
    .gauge-container {
        display: flex;
        flex-wrap: wrap;
        justify-content: center;
        gap: 20px;
        padding: 20px 0;
    }

    .gauge-item {
        flex: 0 1 auto;
        min-width: 280px;
        max-width: 320px;
        text-align: center;
        background-color: #f8f9fa;
        border-radius: 8px;
        padding: 20px 15px;
        box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        transition: all 0.3s ease;
    }

    .gauge-title {
        font-weight: bold;
        margin-bottom: 15px;
        color: #333;
        font-size: 1.1em;
        display: flex;
        align-items: center;
        justify-content: center;
        gap: 5px;
    }

    .alert-badge {
        display: inline-block;
        width: 10px;
        height: 10px;
        border-radius: 50%;
        margin-left: 5px;
    }

    .alert-badge.active {
        background-color: #dc3545;
        animation: pulse 1.5s infinite;
    }

    @keyframes pulse {
        0% {
            box-shadow: 0 0 0 0 rgba(220, 53, 69, 0.7);
        }
        70% {
            box-shadow: 0 0 0 10px rgba(220, 53, 69, 0);
        }
        100% {
            box-shadow: 0 0 0 0 rgba(220, 53, 69, 0);
        }
    }

    .threshold-info {
        font-size: 0.8em;
        color: #666;
        margin-top: 10px;
        padding: 5px 8px;
        background-color: #fff;
        border-radius: 4px;
        display: inline-block;
    }

    .threshold-low {
        color: #dc3545;
        font-weight: bold;
    }

    .threshold-high {
        color: #dc3545;
        font-weight: bold;
    }

    .threshold-normal {
        color: #28a745;
        font-weight: bold;
    }

    .threshold-default {
        color: #ffc107;
        font-weight: bold;
        font-style: italic;
    }

    .gauge-description {
        font-size: 0.85em;
        color: #666;
        margin-top: 10px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
    }

    .gauge-canvas {
        width: 240px;
        height: 170px;
        margin: 0 auto;
    }

    .unit-label {
        font-size: 1.2em;
        color: #333;
        margin-top: 10px;
        font-weight: 600;
    }

    .unit-label.alarm {
        color: #dc3545;
        font-weight: bold;
    }

    .current-value {
        font-size: 1.4em;
        font-weight: bold;
        color: #007bff;
    }

    .unit-label.alarm .current-value {
        color: #dc3545;
    }

    .hex-value {
        font-size: 1em;
        color: #6c757d;
        margin-top: 5px;
        font-family: monospace;
    }

    .default-badge {
        display: inline-block;
        background-color: #ffc107;
        color: #000;
        font-size: 0.7em;
        padding: 2px 5px;
        border-radius: 3px;
        margin-left: 5px;
        font-weight: normal;
    }

    .max-value-indicator {
        font-size: 0.8em;
        color: #999;
        margin-top: 5px;
        font-style: italic;
    }

    /* Error message styles */
    .gauge-error {
        color: #dc3545;
        padding: 20px;
        text-align: center;
        background-color: #f8d7da;
        border: 1px solid #f5c6cb;
        border-radius: 4px;
        margin: 10px;
    }

    /* Adjust content padding */
    .content {
        padding: 1.5rem;
    }

    .mb-4 {
        margin-bottom: 1.5rem;
    }
    </style>
</head>
<body class="bg-light overview_page">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
	<?php require '_assets/includes/sidenav-include.php'; ?>
	<div class="content p-4">

		<!-- Analog Input Gauges -->
        <div class="mb-4">
            <div class="card">
                <div class="card-header bg-white font-weight-bold d-flex justify-content-between align-items-center">
                    Analog Input Values
                    <form class="form-inline">
                        <label for="updateInterval" class="mb-0 mr-2">Refresh Interval (ms):</label>
                        <input type="number" id="updateInterval" class="form-control form-control-sm mr-2" min="100" value="1000">
                        <button type="button" class="btn btn-sm btn-outline-primary" onclick="changeInterval()">Apply</button>
                    </form>
                </div>
                <div class="card-body">
                    <div id="gaugeContainer" class="gauge-container">
                        <!-- Gauges will be dynamically inserted here -->
                    </div>
                    <div id="analogConfigData" style="display: none;"><?= htmlspecialchars(json_encode($result_array)) ?></div>
                </div>
            </div>
        </div>
        
        <!-- Voltage Chart -->
        <div class="mb-4">
            <div class="card">
                <div class="card-header bg-white font-weight-bold d-flex flex-column flex-md-row justify-content-between align-items-md-center">
                    <div class="d-flex flex-column flex-md-row align-items-md-center">
                      <span class="mr-md-4 mb-2 mb-md-0">Analog Input History (Latest 24 Records)</span>
                      <form class="form-inline d-flex align-items-center" method="post" action="set-record-period.php">
                        <label for="record_period" class="mb-0 mr-2">Record every</label>
                        <input
                          type="number"
                          name="record_period"
                          id="record_period"
                          class="form-control form-control-sm mr-2"
                          min="1"
                          max="120"
                          style="width: 60px;"
                          value="<?= htmlspecialchars($period); ?>"
                          required
                        />
                        <span class="mb-0">min</span>
                        <button type="submit" class="btn btn-sm btn-outline-primary ml-2">Save</button>
                      </form>
                    </div>
                    
                    <div class="mt-3 mt-md-0 d-flex flex-wrap">
                      <a
                        href="clear-analog-history.php"
                        class="btn btn-sm btn-outline-danger mr-2"
                        onclick="return confirm('Are you sure you want to clear all analog input history?');"
                      >
                        Clear History
                      </a>
                      <a href="export-analog-history.php" class="btn btn-sm btn-outline-success">
                        Save History (CSV)
                      </a>
                    </div>
                </div>

                <div class="card-body">
                    <canvas id="voltageChart"></canvas>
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
const deviceType = <?= json_encode((int)$device_type) ?>;
const analogConfig = <?= json_encode($result_array) ?>;
const gauges = {};
const maxValues = {}; // Track maximum values seen for each channel

// Check if Gauge library is available
if (typeof Gauge === 'undefined') {
    console.error('Gauge library not loaded. Please ensure gauge.min.js exists in _assets/js/');
    document.getElementById('gaugeContainer').innerHTML = '<div class="gauge-error">Error: Gauge library failed to load. Please check that _assets/js/gauge.min.js exists and try again.</div>';
}

// Function to get threshold values based on device type and alert settings
function getThresholdValues(config) {
    const hasAlert = (config.email == 1 || config.trap == 1);
    // Start with default max value
    const defaultMaxValue = deviceType === 0 ? 20 : 10000; // 0-20mA or 0-10000mV (10V)
    
    let low, high;
    let isDefault = false;
    
    if (hasAlert && config.threshold_low !== '' && config.threshold_high !== '') {
        // Use database values if alert is enabled and thresholds are set
        low = parseFloat(config.threshold_low);
        high = parseFloat(config.threshold_high);
    } else {
        // Use default warning zones
        isDefault = true;
        if (deviceType === 0) {
            // Current mode: 4-20mA is normal range, warning below 4mA or above 20mA
            low = 4;
            high = 18;
        } else {
            // Voltage mode: 1-9V is normal range (1000-9000mV), warning below 1V or above 9V
            low = 1000; // 1V in mV
            high = 9000; // 9V in mV
        }
    }
    
    return { low, high, isDefault, hasAlert, defaultMaxValue };
}

// Function to calculate new max value based on actual reading
function calculateNewMaxValue(currentMax, actualValue) {
    if (actualValue <= currentMax) return currentMax;
    
    // Increase max value to accommodate the actual value with some headroom
    // Add 20% headroom or at least make it a nice round number
    let newMax = Math.ceil(actualValue * 1.2);
    
    // Round up to next nice number based on scale
    if (newMax < 10) {
        newMax = Math.ceil(newMax);
    } else if (newMax < 100) {
        newMax = Math.ceil(newMax / 2) * 2; // Round to nearest 2 for finer ticks
    } else if (newMax < 1000) {
        newMax = Math.ceil(newMax / 10) * 10; // Round to nearest 10
    } else if (newMax < 10000) {
        newMax = Math.ceil(newMax / 50) * 50; // Round to nearest 50
    } else {
        newMax = Math.ceil(newMax / 100) * 100; // Round to nearest 100
    }
    
    return newMax;
}

// Function to generate more dense ticks
function generateDenseLabels(maxValue, deviceType) {
    let labels = [];
    
    if (deviceType === 0) {
        // For current (mA) - generate more dense ticks
        if (maxValue <= 20) {
            // Every 2mA, ensure 0 and 20 are displayed
            for (let i = 0; i <= 20; i += 2) {
                labels.push(i);
            }
        } else if (maxValue <= 50) {
            // Every 5mA
            for (let i = 0; i <= maxValue; i += 5) {
                labels.push(i);
            }
        } else if (maxValue <= 100) {
            // Every 10mA
            for (let i = 0; i <= maxValue; i += 10) {
                labels.push(i);
            }
        } else {
            // Dynamic ticks generation, ensure sufficient density
            let step = Math.ceil(maxValue / 10); // 10 ticks
            step = Math.ceil(step / 2) * 2; // Ensure step is multiple of 2
            for (let i = 0; i <= maxValue; i += step) {
                labels.push(i);
            }
        }
    } else {
        // For voltage (mV) - generate more dense ticks
        if (maxValue <= 10000) {
            // Every 1000mV
            for (let i = 0; i <= 10000; i += 1000) {
                labels.push(i);
            }
        } else if (maxValue <= 20000) {
            // Every 2000mV
            for (let i = 0; i <= maxValue; i += 2000) {
                labels.push(i);
            }
        } else if (maxValue <= 50000) {
            // Every 5000mV
            for (let i = 0; i <= maxValue; i += 5000) {
                labels.push(i);
            }
        } else {
            // Dynamic ticks generation
            let step = Math.ceil(maxValue / 10); // 10 ticks
            step = Math.ceil(step / 100) * 100; // Ensure step is multiple of 100
            for (let i = 0; i <= maxValue; i += step) {
                labels.push(i);
            }
        }
    }
    
    return labels;
}

// Function to recreate gauge with new max value
function recreateGauge(channelId, newMaxValue) {
    const gaugeData = gauges[channelId];
    if (!gaugeData) return;
    
    const { config, low, high, isDefault, hasAlert } = gaugeData;
    const canvas = document.getElementById(`gauge_${channelId}`);
    if (!canvas) return;
    
    // Clear existing gauge
    if (gaugeData.gauge) {
        // Gauge will be garbage collected
    }
    
    // Generate more dense ticks
    const labels = generateDenseLabels(newMaxValue, deviceType);
    
    // Ensure 0 and 20 are included in labels (if applicable)
    if (deviceType === 0) {
        if (!labels.includes(0)) labels.unshift(0);
        if (newMaxValue >= 20 && !labels.includes(20)) {
            // Find appropriate position to insert 20
            for (let i = 0; i < labels.length - 1; i++) {
                if (labels[i] < 20 && labels[i + 1] > 20) {
                    labels.splice(i + 1, 0, 20);
                    break;
                }
            }
        }
    }
    
    // Adjust angle to give more space to end ticks
    const opts = {
        angle: 0.25, // Increase angle for more space at ends
        lineWidth: 0.44,
        radiusScale: 1.0,
        pointer: {
            length: 0.6,
            strokeWidth: 0.035,
            color: '#000000'
        },
        limitMax: false,
        limitMin: false,
        colorStart: '#f0f0f0',
        colorStop: '#f0f0f0',
        strokeColor: '#E0E0E0',
        generateGradient: false,
        highDpiSupport: true,
        staticLabels: {
            font: "8px sans-serif", // Slightly smaller font
            labels: labels,
            color: "#000000",
            fractionDigits: 0
        },
        staticZones: [
            {strokeStyle: "#dc3545", min: 0, max: low},
            {strokeStyle: "#28a745", min: low, max: high},
            {strokeStyle: "#dc3545", min: high, max: newMaxValue}
        ],
        gaugeType: 'donut',
    };
    
    const gauge = new Gauge(canvas).setOptions(opts);
    gauge.maxValue = newMaxValue;
    gauge.setMinValue(0);
    gauge.animationSpeed = 32;
    
    // Update gauge data
    gauges[channelId].gauge = gauge;
    gauges[channelId].currentMaxValue = newMaxValue;
    
    // Update max value display if needed
    const maxIndicator = document.getElementById(`max_indicator_${channelId}`);
    if (maxIndicator) {
        maxIndicator.textContent = `Max: ${formatValue(newMaxValue, deviceType)}`;
    }
}

// Initialize gauges
function initializeGauges() {
    // Don't proceed if Gauge library is not available
    if (typeof Gauge === 'undefined') {
        return;
    }
    
    const container = document.getElementById('gaugeContainer');
    container.innerHTML = ''; // Clear existing content
    
    analogConfig.forEach((config, index) => {
        const gaugeId = `gauge_${config.id}`;
        const unit = deviceType === 0 ? 'mA' : 'mV';
        const { low, high, isDefault, hasAlert, defaultMaxValue } = getThresholdValues(config);
        
        // Initialize max value tracking
        maxValues[config.id] = defaultMaxValue;
        
        // Create gauge container with larger size
        const gaugeItem = document.createElement('div');
        gaugeItem.className = 'gauge-item';
        gaugeItem.id = `gauge_container_${config.id}`;
        
        // Create title with appropriate badge
        let titleHtml = `<div class="gauge-title">AI${index + 1}: ${config.name || 'Unnamed'}`;
        if (hasAlert) {
            titleHtml += `<span class="alert-badge" id="badge_${config.id}" title="Alert enabled"></span>`;
        }
        if (isDefault) {
            titleHtml += `<span class="default-badge" title="Using default warning zones">Default</span>`;
        }
        titleHtml += `</div>`;
        
        // Create threshold info display
        let thresholdHtml = '';
        if (isDefault) {
            thresholdHtml = `
                <div class="threshold-info">
                    <span class="threshold-default">▼ Below ${formatValue(low, deviceType)}</span>
                    <span class="threshold-normal">● Normal</span>
                    <span class="threshold-default">▲ Above ${formatValue(high, deviceType)}</span>
                </div>
            `;
        } else {
            thresholdHtml = `
                <div class="threshold-info">
                    <span class="threshold-low">▼ ${formatValue(low, deviceType)}</span> 
                    <span class="threshold-normal">● Normal</span>
                    <span class="threshold-high">▲ ${formatValue(high, deviceType)}</span>
                </div>
            `;
        }
        
        gaugeItem.innerHTML = `
            ${titleHtml}
            <canvas id="${gaugeId}" class="gauge-canvas"></canvas>
            <div class="unit-label" id="unit_label_${config.id}">
                <span class="current-value" id="value_${config.id}">0.000</span> ${unit}
            </div>
            <div class="hex-value" id="hex_${config.id}">0x0000</div>
            <div class="max-value-indicator" id="max_indicator_${config.id}">Max: ${formatValue(defaultMaxValue, deviceType)}</div>
            ${thresholdHtml}
            <div class="gauge-description" title="${config.note || ''}">${config.note || 'No description'}</div>
        `;
        container.appendChild(gaugeItem);
        
        // Initialize gauge with default max value
        const canvas = document.getElementById(gaugeId);
        
        // Generate more dense initial ticks
        const labels = generateDenseLabels(defaultMaxValue, deviceType);
        
        // Adjust angle for more space at ends
        const opts = {
            angle: 0.25, // Increase angle
            lineWidth: 0.44,
            radiusScale: 1.0,
            pointer: {
                length: 0.6,
                strokeWidth: 0.035,
                color: '#000000'
            },
            limitMax: false,
            limitMin: false,
            colorStart: '#f0f0f0',
            colorStop: '#f0f0f0',
            strokeColor: '#E0E0E0',
            generateGradient: false,
            highDpiSupport: true,
            staticLabels: {
                font: "8px sans-serif", // Slightly smaller font
                labels: labels,
                color: "#000000",
                fractionDigits: 0
            },
            staticZones: [
                {strokeStyle: "#dc3545", min: 0, max: low},
                {strokeStyle: "#28a745", min: low, max: high},
                {strokeStyle: "#dc3545", min: high, max: defaultMaxValue}
            ],
            gaugeType: 'donut',
        };
        
        const gauge = new Gauge(canvas).setOptions(opts);
        gauge.maxValue = defaultMaxValue;
        gauge.setMinValue(0);
        gauge.animationSpeed = 32;
        
        gauges[config.id] = {
            gauge: gauge,
            config: config,
            low: low,
            high: high,
            isDefault: isDefault,
            hasAlert: hasAlert,
            currentMaxValue: defaultMaxValue
        };
    });
}

// Helper function to format values with appropriate units
function formatValue(value, type) {
    if (type === 0) {
        return value.toFixed(1) + ' mA';
    } else {
        if (value >= 1000) {
            return (value / 1000).toFixed(2) + ' V';
        } else {
            return value.toFixed(0) + ' mV';
        }
    }
}

// Update gauge value and check alarm status
function updateGaugeValue(channelId, value, hexValue) {
    const gaugeData = gauges[channelId];
    if (!gaugeData) return;
    
    const { gauge, low, high, hasAlert, currentMaxValue } = gaugeData;
    
    // Check if we need to increase the max value
    if (value > currentMaxValue) {
        const newMaxValue = calculateNewMaxValue(currentMaxValue, value);
        maxValues[channelId] = newMaxValue;
        recreateGauge(channelId, newMaxValue);
        // Get the updated gauge data
        const updatedGaugeData = gauges[channelId];
        if (updatedGaugeData) {
            updatedGaugeData.gauge.set(value);
        }
    } else {
        // Just update the pointer position
        gauge.set(value);
    }
    
    // Update hex display
    const hexSpan = document.getElementById(`hex_${channelId}`);
    if (hexSpan) {
        hexSpan.textContent = hexValue;
    }
    
    // Update max indicator
    const maxIndicator = document.getElementById(`max_indicator_${channelId}`);
    if (maxIndicator && gauges[channelId]) {
        maxIndicator.textContent = `Max: ${formatValue(gauges[channelId].currentMaxValue, deviceType)}`;
    }
    
    // Update alarm state for text and border only
    const unitLabel = document.getElementById(`unit_label_${channelId}`);
    const badge = document.getElementById(`badge_${channelId}`);
    const container = document.getElementById(`gauge_container_${channelId}`);
    
    if (value < low || value > high) {
        // In warning zone - update text and border only
        unitLabel.classList.add('alarm');
        if (badge && hasAlert) badge.classList.add('active');
        if (container) container.style.border = '2px solid #dc3545';
    } else {
        // Normal state
        unitLabel.classList.remove('alarm');
        if (badge) badge.classList.remove('active');
        if (container) container.style.border = 'none';
    }
}

// Fetch and display analog data
async function fetchAnalogData() {
    try {
        const response = await fetch('retrieve-analog-data.php');
        const data = await response.json();

        if (Array.isArray(data)) {
            data.forEach(item => {
                const valueSpan = document.getElementById(`value_${item.id}`);
                if (!valueSpan) return;

                const analog = analogConfig.find(cfg => cfg.id == item.id);
                if (!analog) {
                    valueSpan.textContent = "N/A";
                    return;
                }

                const actValue = parseFloat(item.decimal_value);
                const hexValue = parseInt(item.hex_value);
                
                if (isNaN(actValue) || isNaN(hexValue)) {
                    if (isNaN(actValue)) valueSpan.textContent = "Invalid";
                    return;
                }

                const unit = deviceType === 0 ? " mA" : " mV";
                const formattedActValue = actValue.toFixed(3);
                const formattedHexValue = "0x" + hexValue.toString(16).toUpperCase().padStart(4, '0');
                
                // Update gauge value - will auto-adjust max if needed
                if (gauges[item.id]) {
                    updateGaugeValue(item.id, actValue, formattedHexValue);
                }
                
                // Update value display
                valueSpan.textContent = formattedActValue;
            });
        } else if (data.error) {
            console.error("Server error:", data.error);
        }
    } catch (error) {
        console.error("Fetch error:", error);
    }
}

// === Dynamic Interval Logic ===
let intervalId = null;
let currentInterval = 1000;

function startFetching(interval) {
    if (intervalId) clearInterval(intervalId);
    intervalId = setInterval(fetchAnalogData, interval);
    currentInterval = interval;
}

function changeInterval() {
    const input = document.getElementById('updateInterval');
    const newInterval = parseInt(input.value);
    if (!isNaN(newInterval) && newInterval >= 500) {
        startFetching(newInterval);
    } else {
        alert("Please enter a valid interval (minimum 500 ms).");
    }
}

// Initialize gauges only once
initializeGauges();

// Initial fetch
fetchAnalogData();

// Start auto-refresh
startFetching(currentInterval);
</script>


<script>
async function fetchAnalogHistoryData() {
    try {
        const response = await fetch('fetch_analog_history_data.php');
        const data = await response.json();

        if (data.error) {
            console.error("Error fetching data:", data.error);
            return;
        }

        const colors = ['#e6194b', '#3cb44b', '#4363d8', '#911eb4'];
        const maxPoints = 24;

        const longestLength = Math.min(
            Math.max(...data.voltages.map(channel => channel.length)),
            maxPoints
        );

        const timeLabels = data.timeLabels.slice(0, longestLength);

        const datasets = data.voltages.map((channel, index) => {
            const paddedData = channel.slice(0, longestLength);
            while (paddedData.length < longestLength) {
                paddedData.push(null);
            }
            return {
                label: `AI${index + 1}`,
                data: paddedData,
                fill: false,
                borderColor: colors[index],
                borderWidth: 1.5,
                tension: 0.1,
                pointRadius: 2,
                pointHoverRadius: 4,
                spanGaps: false
            };
        });

        const ctx = document.getElementById('voltageChart').getContext('2d');

        new Chart(ctx, {
            type: 'line',
            data: {
                labels: timeLabels,
                datasets: datasets
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    y: {
                        beginAtZero: true,
                        title: {
                            display: true,
                            text: deviceType === 0 ? 'Current (mA)' : 'Voltage (mV)'
                        }
                    },
                    x: {
                        title: {
                            display: true,
                            text: 'Time (HH:mm)'
                        }
                    }
                },
                plugins: {
                    legend: {
                        display: true,
                        position: 'top',
                        labels: {
                            usePointStyle: true,
                            pointStyle: 'line'
                        }
                    }
                }
            },
            plugins: [
                {
                    // Paint solid background before rendering the chart
                    id: 'solidBackground',
                    beforeDraw: (chart) => {
                        const ctx = chart.ctx;
                        ctx.save();
                        ctx.globalCompositeOperation = 'destination-over';
                        ctx.fillStyle = '#ffffff';  // Solid white background
                        ctx.fillRect(0, 0, chart.width, chart.height);
                        ctx.restore();
                    }
                },
                {
                    id: 'drawChannelLabelsOnLine',
                    afterDatasetsDraw(chart) {
                        const { ctx } = chart;
                        chart.data.datasets.forEach((dataset, index) => {
                            const meta = chart.getDatasetMeta(index);
                            const points = meta.data;

                            if (points.length < 2) return;

                            const xIndex = Math.floor((points.length - 1) * (index + 1) / (chart.data.datasets.length + 1));
                            const point = points[xIndex];

                            if (point && point.x != null && point.y != null) {
                                ctx.save();
                                ctx.font = 'bold 12px sans-serif';
                                ctx.fillStyle = dataset.borderColor;
                                ctx.textAlign = 'center';
                                ctx.textBaseline = 'bottom';
                                ctx.fillText(`AI${index + 1}`, point.x, point.y - 6);
                                ctx.restore();
                            }
                        });
                    }
                }
            ]
        });

    } catch (error) {
        console.error("Fetch error:", error);
    }
}

fetchAnalogHistoryData();
</script>

</body>
</html>