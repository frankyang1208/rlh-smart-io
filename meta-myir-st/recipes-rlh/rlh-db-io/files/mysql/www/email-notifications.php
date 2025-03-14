<?php require '_assets/includes/db-connection-include.php'; ?>

<?php
// We need to use sessions, so you should always start sessions using the below code.
session_start();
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
$sql = "SELECT * FROM email_cnf FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$server = $row['server'];
$port = $row['email_port'];
$encryption = $row['encrpt'];
$username = $row['username'];
$password = $row['password'];
$from = $row['sender'];
$to = $row['receiver'];
$cc = $row['cc'];
$notifications_enabled = $row['email'];
//$send_test = $row['onsave'];

if ($encryption == 1) {
    $encryption_message = 'Encryption is turned on';
    $checked1 = 'checked="checked"';
    $checked2 = '';
}
else {
    $encryption_message = 'Encryption is turned off';
    $checked1 = '';
    $checked2 = 'checked="checked"';
}

if ($notifications_enabled == 1) {
    $notifications_message = 'Notifications are turned on';
    $checked3 = 'checked="checked"';
}
else {
    $notifications_message = 'Notifications are turned off';
    $checked3 = '';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Email</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Email Notifications</h2>
            
            <div id="error_message_email_notification" class="error_message">
                <p>
                    <?php 
                        $error_message_email_notifications = $_SESSION['error_message_email_notifications'];
                        echo $error_message_email_notifications;
                    ?>
                </p>
            </div>
            <div id="success_message_email_notifications" class="success_message">
                <p>
                    <?php 
                        $success_message_email_notifications = $_SESSION['success_message_email_notifications'];
                        echo $success_message_email_notifications;
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            SMTP Server
		        </div>
		        
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $encryption_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $notifications_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-email-notifications.php"  method="post">
			            
			            <div class="form-group row">
		                    <label for="email_notifications_server" class="col-sm-2 col-form-label">Email Server:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="email_notifications_server" name="email_notifications_server" value="<?php echo $server; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_port" class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="email_notifications_port" name="email_notifications_port" value="<?php echo $port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="email_notifications_encryption" class="col-sm-2 col-form-label">Encryption:</label>
		                    <div class="col-sm-10">
		                        <div class="form-check">
									<input id="email_notifications_encryption_1" class="form-check-input" type="radio" name="email_notifications_encryption" value="0" <?php echo $checked2; ?>>
									<label class="form-check-label" for="email_notifications_encryption_1">
										None
									</label>
			            		</div>
			            		<div class="form-check">
									<input id="email_notifications_encryption_2" class="form-check-input" type="radio" name="email_notifications_encryption" value="1" <?php echo $checked1; ?>>
									<label class="form-check-label" for="email_notifications_encryption_2">
										TLS
									</label>
			            		</div>
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="email_notifications_username" class="col-sm-2 col-form-label">Username:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="email_notifications_username" name="email_notifications_username" value="<?php echo $username; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_password" class="col-sm-2 col-form-label">Password:</label>
		                    <div class="col-sm-10">
		                        <input type="password" class="form-control" id="email_notifications_password" name="email_notifications_password" value="<?php echo $password; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="email_notifications_from" class="col-sm-2 col-form-label">From (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_notifications_from" name="email_notifications_from" value="<?php echo $from; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_to" class="col-sm-2 col-form-label">To (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_notifications_to" name="email_notifications_to" value="<?php echo $to; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_cc" class="col-sm-2 col-form-label">CC (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_notifications_cc" name="email_notifications_cc" value="<?php echo $cc; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="email_notifications_enable" name="email_notifications_enable" <?php echo $checked3; ?>>
		                            <label class="form-check-label" for="email_notifications_enable">
		                                Enable System Notifications
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="email_notifications_send_test" name="email_notifications_send_test" <?php echo $checked4; ?>>
		                            <label class="form-check-label" for="email_notifications_send_test">
		                                Send Test Email (on save)
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		                
		            </form>
		        </div>
	        
	    	</div>
	    	<!-- end form -->
        
        </div>
        
    </div>

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>