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

if ($_SESSION['id'] == 2) { // user is the guest and can only view the overview page
	header('Location: overview.php');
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


			<h2 class="mb-4">Overview:</h2>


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
    // Function to refresh output status
    function refreshOutputStatus() {
        fetch('get-output-status.php') // We'll create this PHP file
            .then(response => response.json())
            .then(data => {
                if (data && data.length > 0) {
                    // Update each output row in the table
                    data.forEach((output, index) => {
                        const rowIndex = index + 1; // Table rows start from 1
                        const statusCell = document.querySelector(`.table.table-striped tbody tr:nth-child(${rowIndex}) td:nth-child(2)`);
                        
                        if (statusCell) {
                            // Update status with appropriate styling
                            if (output.status == 0) {
                                statusCell.innerHTML = '<span class="text-danger"><i class="fa fa-fw fa-times"></i> OFF</span>';
                            } else {
                                statusCell.innerHTML = '<span class="text-success"><i class="fa fa-fw fa-check"></i> ON</span>';
                            }
                        }
                    });
                    
                    // Optional: Log refresh time
                    const currentTime = new Date().toLocaleTimeString();
                    console.log(`Output status refreshed at: ${currentTime}`);
                }
            })
            .catch(error => {
                console.error('Error refreshing output status:', error);
            });
    }
    
    // Auto-refresh function
    function startAutoRefresh() {
        // Refresh immediately on page load
        refreshOutputStatus();
        
        // Set interval for automatic refresh (every 2 seconds)
        setInterval(() => {
            refreshOutputStatus();
        }, 2000); // Refresh output status every 2 seconds
    }
    
    // Start auto-refresh when page loads
    document.addEventListener('DOMContentLoaded', startAutoRefresh);
</script>
</body>
</html>
