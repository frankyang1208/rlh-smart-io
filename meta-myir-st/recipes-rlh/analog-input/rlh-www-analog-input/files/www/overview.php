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
    $result_array[] = $row;
}
?>

<?php require '_assets/includes/head-include.php'; ?>
<!DOCTYPE html>
<html>
<head>
	<title>Overview</title>
    <script src="_assets/js/chart.js"></script>
    <style>
    #voltageChart {
        background-color: #ffffff; /* Solid white background */
        border: 1px solid #ddd;
        border-radius: 6px;
        box-shadow: 0 0 6px rgba(0, 0, 0, 0.1);
        width: 100%;
        height: 400px;
    }
    </style>
</head>
<body class="bg-light overview_page">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
	<?php require '_assets/includes/sidenav-include.php'; ?>
	<div class="content p-4">

		<!-- Analog Input Table -->
        <div class="mb-4">
            <div class="card">
                <div class="card-header bg-white font-weight-bold d-flex justify-content-between align-items-center">
                    Analog Input Table
                    <form class="form-inline">
                        <label for="updateInterval" class="mb-0 mr-2">Refresh Interval (ms):</label>
                        <input type="number" id="updateInterval" class="form-control form-control-sm mr-2" min="100" value="1000">
                        <button type="button" class="btn btn-sm btn-outline-primary" onclick="changeInterval()">Apply</button>
                    </form>
                </div>
                <div class="card-body table-responsive">
                    <table class="table table-striped mb-0">
                        <thead class="bg-dark text-light">
                            <tr>
                                <th>No.</th>
                                <th>Calibration</th>
                                <th>Analog Value</th>
                                <th>HexDecimal</th>
                                <th>Name</th>
                                <th>Description</th>
                            </tr>
                        </thead>
                        <tbody>
                            <?php foreach ($result_array as $index => $row): ?>
                            <tr>
                                <th scope="row"><?= $index + 1 ?></th>
                                <td><?= $row['calibration'] == 1 ? 'Yes' : 'No' ?></td>
                                <td id="dec_<?= htmlspecialchars($row['id']) ?>"></td>
                                <td id="hex_<?= htmlspecialchars($row['id']) ?>"></td>
                                <td><?= htmlspecialchars($row['name']) ?></td>
                                <td><?= htmlspecialchars($row['note']) ?></td>
                            </tr>
                            <?php endforeach; ?>
                        </tbody>
                    </table>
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

	</div> <!-- content -->
</div> <!-- d-flex -->

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>

<script>
const deviceType = <?= json_encode((int)$device_type) ?>;
const analogConfig = <?= json_encode($result_array) ?>;
const previousValues = {};

// Fetch and display analog data
async function fetchAnalogData() {
    try {
        const response = await fetch('retrieve-analog-data.php');
        const data = await response.json();

        if (Array.isArray(data)) {
            data.forEach(item => {
                const actCell = document.getElementById(`dec_${item.id}`);
                const hexCell = document.getElementById(`hex_${item.id}`);
                if (!actCell || !hexCell) return;

                const analog = analogConfig.find(cfg => cfg.id == item.id);
                if (!analog) {
                    actCell.textContent = "N/A";
                    hexCell.textContent = "N/A";
                    return;
                }

                const actValue = parseFloat(item.decimal_value);
                const hexValue = parseInt(item.hex_value); // for hex display
                if (isNaN(actValue) || isNaN(hexValue)) {
                    if (isNaN(actValue)) actCell.textContent = "Invalid";
                    if (isNaN(hexValue)) hexCell.textContent = "Invalid";
                    return;
                }

                const unit = deviceType === 0 ? " mA" : " V";
                const formattedActValue = actValue.toFixed(3) + unit;
                const formattedHexValue = "0x" + hexValue.toString(16).toUpperCase().padStart(4, '0');

                const prev = previousValues[item.id];
                previousValues[item.id] = actValue;

                if (prev !== undefined) {
                    const changed = actValue > prev ? "#d4edda" : actValue < prev ? "#f8d7da" : "";
                    const weight = changed ? "bold" : "";

                    actCell.style.backgroundColor = changed;
                    actCell.style.fontWeight = weight;
                    hexCell.style.backgroundColor = changed;
                    hexCell.style.fontWeight = weight;
                }

                actCell.textContent = formattedActValue;
                hexCell.textContent = formattedHexValue;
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

// Initial fetch and auto-refresh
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