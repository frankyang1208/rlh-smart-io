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


// get current values for page and CURRENT STATUS
$sql = "SELECT * FROM snmp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$snmp_port = $row['snmp_port'];
$enable_snmp_v1v2 = $row['snmpv2'];
$enable_snmp_v3 = $row['snmpv3'];


if ($enable_snmp_v1v2 == 1) {
    $enable_snmp_v1v2_message = 'SNMPv1/v2c is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_snmp_v1v2_message = 'SNMPv1/v2c is not enabled';
    $checked1 = '';
}

if ($enable_snmp_v3 == 1) {
    $enable_snmp_v3_message = 'SNMPv3 is enabled';
    $checked2 = 'checked="checked"';
}
else {
    $enable_snmp_v3_message = 'SNMPv3 is not enabled';
    $checked2 = '';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMP Port</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">SNMP Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=snmp.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_snmp" class="error_message">
                <p>
                    <?php 
                        $error_message_snmp = $_SESSION['error_message_snmp'];
                        echo $error_message_snmp;
                    ?>
                </p>
            </div>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php 
                        $success_message_snmp = $_SESSION['success_message_snmp'];
                        echo $success_message_snmp;
                        unset($_SESSION['success_message_snmp']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <!--<div class="card-header bg-white font-weight-bold">
		            SNMP Configuration
		        </div> -->
		        
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v1v2_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v3_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-snmp-port.php"  method="post">
                        <div class="form-group row">
		                    <label for="snmp_port" class="col-sm-2 col-form-label">SNMP Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_port" name="snmp_port"  value="<?php echo $snmp_port; ?>" min="0" max="65535" required>
		                    </div>
		                </div>
                        <hr>
                    
			            
			            <div class="form-group row mb-0">
		                    <!--<div class="col-sm-2">Enable/Disable:</div>-->
		                    <label for="form-check" class="col-sm-2 col-form-label">Enable/Disable:</label>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v1v2c" name="snmp_enable_v1v2c" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="snmp_enable_v1v2c">
		                                Enable SNMPv1/v2c
		                            </label>
		                        </div>
		                    </div>
		                </div>
			            
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v3" name="snmp_enable_v3" <?php echo $checked2; ?>>
		                            <label class="form-check-label" for="snmp_enable_v3">
		                                Enable SNMPv3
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