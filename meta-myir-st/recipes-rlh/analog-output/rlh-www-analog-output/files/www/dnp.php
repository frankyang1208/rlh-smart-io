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
$sql = "SELECT * FROM dnp;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_dnp_v3 = $row['link'];
$dnp_port = $row['dnp_port'];
$source = $row['src_addr'];
$destination = $row['dst_addr'];
$enable_send = $row['unsolicited'];
$enable_sync_time = $row['synctime'];
$timout = $row['timeout'];
$crypto = $row['crypto'];
$connection = $row['connection'];

if ($enable_dnp_v3 == 1) {
    $enable_dnp_v3_message = 'DNPv3 is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_dnp_v3_message = 'DNPv3 is not enabled';
    $checked1 = '';
}

if ($crypto == 1) {
    $crypto_message = 'DNPv3 Encryption is enabled';
    $chosen16 = ''; 
    $chosen17 = 'selected="selected"';     
}
else {
    $crypto_message = 'DNPv3 Encryption is disabled';
    $chosen16 = 'selected="selected"'; 
    $chosen17 = '';    
}

if ($enable_send == 1) {
    $enable_send_message = 'Send Unsolicited Messages is enabled';
    $chosen7 = 'selected="selected"';
    $chosen8 = '';
}
else {
    $enable_send_message = 'Send Unsolicited Messages is disabled';
    $chosen7 = '';
    $chosen8 = 'selected="selected"';
}

if ($enable_sync_time == 1) {
    $enable_sync_time_message = 'Time Synchronization with the master station is enabled';
    $chosen14 = 'selected="selected"';
    $chosen15 = '';
}
else {
    $enable_sync_time_message = 'Time Synchronization with the master station is disabled';
    $chosen14 = '';
    $chosen15 = 'selected="selected"';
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
            <h2 class="mb-4">DNPv3/TCP Outstation</h2>
            <!---
            <div id="connect_status" class="success_message" style="display: none;">
                <?php 
                     if ($connection==1) echo "Master is connected.";
                     else echo "Master is disconnected.";
                ?>
            </div>
            -->
            <div id="error_message_dnp" class="error_message">
                <p>
                    <?php 
                        $error_message_dnp = $_SESSION['error_message_dnp'];
                        echo $error_message_dnp;
                        unset($_SESSION['error_message_dnp']);
                    ?>
                </p>
            </div>
            <div id="success_message_dnp" class="success_message">
                <p>
                    <?php 
                        $success_message_dnp = $_SESSION['success_message_dnp'];
                        echo $success_message_dnp;
                        unset($_SESSION['success_message_dnp']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
            <div class="card mb-4">            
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
                    
                    <div class="form-group row">
		                <label for="dnp_encryption" class="col-sm-2 col-form-label"> Encryption:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="dnp_encryption" name="dnp_encryption">
                                    <option id="dnp_encryption_0" value="0" <?php echo $chosen16; ?>>None</option>
                                    <option id="dnp_encryption_1" value="1" <?php echo $chosen17; ?>>TLS</option>
                            </select>
                        </div>
		            </div>
		            
		            <hr>
                    
                    <div class="form-group row"> <!-- title row -->
			            <div class="col-sm-12">
				            <h5 class="bold">Data Link Layer Addressing</h5>
			            </div>
		            </div>
		            
		            <div class="form-group row">
		                <label for="dnp_source" class="col-sm-2 col-form-label">Local:</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_source" name="dnp_source" value="<?php echo $source; ?>" min="0" max="65535">
		                </div>
		            </div>
		            
		            <div class="form-group row">
		                <label for="dnp_destination" class="col-sm-2 col-form-label">Remote:</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_destination" name="dnp_destination" value="<?php echo $destination; ?>" min="0" max="65535">
		                </div>
		            </div>
		            
		            <hr>
                    
		            <div class="form-group row">
		                <label for="dnp_timeout" class="col-sm-2 col-form-label">Response Timeout (ms):</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_timeout" name="dnp_timeout" value="<?php echo $timout; ?>" min="0" max="65535">
		                </div>
		            </div>
                    
                    <hr>
                    
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Features Covered:</label>
                        <div class="col-sm-10">
                            <div class="pl-3">
                                <!-- Analog Output Status -->
                                <div class="mb-2">
                                    <strong>Analog Output Status:</strong>
                                    <div class="ml-3 mt-1">
                                        <div>Group 40, Variation 1</div>
                                        <div>Group 42, Variation 1</div>
                                    </div>
                                </div>
                    
                                <!-- Analog Output Commands -->
                                <div class="mb-2">
                                    <strong>Analog Output Commands:</strong>
                                    <div class="ml-3 mt-1">
                                        <div>Group 41, Variation 1 – 32-bit Integer</div>
                                        <div>Group 41, Variation 2 – 16-bit Integer</div>
                                        <div>Group 41, Variation 3 – 32-bit Float</div>
                                        <div>Group 41, Variation 4 – 64-bit Double</div>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </div>

                    
                    <div class="card-footer bg-white">
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                    </div>
		        </form>
                <!-- end form -->
		    </div>
        </div>
    </div>

<script>
    // Get references to all radio buttons and the select element
    const dnpEnable         = document.getElementById('dnp_enable');
    const dnpPort           = document.getElementById('dnp_port');
    const dnpEncryption     = document.getElementById('dnp_encryption');
    const dnpSource         = document.getElementById('dnp_source');
    const dnpDestination    = document.getElementById('dnp_destination');
    const dnpTimeout        = document.getElementById('dnp_timeout');
    //var   connection     = document.getElementById('connect_status');
   
    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        dnpPort.disabled = !dnpEnable.checked;
        dnpEncryption.disabled = !dnpEnable.checked; 
        dnpSource.disabled = !dnpEnable.checked;     
        dnpDestination.disabled = !dnpEnable.checked;
        dnpTimeout.disabled = !dnpEnable.checked; 
        dnpobjectclass.disabled = !dnpEnable.checked;
        
        //if (dnpEnable.checked)        
        //    connection.style.display = "block";         
        //else 
        //    connection.style.display = "none";
    }

    // Add event listeners to all radio buttons
    dnpEnable.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>  
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
