<<?php 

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
$sql = "SELECT * FROM trap_alarm;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_snmpv2     = $row['enable_v2'];
$enable_snmpv3     = $row['enable_v3'];
$port              = $row['port'];
$tcp_udp           = $row['tcp_udp'];

$community         = $row['community'];
    
$username          = $row['username'];  
$security_level    = $row['security_level']; 
$auth              = $row['auth']; 
$auth_psw          = $row['auth_psw'];
$priv              = $row['priv'];
$priv_psw          = $row['priv_psw'];

// get current values for page
$sql1 = "SELECT engineid FROM trap;";
$results1 = mysqli_query($con, $sql1);
$row1 = mysqli_fetch_assoc($results1);
$engine_id         = $row1['engineid'];

$checked1 = ($enable_snmpv2 == 1) ? 'checked="checked"' : '';
$checked2 = ($enable_snmpv3 == 1) ? 'checked="checked"' : '';

$chosen1 = ($auth == 0) ? 'selected="selected"' : '';
$chosen2 = ($auth == 0) ? '' : 'selected="selected"';

$chosen3 = ($priv == 0) ? 'selected="selected"' : '';
$chosen4 = ($priv == 0) ? '' : 'selected="selected"';

$chosen5 = ($security_level == 0) ? 'selected="selected"' : '';
$chosen6 = ($security_level == 1) ? 'selected="selected"' : '';
$chosen7 = ($security_level == 2) ? 'selected="selected"' : '';

$chosen8  = ($version == 0) ? 'selected="selected"' : '';
$chosen9  = ($version == 1) ? 'selected="selected"' : '';
$chosen10 = ($version == 2) ? 'selected="selected"' : '';

$chosen11 = ($tcp_udp == 0) ? 'selected="selected"' : '';
$chosen12 = ($tcp_udp == 1) ? 'selected="selected"' : '';
?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>SNMP Traps Receiver</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP Traps Receiver
                <!-- Help link to manual -->
                <a href="manual.php?page=snmp.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            <div class="success_message">
                <p>
                    <?php 
                        if (isset($_SESSION['success_message_snmp_traps'])) {
                            echo $_SESSION['success_message_snmp_traps'];
                            unset($_SESSION['success_message_snmp_traps']); // Optional: Clear the message after displaying
                        }
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
                    
		            <form action="_assets/admin/admin-snmp-traps-receiver.php"  method="post">
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">UDP/TCP:</label>
                            <div class="col-sm-10">
		                    <select class="form-control default_select" id="snmp_traps_udp_tcp" name="snmp_traps_udp_tcp">
		                        <option value="0" <?php echo $chosen11; ?>>UDP</option>
		                        <option value="1" <?php echo $chosen12; ?>>TCP</option>
		                    </select>
                            </div>
		                </div>
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_trap_port" name="snmp_traps_port" value="<?php echo $port; ?>" min="0" max="65535"y>
		                    </div>
		                </div>
                        <hr>
                        <div class="form-group row">
                           <div class="col-sm-2"></div>
		                   <div class="col-sm-10">
                               <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v2c" name="snmp_enable_v2c" <?php echo $checked1; ?>>
		                            <label class="form-check-label" >
		                                Enable SNMPv1/SNMPv2c
		                            </label>
                               </div>
                           </div>                            
		                </div>
                        
                        <div id="enable_snmpv2" style="display: none;">
                        
		                <div class="form-group row">
		                    <label for="snmp_traps_community" class="col-sm-2 col-form-label">Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="community" name="community" placeholder="Enter community string (optional)" value="<?php echo $community; ?>">
		                    </div>
		                </div>
                        </div>  <!-- end of "enable_snmpv2" -->
                        
                        <hr>
                        <div class="form-group row">
                           <div class="col-sm-2"></div>
		                   <div class="col-sm-10">
                               <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v3" name="snmp_enable_v3" <?php echo $checked2; ?>>
		                            <label class="form-check-label" >
		                                Enable SNMPv3
		                            </label>
                               </div>
                           </div>                            
		                </div>
                        
                        
                        <div id="enable_snmpv3" style="display: none;">
			            <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">USM User:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_usm_users" name="snmp_traps_usm_users" maxlength="50" value="<?php echo $username; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Security Level:</label>
		                    <select class="form-control default_select" id="snmp_traps_security_level" name="snmp_traps_security_level">
		                        <option value="0" <?php echo $chosen5; ?>>No Auth, No Priv</option>
		                        <option value="1" <?php echo $chosen6; ?>>Auth, No Priv</option>
		                        <option value="2" <?php echo $chosen7; ?>>Auth, Priv</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Auth Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_traps_auth_algorithm" name="snmp_traps_auth_algorithm">
		                        <option value="0" <?php echo $chosen1; ?>>MD5</option>
		                        <option value="1" <?php echo $chosen2; ?>>SHA</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Auth Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_auth_password" name="snmp_traps_auth_password" maxlength="249" value="<?php echo $auth_psw; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Privacy Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_traps_privacy_algorithm" name="snmp_traps_privacy_algorithm">
		                        <option value="0" <?php echo $chosen3; ?>>DES</option>
		                        <option value="1" <?php echo $chosen4; ?>>AES</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Privacy Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_privacy_password" name="snmp_traps_privacy_password" maxlength="249" value="<?php echo $priv_psw; ?>">
		                    </div>
                        </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Engine ID:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_engineid" name="snmp_traps_engineid" maxlength="20" value="<?php echo $engine_id; ?>">
		                    </div>
                        </div>
                        </div> <!-- end of "enable_snmpv3" -->
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		                
		            </form>
		        </div>
	        
	    	</div>
	    	<!-- end form -->
        
        </div>
        
    </div>

