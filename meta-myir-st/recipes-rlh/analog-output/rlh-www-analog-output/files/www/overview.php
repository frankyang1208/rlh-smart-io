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

$con = new mysqli($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if ($con->connect_errno) {
    die('Failed to connect to MySQL: ' . $con->connect_error);
}

$device_sql = "SELECT device_type FROM device LIMIT 1";
$device_result = $con->query($device_sql);
$device_type = $device_result ? (int)$device_result->fetch_assoc()['device_type'] : 0;

$period_sql = "SELECT value FROM record_period LIMIT 1";
$period_result = $con->query($period_sql);
$period = $period_result ? (int)$period_result->fetch_assoc()['value'] : 0;

$sql2 = "SELECT * FROM analog_output";
$results2 = $con->query($sql2);

$result_array = [];
while ($row = $results2->fetch_assoc()) {
    // Add threshold and alert settings to the result array
    $result_array[] = [
        'id' => $row['id'],
        'name' => $row['name'],
        'note' => $row['note'],
        'calibration' => $row['calibration'],
        'offset_check' => $row['offset_check'],
        'gain_check' => $row['gain_check'],
        'email' => $row['email'] ?? 0,
        'trap' => $row['trap'] ?? 0,
        'threshold_low' => $row['threshold_low'] ?? '',
        'threshold_high' => $row['threshold_high'] ?? ''
    ];
}

require '_assets/includes/head-include.php';
?>
<!DOCTYPE html>
<html>
<head>
    <title>Overview</title>
    <script src="_assets/js/chart.js"></script>
    <script src="_assets/js/gauge.min.js"></script>
    <style>
#voltageChart {
    background-color: #ffffff;
    border-radius: 8px;
    box-shadow: 0 0 8px rgba(0, 0, 0, 0.1);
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
    padding: 15px 10px 25px 10px;
    box-shadow: 0 2px 4px rgba(0,0,0,0.1);
    transition: all 0.3s ease;
    position: relative;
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
    margin-top: 15px;
    margin-bottom: 5px;
    padding: 5px 8px;
    background-color: #fff;
    border-radius: 4px;
    display: inline-block;
    box-shadow: 0 1px 3px rgba(0,0,0,0.1);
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
    background-color: #f0f0f0;
    padding: 4px 8px;
    border-radius: 4px;
}

.gauge-canvas {
    width: 240px;
    height: 180px;
    margin: 5px auto 15px auto;
    display: block;
}

.unit-label {
    font-size: 1.2em;
    color: #333;
    margin-top: 10px;
    margin-bottom: 5px;
    font-weight: 600;
    background-color: #e9ecef;
    padding: 6px 12px;
    border-radius: 20px;
    display: inline-block;
}

.unit-label.alarm {
    color: #dc3545;
    font-weight: bold;
    background-color: #ffe6e6;
}

.current-value {
    font-size: 1.4em;
    font-weight: bold;
    color: #007bff;
}

.unit-label.alarm .current-value {
    color: #dc3545;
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
        <!-- Analog Output Gauges (Styled as Card) -->
        <div class="mb-4">
            <div class="card">
                <div class="card-header bg-white font-weight-bold d-flex justify-content-between align-items-center">
                    Analog Output Values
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

        <!-- Voltage Chart (Styled as Card) -->
        <div class="mb-4">
            <div class="card">
                <div class="card-header bg-white font-weight-bold d-flex flex-column flex-md-row justify-content-between align-items-md-center">
                    <div class="d-flex flex-column flex-md-row align-items-md-center">
                      <span class="mr-md-4 mb-2 mb-md-0">Analog Output History (Latest 24 Records)</span>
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
                        onclick="return confirm('Are you sure you want to clear all analog output history?');"
                      >
                        Clear History
                      </a>
                      <a href="export-analog-history.php" class="btn btn-sm btn-outline-success">
                        Save History (CSV)
                      </a>
                    </div>
                </div>
                <div class="card-body">
                    <canvas id="voltageChart" style="width: 100%; height: 400px;"></canvas>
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
    </div> <!-- content -->
</div> <!-- d-flex -->

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>

<script>
const deviceType = <?= json_encode((int)$device_type) ?>;
const analogConfig = <?= json_encode($result_array) ?>;
const gauges = {};

// Track current max values per gauge for dynamic adjustment
const gaugeMaxValues = {};

// Function to get threshold values based on device type and alert settings
function getThresholdValues(config) {
    const hasAlert = (config.email == 1 || config.trap == 1);
    const maxValue = deviceType === 0 ? 20 : 10;
    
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
            // Current mode: 4-20mA warning zone (below 4mA or above 20mA)
            low = 4;
            high = 18;
        } else {
            // Voltage mode: 1-9V warning zone (below 1V or above 9V)
            low = 1;
            high = 9;
        }
    }
    
    return { low, high, isDefault, hasAlert };
}

