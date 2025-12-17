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


// get current values for page
$sql = "SELECT * FROM event_log ORDER BY id DESC FOR UPDATE;";
$results = mysqli_query($con, $sql);

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Event Log</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Event Log</h2>
            
            <div id="error_message_event_log" class="error_message">
                <p>
                    <?php 
                        $error_message_event_log = $_SESSION['error_message_event_log'];
                        echo $error_message_event_log;
                    ?>
                </p>
            </div>
            <div id="success_message_event_log" class="success_message">
                <p>
                    <?php 
                        $success_message_event_log = $_SESSION['success_message_event_log'];
                        echo $success_message_event_log;
                    ?>
                </p>
            </div>

		    <div class="card mb-4">
		        <div class="card-body">
			        
			        <table id="event_log_table" class="display" style="width:100%">
					    <thead>
							<tr>
								<th>Date/Time</th>
								<th>Message</th>
							</tr>
						</thead>					
						<tbody>
				            <?php
					            while($row = mysqli_fetch_array($results)) {
									echo '<tr>';
										echo '<td>';
											echo $row['date_time'];
										echo '</td>';
										echo '<td>';
											echo $row['log_text'];
										echo '</td>';
									echo '</tr>';  
								}
					        ?>
						</tbody>
						<tfoot>
							<tr>
								<th class="table_foot_date">Date/Time</th>
								<th class="table_foot_message">Message</th>
							</tr>
						</tfoot>
					</table>
		            
		        </div>
		    </div>
		    
		    <!-- form -->
		    <div class="card mb-4">
		        <div class="card-body">
			        <form action="_assets/admin/admin-event-log.php"  method="post">
		            	<button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Clear Log</button>
			        </form>
		            <div id="clear_log_message" class="clear_log_message"></div>
		        </div>
		    </div>
		    <!-- end form -->
		    
        </div>
    </div>

<?php require '_assets/includes/foot-include.php'; ?>