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

			<h2 class="mb-4">Overview: </h2>

			<div class="mb-4">
				<!-- top row info -->
                <table class="table table-striped" id="input-table">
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
                
                <table class="table table-striped" id="output-table">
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
// Function to fetch both input and output status
function refreshAllStatus() {
    // Fetch input status
    fetch('get-input-status.php')
        .then(response => response.json())
        .then(inputData => {
            if (inputData && inputData.length > 0) {
                // Get the input table by ID
                const inputTable = document.getElementById('input-table');
                if (inputTable) {
                    const rows = inputTable.querySelectorAll('tbody tr');
                    
                    // Update each input row
                    inputData.forEach((input, index) => {
                        if (rows[index]) {
                            // Get all cells in this row
                            const cells = rows[index].querySelectorAll('td');
                            
                            // Status should be the first td (index 0)
                            // because the first column is a th with scope="row"
                            if (cells.length >= 1) {
                                const statusCell = cells[0]; // First td is status column
                                
                                if (input.status == 0) {
                                    statusCell.innerHTML = '<span class="text-danger"><i class="fa fa-fw fa-times"></i> OFF</span>';
                                } else {
                                    statusCell.innerHTML = '<span class="text-success"><i class="fa fa-fw fa-check"></i> ON</span>';
                                }
                            }
                        }
                    });
                }
            }
        })
        .catch(error => {
            console.error('Error refreshing input status:', error);
        });
    
    // Fetch output status
    fetch('get-output-status.php')
        .then(response => response.json())
        .then(outputData => {
            if (outputData && outputData.length > 0) {
                // Get the output table by ID
                const outputTable = document.getElementById('output-table');
                if (outputTable) {
                    const rows = outputTable.querySelectorAll('tbody tr');
                    
                    // Update each output row
                    outputData.forEach((output, index) => {
                        if (rows[index]) {
                            // Get all cells in this row
                            const cells = rows[index].querySelectorAll('td');
                            
                            // Status should be the first td (index 0)
                            // because the first column is a th with scope="row"
                            if (cells.length >= 1) {
                                const statusCell = cells[0]; // First td is status column
                                
                                if (output.status == 0) {
                                    statusCell.innerHTML = '<span class="text-muted"><i class="fa fa-lightbulb-o"></i> OFF</span>';
                                } else {
                                    statusCell.innerHTML = '<span class="text-success"><i class="fa fa-lightbulb-o"></i> ON</span>';
                                }
                            }
                        }
                    });
                }
            }
        })
        .catch(error => {
            console.error('Error refreshing output status:', error);
        });
}

// Combined refresh function
function refreshAll() {
    refreshAllStatus();
}

// Auto-refresh setup
function startAutoRefresh() {
    // Initial refresh
    refreshAll();
    
    // Auto-refresh inputs and outputs every 2 seconds
    setInterval(refreshAllStatus, 2000);
}

// Start when DOM is loaded
document.addEventListener('DOMContentLoaded', startAutoRefresh);
</script>
    
</body>
</html>