// Helper function to create/update gauge
function createGauge(channelId, canvas, maxValue, low, high) {
    const unit = deviceType === 0 ? 'mA' : 'V';
    
    // Generate labels based on device type and current max value
    let labels;
    if (deviceType === 0) {
        if (maxValue <= 20) {
            labels = [0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20];
        } else {
            // For values above 20mA, create dynamic labels
            const step = Math.ceil(maxValue / 10);
            labels = [];
            for (let i = 0; i <= 10; i++) {
                labels.push(Math.round(i * step));
            }
        }
    } else {
        if (maxValue <= 10) {
            labels = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10];
        } else {
            // For values above 10V, create dynamic labels
            const step = Math.ceil(maxValue / 10);
            labels = [];
            for (let i = 0; i <= 10; i++) {
                labels.push(Math.round(i * step));
            }
        }
    }
    
    // Ensure min and max values are always shown as integers
    if (labels[0] !== 0) {
        labels.unshift(0);
    }
    if (labels[labels.length - 1] !== maxValue) {
        labels.push(maxValue);
    }
    
    // Remove duplicates, sort, and convert to integers
    labels = [...new Set(labels)]
        .sort((a, b) => a - b)
        .map(val => Math.round(val)); // Ensure all labels are integers
    
    // Create zones based on thresholds (scaled to maxValue)
    const lowScaled = Math.min(low, maxValue);
    const highScaled = Math.min(high, maxValue);
    
    const staticZones = [
        {strokeStyle: "#dc3545", min: 0, max: lowScaled}, // Red zone for low warning
        {strokeStyle: "#28a745", min: lowScaled, max: highScaled}, // Green zone for normal range
        {strokeStyle: "#dc3545", min: highScaled, max: maxValue} // Red zone for high warning
    ];
    
    // Create gauge options
    const opts = {
        angle: 0.2,
        lineWidth: 0.44,
        radiusScale: 0.9,  // Slightly reduce radius scale to give more space for labels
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
            font: "10px sans-serif",  // Slightly smaller font for labels
            labels: labels,
            color: "#000000",
            fractionDigits: 0  // Set to 0 to display as integers
        },
        staticZones: staticZones,
        gaugeType: 'donut',
        margin: 0.05  // Add margin to prevent label clipping
    };
    
    const gauge = new Gauge(canvas).setOptions(opts);
    gauge.maxValue = maxValue;
    gauge.setMinValue(0);
    gauge.animationSpeed = 32;
    
    return gauge;
}

