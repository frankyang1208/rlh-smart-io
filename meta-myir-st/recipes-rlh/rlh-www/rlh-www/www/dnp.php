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
$sql = "SELECT * FROM dnp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_dnp_v3 = $row['link'];
$dnp_port = $row['dnp_port'];
$source = $row['src_addr'];
$destination = $row['dst_addr'];
$enable_di = $row['di'];
$enable_send = $row['unsolicited'];
$enable_sync = $row['synctime'];
$timout = $row['timeout'];

if ($enable_dnp_v3 == 1) {
    $enable_dnp_v3_message = 'DNPv3 is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_dnp_v3_message = 'DNPv3 is not enabled';
    $checked1 = '';
}

if ($enable_di == 1) {
    $enable_di_message = 'DI in Object Class 60 is enabled';
    $checked2 = 'checked="checked"';
}
else {
    $enable_di_message = 'DI in Object Class 60 is not enabled';
    $checked2 = '';
}

if ($enable_send == 1) {
    $enable_send_message = 'Send Unsolicited Messages is enabled';
    $checked3 = 'checked="checked"';
}
else {
    $enable_send_message = 'Send Unsolicited Messages is not enabled';
    $checked3 = '';
}

if ($enable_sync == 1) {
    $enable_sync_message = 'Sync Time with Master Station is enabled';
    $checked4 = 'checked="checked"';
}
else {
    $enable_sync_message = 'Sync Time with Master Station is not enabled';
    $checked4 = '';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>DNP</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">DNPv3 TCP</h2>
            
            <div id="error_message_dnp" class="error_message">
                <p>
                    <?php 
                        $error_message_dnp = $_SESSION['error_message_dnp'];
                        echo $error_message_dnp;
                    ?>
                </p>
            </div>
            <div id="success_message_dnp" class="success_message">
                <p>
                    <?php 
                        $success_message_dnp = $_SESSION['success_message_dnp'];
                        echo $success_message_dnp;
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            DNP Configuration
		        </div>
		        
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_dnp_v3_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_di_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_send_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_sync_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-dnp.php"  method="post">
			            
			            <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="dnp_enable" name="dnp_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="dnp_enable">
		                                Enable DNPv3
		                            </label>
		                        </div>
		                    </div>
		                </div>
			            
			            <div class="form-group row">
		                    <label for="dnp_port" class="col-sm-2 col-form-label">DNP Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="dnp_port" name="dnp_port"  value="<?php echo $dnp_port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <hr>
                        
                        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Data Link Layer Addressing</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="dnp_source" class="col-sm-2 col-form-label">Source:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="dnp_source" name="dnp_source" value="<?php echo $source; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="dnp_destination" class="col-sm-2 col-form-label">Destination:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="dnp_destination" name="dnp_destination" value="<?php echo $destination; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <hr>
                        
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="dnp_object_class" name="dnp_object_class" <?php echo $checked2; ?>>
		                            <label class="form-check-label" for="dnp_object_class">
		                                DI in Object Class 60
		                            </label>
		                        </div>
		                    </div>
                            
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="dnp_unsolicited_messages" name="dnp_unsolicited_messages" <?php echo $checked3; ?>>
		                            <label class="form-check-label" for="dnp_unsolicited_messages">
		                                Send Unsolicited Messages
		                            </label>
		                        </div>
		                    </div>
                            
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="dnp_sync_time" name="dnp_sync_time" <?php echo $checked4; ?>>
		                            <label class="form-check-label" for="dnp_sync_time">
		                                Sync Time with Master Station
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="dnp_host_server_2_community" class="col-sm-2 col-form-label">Timeout (ms):</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="dnp_timeout" name="dnp_timeout" value="<?php echo $timout; ?>" min="0" max="65535">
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