<script>
    function toggleEnableVisibility() {
        var snmpv12 = document.getElementById("enable_snmpv2");
        var snmpv3 = document.getElementById("enable_snmpv3");
        
        if (document.getElementById('snmp_enable_v2c').checked) {
            snmpv12.style.display = "block";
        } else {
            snmpv12.style.display = "none";
        }

        if (document.getElementById('snmp_enable_v3').checked) {
            snmpv3.style.display = "block";
        } else {
            snmpv3.style.display = "none";
        }
    }

    function toggleSnmpv3() {
        const securityLevelSelect = document.getElementById('snmp_traps_security_level');
        const authalgorithmInput = document.getElementById('snmp_traps_auth_algorithm');
        const authpasswordInput = document.getElementById('snmp_traps_auth_password');
        const privacyalgorithmInput = document.getElementById('snmp_traps_privacy_algorithm');
        const privacypasswordInput = document.getElementById('snmp_traps_privacy_password');

        // Adjust based on security level
        if (securityLevelSelect.value == "0") {
            authalgorithmInput.disabled = true;
            authpasswordInput.disabled = true;
            privacyalgorithmInput.disabled = true;
            privacypasswordInput.disabled = true;
        } else if (securityLevelSelect.value == "1") {
            authalgorithmInput.disabled = false;
            authpasswordInput.disabled = false;
            privacyalgorithmInput.disabled = true;
            privacypasswordInput.disabled = true;
        } else if (securityLevelSelect.value == "2") {
            authalgorithmInput.disabled = false;
            authpasswordInput.disabled = false;
            privacyalgorithmInput.disabled = false;
            privacypasswordInput.disabled = false;
        }
    }

    document.getElementById('snmp_enable_v2c').addEventListener('change', toggleEnableVisibility);
    document.getElementById('snmp_enable_v3').addEventListener('change', toggleEnableVisibility);
    document.getElementById('snmp_traps_security_level').addEventListener('change', toggleSnmpv3);
    
    window.onload = function() {
        toggleEnableVisibility();
        toggleSnmpv3();
    };

</script>
    
<?php $con->close(); ?>    
<?php require '_assets/includes/foot-include.php'; ?>