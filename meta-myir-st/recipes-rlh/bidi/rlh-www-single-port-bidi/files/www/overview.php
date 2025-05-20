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

// get current values for page
$sql2 = "SELECT * FROM input";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array_in = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array_in[] = $row2;
}

// replace status value with ON or OFF
foreach($result_array_in as &$value) {
    if($value['status'] == 0) {
        $value['status'] = '<span class="text-danger"><i class="fa fa-fw fa-times"></i> OFF</span>';
    }
    else {
        $value['status'] = '<span class="text-success"><i class="fa fa-fw fa-check"></i> ON</span>';
    }
}

// get current values for page
$sql3 = "SELECT * FROM output";
$results3 = mysqli_query($con, $sql3);

// place column data in an array
$result_array_out = array();
while( $row3 = mysqli_fetch_array($results3)) {
    $result_array_out[] = $row3;
}

foreach($result_array_out as &$value1) {
    if($value1['status'] == 0) {
        // OFF – gray/dimmed lightbulb
        $value1['status'] = '<span class="text-muted"><i class="fa fa-lightbulb-o"></i> OFF</span>';
    } else {
        // ON – bright green lightbulb
        $value1['status'] = '<span class="text-success"><i class="fa fa-lightbulb-o"></i> ON</span>';
    }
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
                            <th scope="col">Input</th>
                            <th scope="col">Status</th>
                            <th scope="col">Name</th>
                            <th scope="col">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <th scope="row">1</th>
                            <td><?php echo $result_array_in[0]['status']; ?></td>
                            <td><?php echo $result_array_in[0]['name']; ?></td>
                            <td><?php echo $result_array_in[0]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">2</th>
                            <td><?php echo $result_array_in[1]['status']; ?></td>
                            <td><?php echo $result_array_in[1]['name']; ?></td>
                            <td><?php echo $result_array_in[1]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">3</th>
                            <td><?php echo $result_array_in[2]['status']; ?></td>
                            <td><?php echo $result_array_in[2]['name']; ?></td>
                            <td><?php echo $result_array_in[2]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">4</th>
                            <td><?php echo $result_array_in[3]['status']; ?></td>
                            <td><?php echo $result_array_in[3]['name']; ?></td>
                            <td><?php echo $result_array_in[3]['note']; ?></td>
                        </tr>
                    </tbody>
                </table>
                
                <table class="table table-striped">
                    <thead class="bg-dark text-light">
                        <tr>
                            <th scope="col">Relay</th>
                            <th scope="col">Status</th>
                            <th scope="col">Name</th>
                            <th scope="col">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <th scope="row">1</th>
                            <td><?php echo $result_array_out[0]['status']; ?></td>
                            <td><?php echo $result_array_out[0]['name']; ?></td>
                            <td><?php echo $result_array_out[0]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">2</th>
                            <td><?php echo $result_array_out[1]['status']; ?></td>
                            <td><?php echo $result_array_out[1]['name']; ?></td>
                            <td><?php echo $result_array_out[1]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">3</th>
                            <td><?php echo $result_array_out[2]['status']; ?></td>
                            <td><?php echo $result_array_out[2]['name']; ?></td>
                            <td><?php echo $result_array_out[2]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">4</th>
                            <td><?php echo $result_array_out[3]['status']; ?></td>
                            <td><?php echo $result_array_out[3]['name']; ?></td>
                            <td><?php echo $result_array_out[3]['note']; ?></td>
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
</body>
</html>