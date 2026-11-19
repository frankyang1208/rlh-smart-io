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
$sql = "SELECT * FROM snmp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_snmp_v1v2 = $row['snmpv2'];
$snmp_port = $row['snmp_port'];
$read_community1 = $row['rocom1'];
$read_community2 = $row['rocom2'];
$write_community1 = $row['wrcom1'];
$write_community2 = $row['wrcom2'];
$enable_snmp_v3 = $row['snmpv3'];
$user_name = $row['usm'];
$acl = $row['acl'];
//$context_name = $row['context'];
$context_name = "<empty>";
$auth_algorithm = $row['auth'];
$auth_password = $row['auth_pass'];
$privacy_algorithm = $row['privacy'];
$privacy_password = $row['pri_pass'];
$security_level = $row['sec_lev'];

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

if ($auth_algorithm == 0) {
    $chosen1 = 'selected="selected"';
    $chosen2 = '';
}
else {
    $chosen1 = '';
    $chosen2 = 'selected="selected"';
}

if ($privacy_algorithm == 0) {
    $chosen3 = 'selected="selected"';
    $chosen4 = '';
}
else {
    $chosen3 = '';
    $chosen4 = 'selected="selected"';
}

if ($security_level == 0) {
    $chosen5 = 'selected="selected"';
    $chosen6 = '';
    $chosen7 = '';
}
else if ($security_level == 1) {
    $chosen5 = '';
    $chosen6 = 'selected="selected"';
    $chosen7 = '';
}
else {
	$chosen5 = '';
    $chosen6 = '';
    $chosen7 = 'selected="selected"';
}

if ($acl == 0) {
    $chosen8 = 'selected="selected"';
    $chosen9 = '';
}
else {
    $chosen8 = '';
    $chosen9 = 'selected="selected"';
}
?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>SNMP</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP</h2>
            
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
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v1v2_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v3_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-snmp.php"  method="post">
                        <div class="form-group row">
		                    <label for="snmp_port" class="col-sm-2 col-form-label">SNMP Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_port" name="snmp_port"  value="<?php echo $snmp_port; ?>" min="0" max="65535">
		                    </div>
		                </div>
                        <hr>
                    
			            
			            <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v1v2c" name="snmp_enable_v1v2c" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="snmp_enable_v1v2c">
		                                Enable SNMPv1/v2c
		                            </label>
		                        </div>
		                    </div>
		                </div>
			            
			            
		                
		                <div class="form-group row">
		                    <label for="snmp_read_community1" class="col-sm-2 col-form-label">Read Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_read_community1" name="snmp_read_community1" value="<?php echo $read_community1; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_read_community2" class="col-sm-2 col-form-label">Read Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_read_community2" name="snmp_read_community2" value="<?php echo $read_community2; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="snmp_write_community1" class="col-sm-2 col-form-label">Write Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_write_community1" name="snmp_write_community1" value="<?php echo $write_community1; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_write_community2" class="col-sm-2 col-form-label">Write Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_write_community2" name="snmp_write_community2" value="<?php echo $write_community2; ?>">
		                    </div>
		                </div>
		                
		                <hr>
		                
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
			            
			            <div class="form-group row">
		                    <label for="snmp_user_name" class="col-sm-2 col-form-label">USM User:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_user_name" name="snmp_user_name" value="<?php echo $user_name; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_user_acl" class="col-sm-2 col-form-label">User ACL:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="snmp_user_acl" name="snmp_user_acl">
                                    <option id="snmp_user_acl1" value="0" <?php echo $chosen8; ?>>Read</option>
                                    <option id="snmp_user_acl2" value="1" <?php echo $chosen9; ?>>Read & Write</option>
                                </select>
                            </div>
		                </div>
                    
		                <div class="form-group row">
		                    <label for="snmp_auth_algorithm" class="col-sm-2 col-form-label">Auth Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_auth_algorithm" name="snmp_auth_algorithm">
		                        <option id="snmp_auth_algorithm1" value="0" <?php echo $chosen1; ?>>MD5</option>
		                        <option id="snmp_auth_algorithm2" value="1" <?php echo $chosen2; ?>>SHA</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_auth_password" class="col-sm-2 col-form-label">Auth Password:</label>
		                    <div class="col-sm-10">
		                        <input type="password" class="form-control" id="snmp_auth_password" name="snmp_auth_password" value="<?php echo $auth_password; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="snmp_privacy_algorithm" class="col-sm-2 col-form-label">Privacy Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_privacy_algorithm" name="snmp_privacy_algorithm">
		                        <option value="0" <?php echo $chosen3; ?>>DES</option>
		                        <option value="1" <?php echo $chosen4; ?>>AES</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_privacy_password" class="col-sm-2 col-form-label">Privacy Password:</label>
		                    <div class="col-sm-10">
		                        <input type="password" class="form-control" id="snmp_privacy_password" name="snmp_privacy_password" value="<?php echo $privacy_password; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_security_level" class="col-sm-2 col-form-label">Security Level:</label>
		                    <div class="col-sm-10">
		                    <select class="form-control default_select" id="snmp_security_level" name="snmp_security_level">
		                        <option id="snmp_security_level1" value="0" <?php echo $chosen5; ?>>No Auth, No Priv</option>
		                        <option id="snmp_security_level2" value="1" <?php echo $chosen6; ?>>Auth, No Priv</option>
		                        <option id="snmp_security_level3" value="2" <?php echo $chosen7; ?>>Auth, Priv</option>
		                    </select>
		                    </div>
		                </div>
                        
                           
                        <div class="form-group row">
		                    <label for="snmp_context_name" class="col-sm-2 col-form-label">Context Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_context_name" name="snmp_context_name" value="<?php echo $context_name; ?>" disabled>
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