// Initialize gauges
function initializeGauges() {
    const container = document.getElementById('gaugeContainer');
    container.innerHTML = ''; // Clear existing content
    
    analogConfig.forEach((config, index) => {
        const gaugeId = `gauge_${config.id}`;
        const unit = deviceType === 0 ? 'mA' : 'V';
        const defaultMaxValue = deviceType === 0 ? 20 : 10;
        
        // Initialize max value tracking
        gaugeMaxValues[config.id] = defaultMaxValue;
        
        const { low, high, isDefault, hasAlert } = getThresholdValues(config);
        
        // Create gauge container
        const gaugeItem = document.createElement('div');
        gaugeItem.className = 'gauge-item';
        gaugeItem.id = `gauge_container_${config.id}`;
        
        // Create title with appropriate badge
        let titleHtml = `<div class="gauge-title">AO${index + 1}: ${config.name || 'Unnamed'}`;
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
                    <span class="threshold-default">▼ Warning: Below ${low} ${unit}</span>
                    <span class="threshold-normal">● Normal</span>
                    <span class="threshold-default">▲ Warning: Above ${high} ${unit}</span>
                </div>
            `;
        } else {
            thresholdHtml = `
                <div class="threshold-info">
                    <span class="threshold-low">▼ Low: ${low} ${unit}</span> 
                    <span class="threshold-normal">● Normal</span>
                    <span class="threshold-high">▲ High: ${high} ${unit}</span>
                </div>
            `;
        }
        
        gaugeItem.innerHTML = `
            ${titleHtml}
            <canvas id="${gaugeId}" class="gauge-canvas"></canvas>
            <div class="unit-label" id="unit_label_${config.id}">
                <span class="current-value" id="value_${config.id}">0.000</span> ${unit}
            </div>
            ${thresholdHtml}
            <div class="gauge-description" title="${config.note || ''}">${config.note || 'No description'}</div>
        `;
        container.appendChild(gaugeItem);
        
        // Initialize gauge
        const canvas = document.getElementById(gaugeId);
        
        // Create gauge with dynamic max value
        const gauge = createGauge(config.id, canvas, defaultMaxValue, low, high);
        
        gauges[config.id] = {
            gauge: gauge,
            config: config,
            low: low,
            high: high,
            isDefault: isDefault,
            hasAlert: hasAlert
        };
    });
}

// Update gauge value and check alarm status
function updateGaugeValue(channelId, value) {
    const gaugeData = gauges[channelId];
    if (!gaugeData) return;
    
    const { config, low, high, isDefault, hasAlert } = gaugeData;
    
    // Check if value exceeds current max value
    const currentMax = gaugeMaxValues[channelId] || (deviceType === 0 ? 20 : 10);
    
    if (value > currentMax) {
        // Calculate new max value (round up to next nice number)
        let newMax;
        if (deviceType === 0) {
            // For current: round up to next 5mA or 10mA
            if (value <= 25) {
                newMax = 25;
            } else if (value <= 30) {
                newMax = 30;
            } else if (value <= 40) {
                newMax = 40;
            } else {
                newMax = Math.ceil(value / 10) * 10;
            }
        } else {
            // For voltage: round up to next 5V or 10V
            if (value <= 15) {
                newMax = 15;
            } else if (value <= 20) {
                newMax = 20;
            } else {
                newMax = Math.ceil(value / 10) * 10;
            }
        }
        
        // Ensure new max is not less than current max
        newMax = Math.max(newMax, currentMax);
        
        // Update max value tracking
        gaugeMaxValues[channelId] = newMax;
        
        // Recreate gauge with new max value
        const canvas = document.getElementById(`gauge_${channelId}`);
        if (canvas) {
            // Remove old gauge instance
            delete gauges[channelId];
            
            // Create new gauge with updated max value
            const newGauge = createGauge(channelId, canvas, newMax, low, high);
            if (newGauge) {
                gauges[channelId] = {
                    gauge: newGauge,
                    config: config,
                    low: low,
                    high: high,
                    isDefault: isDefault,
                    hasAlert: hasAlert
                };
                
                // Set the new value
                newGauge.set(value);
            }
        }
    } else {
        // Update existing gauge value
        gaugeData.gauge.set(value);
    }
    
    // Check if value is in warning zone
    const unitLabel = document.getElementById(`unit_label_${channelId}`);
    const badge = document.getElementById(`badge_${channelId}`);
    const container = document.getElementById(`gauge_container_${channelId}`);
    
    // Check warning zones (using original thresholds, not scaled)
    if (value < low || value > high) {
        // In warning zone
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

                const act_value = parseFloat(item.actual_value);
                if (isNaN(act_value)) {
                    valueSpan.textContent = "Invalid";
                    return;
                }

                const formattedActValue = act_value.toFixed(3);
                
                // Update gauge value and check warnings
                if (gauges[item.id]) {
                    updateGaugeValue(item.id, act_value);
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
    if (intervalId) {
        clearInterval(intervalId);
    }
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

// Initialize gauges and start fetching
initializeGauges();
fetchAnalogData();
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
                label: `AO${index + 1}`,
                data: paddedData,
                fill: false,
                borderColor: colors[index],
                borderWidth: 1.5,
                tension: 0.1,
                pointRadius: 3,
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
                            text: deviceType === 0 ? 'Current (mA)' : 'Voltage (V)'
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
                    id: 'forceSolidBackground',
                    beforeDraw: (chart) => {
                        const ctx = chart.ctx;
                        ctx.save();
                        ctx.globalCompositeOperation = 'destination-over';
                        ctx.fillStyle = '#ffffff';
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
                                ctx.fillText(`AO${index + 1}`, point.x, point.y - 6);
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