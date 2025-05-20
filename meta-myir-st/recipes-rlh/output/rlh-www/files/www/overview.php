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


// get device name for page (from network page)
//$sql3 = "SELECT hostname FROM network FOR UPDATE;";
//$results3 = mysqli_query($con, $sql3);
//$row3 = mysqli_fetch_assoc($results3);

// place device name in variable
//$host_name = $row3['hostname'];


// get current values for page
$sql2 = "SELECT * FROM output;";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array[] = $row2;
}

// replace status value with ON or OFF
foreach($result_array as &$value) {
    if($value['status'] == 0) {
        $value['status'] = '<span class="text-danger"><i class="fa fa-fw fa-times"></i> OFF</span>';
    }
    else {
        $value['status'] = '<span class="text-success"><i class="fa fa-fw fa-check"></i> ON</span>';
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


			<h2 class="mb-4">Overview: <?php echo $host_name; ?></h2>


			<div class="mb-4">
				<!-- top row info -->
                <table class="table table-striped">
                    <thead class="bg-dark text-light">
                        <tr>
                            <th scope="col">Output</th>
                            <th scope="col">Status</th>
                            <th scope="col">Name</th>
                            <th scope="col">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <th scope="row">1</th>
                            <td><?php echo $result_array[0]['status']; ?></td>
                            <td><?php echo $result_array[0]['name']; ?></td>
                            <td><?php echo $result_array[0]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">2</th>
                            <td><?php echo $result_array[1]['status']; ?></td>
                            <td><?php echo $result_array[1]['name']; ?></td>
                            <td><?php echo $result_array[1]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">3</th>
                            <td><?php echo $result_array[2]['status']; ?></td>
                            <td><?php echo $result_array[2]['name']; ?></td>
                            <td><?php echo $result_array[2]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">4</th>
                            <td><?php echo $result_array[3]['status']; ?></td>
                            <td><?php echo $result_array[3]['name']; ?></td>
                            <td><?php echo $result_array[3]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">5</th>
                            <td><?php echo $result_array[4]['status']; ?></td>
                            <td><?php echo $result_array[4]['name']; ?></td>
                            <td><?php echo $result_array[4]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">6</th>
                            <td><?php echo $result_array[5]['status']; ?></td>
                            <td><?php echo $result_array[5]['name']; ?></td>
                            <td><?php echo $result_array[5]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">7</th>
                            <td><?php echo $result_array[6]['status']; ?></td>
                            <td><?php echo $result_array[6]['name']; ?></td>
                            <td><?php echo $result_array[6]['note']; ?></td>
                        </tr>
                        <tr>
                            <th scope="row">8</th>
                            <td><?php echo $result_array[7]['status']; ?></td>
                            <td><?php echo $result_array[7]['name']; ?></td>
                            <td><?php echo $result_array[7]['note']; ?></td>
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
                                            $sql = "SELECT * FROM event_log ORDER BY id DESC LIMIT 10";
                                            $results = mysqli_query($con, $sql);
                                    
                                            if (!$results) {
                                                $error = mysqli_error($con);
                                                echo '<tr><td colspan="2">Query Error: ' . $error . '</td></tr>';
                                    
                                                if (strpos($error, 'crashed') !== false) {
                                                    echo '<tr><td colspan="2">Attempting to repair table...</td></tr>';
                                    
                                                    $repair = mysqli_query($con, "REPAIR TABLE event_log;");
                                                    if ($repair) {
                                                        echo '<tr><td colspan="2">Table repaired. Retrying query...</td></tr>';
                                                        $results = mysqli_query($con, $sql);
                                                    }
                                    
                                                    if (!$repair || !$results) {
                                                        echo '<tr><td colspan="2">Repair failed. Attempting to restore database...</td></tr>';
                                    
                                                        // Run shell command to restore DB from SQL dump
                                                        $cmd = "mysql -uroot -prlh@admin smart_db < /etc/smart_db.sql";
                                                        shell_exec($cmd);
                                    
                                                        // Try the query again after restoring
                                                        $results = mysqli_query($con, $sql);
                                    
                                                        if (!$results) {
                                                            echo '<tr><td colspan="2">Restore failed: ' . mysqli_error($con) . '</td></tr>';
                                                        }
                                                    }
                                                }
                                            }
                                    
                                            if ($results && mysqli_num_rows($results) > 0) {
                                                while($row = mysqli_fetch_array($results)) {
                                                    echo '<tr><td>' . $row['date_time'] . '</td><td>' . $row['log_text'] . '</td></tr>';
                                                }
                                            } elseif ($results) {
                                                echo '<tr><td colspan="2">No event log data available.</td></tr>';
                                            }
                                        } else {
                                            echo '<tr><td colspan="2">Database not connected</td></tr>';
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
