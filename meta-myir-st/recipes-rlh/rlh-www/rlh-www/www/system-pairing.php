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
$sql = "SELECT * FROM pair_i FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$link = $row['link'];
$type = $row['type']; // this is the radio
$pairip = $row['pairip'];
$port = $row['port'];
$crypto = $row['crypto'];
$alarm = $row['alarm'];
$connection = $row['connection'];

if ($link == 1) {
    $message_1 = 'System Pairing is enabled';
    $checked1 = 'checked="checked"';
    $checked5 = '';
}
else {
    $message_1 = 'System Pairing is not enabled';
    $checked1 = '';
    $checked5 = 'disabled="disabled"';
}

if ($type == 1) { // they chose the second option last time
    if ($link == 1) {
        $message_1 = $message_1 . ' (pair with many)';
    }
    $checked2 = '';
    $checked2a = 'checked="checked"';
}
else { // they chose the first option last time
    if ($link == 1) {
        $message_1 = $message_1 . ' (pair with one)';
    }
    $checked2 = 'checked="checked"';
    $checked2a = '';
}

if ($crypto == 1) {
    $message_2 = 'TLS Encryption is enabled';
    $checked3 = 'checked="checked"';
}
else {
    $message_2 = 'TLS Encryption is not enabled';
    $checked3 = '';
}

if ($alarm == 1) {
    $message_3 = 'System Alarm and Notifications are enabled';
    $checked4 = 'checked="checked"';
}
else {
    $message_3 = 'System Alarm and Notifications are not enabled';
    $checked4 = '';
}

if ($connection == 0) {
	 $message_4 = 'Link Status: <font color=red>Not connected</font>';
}
else {
	 $message_4 = 'Link Status: <font color=green>Connected</font>';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>System Pairing</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">System Pairing</h2>
            
            <div id="error_message_input_1" class="error_message">
                <p>
                    <?php 
                        $error_message_system_pairing = $_SESSION['error_message_system_pairing'];
                        echo $error_message_system_pairing;
                    ?>
                </p>
            </div>
            <div id="success_message_system_pairing" class="success_message">
                <p>
                    <?php 
                        $success_message_system_pairing = $_SESSION['success_message_system_pairing'];
                        echo $success_message_system_pairing;
                        unset($_SESSION['success_message_system_pairing']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <!--<div class="card-header bg-white font-weight-bold">
		            Configuration
		        </div>-->
		        
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_1; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_2; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_3; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_4; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-system-pairing.php"  method="post">
		                
                        <div class="form-group row mb-0">
		                    <div class="col-sm-12">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="system_pairing_enable_system_pairing" name="system_pairing_enable_system_pairing" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="system_pairing_enable_system_pairing">
		                                Enable System Pairing
		                            </label>
		                        </div>
		                    </div>
		                </div>
		               
                        <div class="form-group row mb-0">
		                        <div class="col-sm-1"></div>
		                        <div class="col-sm-11">
		                            <div class="form-check">
									                  <input id="system_pairing_radio1" class="form-check-input" type="radio" name="system_pairing_radio" value="0" <?php echo $checked2; ?>>
									                  <label class="form-check-label" for="system_pairing_radio1">
			                                      Pair with One Remote Relay Output Unit (Client)
									                  </label>
			            		    </div>
		                        </div>
		                </div>
                        
                        <div class="form-group row">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
                                <label for="system_pairing_remote_ip" class="col-form-label">Remote IP:</label>
		                        <input type="text" class="form-control" id="system_pairing_remote_ip" name="system_pairing_remote_ip" value="<?php echo $pairip; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
                                <label for="system_pairing_remote_port" class="col-form-label">Remote Port:</label>
		                        <input type="text" class="form-control" id="system_pairing_remote_port" name="system_pairing_remote_port" value="<?php echo $port; ?>">
		                    </div>
		                </div>
                        
		                    
		                <div class="form-group row mb-0">
		                        <div class="col-sm-1"></div>
		                        <div class="col-sm-11">
		                            <div class="form-check">
									                <input id="system_pairing_radio2" class="form-check-input" type="radio" name="system_pairing_radio" value="1" <?php echo $checked2a; ?>>
									                <label class="form-check-label" for="system_pairing_radio2">
			                                    Pair with Many Remote Relay Output Units (Server)
									                </label>
			            		    </div>
		                        </div>
		                </div>
		                
		                <div class="form-group row mb-0">
                            <div class="col-sm-1"></div>
		                        <div class="col-sm-11">
		                            <div class="form-check">
		                                <input class="form-check-input" type="checkbox" id="system_pairing_enable_tls" name="system_pairing_enable_tls" <?php echo $checked3; ?>>
		                                <label class="form-check-label" for="system_pairing_enable_tls">
		                                    Enable TLS Encryption
		                                </label>
                                        <h6>
                                        <div class="alert alert-warning alert-dismissible">
                    	                    Using previously saved certificates or upload new ones if needed.
                                        </div>
                                        </h6>
		                            </div>
		                        </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                        <div class="col-sm-12">
		                            <div class="form-check">
		                                <input class="form-check-input" type="checkbox" id="system_pairing_activate_system_alarm" name="system_pairing_activate_system_alarm" <?php echo $checked4; ?> <?php echo $checked5; ?>>
		                                <label class="form-check-label" for="system_pairing_activate_system_alarm">
		                                    Activate System Alarm  &amp; Send Notification on Link Failure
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