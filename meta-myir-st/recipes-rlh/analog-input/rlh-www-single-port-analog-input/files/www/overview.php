<?php require '_assets/includes/db-connection-include.php'; ?>

<?php
// We need to use sessions, so you should always start sessions using the below code.
session_start();
// If the user is not logged in redirect to the login page...
if (!isset($_SESSION['loggedin'])) {
	header('Location: login.php');
	exit();
}


// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

$device_sql = "SELECT device_type FROM device;";
$device_result = mysqli_query($con, $device_sql);
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'];

$sql2 = "SELECT * FROM analog_input";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array[] = $row2;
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

            <!--
			<h2 class="mb-4">Overview: <?php echo $host_name; ?></h2>
            -->

			<div class="mb-4">
				<!-- top row info -->
                <table class="table table-striped">
                    <thead class="bg-dark text-light">
                        <tr>
                            <th scope="col">AnaLog Input</th>
                            <th scope="col">Analog Value</th>
                            <th scope="col">HexDecimal</th>
                            <th scope="col">Name</th>
                            <th scope="col">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <th scope="row">1</th>
                            <td id="dec_1"></td>
                            <td id="hex_1"></td>
                            <td><?php echo $result_array[0]['name']; ?></td>
                            <td><?php echo $result_array[0]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">2</th>
                            <td id="dec_2"></td>
                            <td id="hex_2"></td>
                            <td><?php echo $result_array[1]['name']; ?></td>
                            <td><?php echo $result_array[1]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">3</th>
                            <td id="dec_3"></td>
                            <td id="hex_3"></td>
                            <td><?php echo $result_array[2]['name']; ?></td>
                            <td><?php echo $result_array[2]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">4</th>
                            <td id="dec_4"></td>
                            <td id="hex_4"></td>
                            <td><?php echo $result_array[3]['name']; ?></td>
                            <td><?php echo $result_array[3]['note']; ?></td>
                        </tr>

                    </tbody>
                </table>
                
			</div>

			<div class="row mb-4">
				<div class="col-md-12">
					<div class="card">
						<div class="card-header bg-white font-weight-bold">
							Event Log Snapshot
						</div>
						<div class="card-body">
							
							<table id="event_log_table_overview" class="display" style="width:100%">
							    <thead>
									<tr>
										<th>Date/Time</th>
										<th>Message</th>
									</tr>
								</thead>					
								<tbody>
						            <?php
                                    if ($con) {
                                        try {
                                            $sql = "SELECT * FROM event_log ORDER BY id DESC LIMIT 10";
                                            $results = mysqli_query($con, $sql);
                                    
                                            if ($results && mysqli_num_rows($results) > 0) {
                                                while ($row = mysqli_fetch_array($results)) {
                                                    echo '<tr><td>' . htmlspecialchars($row['date_time']) . '</td><td>' . htmlspecialchars($row['log_text']) . '</td></tr>';
                                                }
                                            } else {
                                                echo '<tr><td colspan="2">No event log data available.</td></tr>';
                                            }
                                    
                                        } catch (Throwable $e) {
                                            // Attempt to repair the table if it's crashed
                                            try {
                                                mysqli_query($con, "REPAIR TABLE event_log");
                                                // Retry the original query
                                                $results = mysqli_query($con, $sql);
                                                if ($results && mysqli_num_rows($results) > 0) {
                                                    while ($row = mysqli_fetch_array($results)) {
                                                        echo '<tr><td>' . htmlspecialchars($row['date_time']) . '</td><td>' . htmlspecialchars($row['log_text']) . '</td></tr>';
                                                    }
                                                } else {
                                                    echo '<tr><td colspan="2">No event log data available after repair.</td></tr>';
                                                }
                                            } catch (Throwable $repairException) {
                                                // If repair also fails, reload from backup
                                                echo "<script>console.error('Repair failed: " . addslashes($repairException->getMessage()) . "');</script>";
                                                $cmd = "mysql -uroot -prlh@admin smart_db < /etc/smart_db.sql";
                                                exec($cmd);
                                                echo "<script>console.warn('Database restored from backup.');</script>";
                                            }
                                        }
                                    } else {
                                        die('Failed to connect to MySQL: ' . mysqli_connect_error());
                                    }
                                    ?>
								</tbody>
							</table>
							
						</div>
						<div class="card-footer bg-white">
			            	<div><a href="event-log.php"><i class="fa fa-fw fa-file-alt"> </i>See full Event Log</a></div>
			        	</div>
					</div>
				</div>
				
			</div>
		</div>
	</div>
    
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
                    const caliMin = parseInt(analog.cali_min, 16); // Convert hex to decimal
                    const caliMax = parseInt(analog.cali_max, 16);
                    
                    let value = 0;
                    if (deviceType === 0) { // 4–20mA
                        if (analog.calibration === 1) {
                            value = 16 * (hexVal - caliMin) / (caliMax - caliMin);
                        } else {
                            value = 20 * hexVal / 0x7FFF;
                        }
                    } else if (deviceType === 1) { // 0–10V
                        if (analog.calibration === 1) {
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

    
    
</body>
</html>