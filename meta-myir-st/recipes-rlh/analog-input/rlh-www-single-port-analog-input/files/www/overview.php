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

$device_sql = "SELECT device_type FROM device LIMIT 1";
$device_result = mysqli_query($con, $device_sql);
$device_type = $device_result ? (int)mysqli_fetch_assoc($device_result)['device_type'] : 0;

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
</head>
<body class="bg-light overview_page">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
	<?php require '_assets/includes/sidenav-include.php'; ?>
	<div class="content p-4">

		<!-- Analog Input Table -->
		<div class="mb-4">
			<table class="table table-striped">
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

		<!-- Event Log Snapshot -->
		<div class="row mb-4">
			<div class="col-md-12">
				<div class="card">
					<div class="card-header bg-white font-weight-bold">Event Log Snapshot</div>
					<div class="card-body">
						<table id="event_log_table_overview" class="display" style="width:100%">
							<thead>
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
										exec("mysql -uroot -prlh@admin smart_db < /etc/smart_db.sql");
										echo "<script>console.warn('Database restored from backup.');</script>";
									}
								}
								?>
							</tbody>
						</table>
					</div>
					<div class="card-footer bg-white">
						<a href="event-log.php"><i class="fa fa-fw fa-file-alt"> </i>See full Event Log</a>
					</div>
				</div>
			</div>
		</div>

	</div> <!-- content -->
</div> <!-- d-flex -->

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>

<script>
    const deviceType = <?php echo json_encode((int)$device_type); ?>;
    const analogConfig = <?php echo json_encode($result_array); ?>;
    
    async function fetchAnalogData() {
        try {
            const response = await fetch(`retrieve-analog-data.php`);
            const data = await response.json();

            if (Array.isArray(data)) {
                data.forEach(item => {
                    const hexCell = document.getElementById(`hex_${item.id}`);
                    const decCell = document.getElementById(`dec_${item.id}`);
                    if (hexCell) {
                        hexCell.textContent = item.hex_value;
                    }

                    const analog = analogConfig.find(cfg => cfg.id == item.id);
                    if (!analog) {
                        decCell.textContent = "N/A";
                        return;
                    }

                    const hexVal = parseInt(item.hex_value, 16); // Convert string hex to decimal
                    const caliMin = analog.cali_min; // Convert hex to decimal
                    const caliMax = analog.cali_max;

                    console.debug(`ID: ${item.id}, Hex: ${item.hex_value}, hexVal: ${hexVal}, caliMin: ${caliMin}, caliMax: ${caliMax}`);

                    let value = 0;
                    if (deviceType === 0) { // 4–20mA
                        if (analog.calibration == 1) {
                            value = 4 + 16 * (hexVal - caliMin) / (caliMax - caliMin);
                        } else {
                            value = 20 * hexVal / 0x7FFF;
                        }
                    } else if (deviceType == 1) { // 0–10V
                        if (analog.calibration == 1) {
                            value = 10 * (hexVal - caliMin) / (caliMax - caliMin);
                        } else {
                            value = 10 * hexVal / 0x7FFF;
                        }
                    }

                    decCell.textContent = value.toFixed(3) + (deviceType === 0 ? " mA" : " V");
                });
            } else if (data.error) {
                console.error("Server error:", data.error);
            }
        } catch (error) {
            console.error("Fetch error:", error);
        }
    }

    // Fetch data every second
    setInterval(fetchAnalogData, 1000);
    fetchAnalogData(); // Initial load
</script>


setInterval(fetchAnalogData, 1000);
fetchAnalogData();
</script>

</body>
</html>
