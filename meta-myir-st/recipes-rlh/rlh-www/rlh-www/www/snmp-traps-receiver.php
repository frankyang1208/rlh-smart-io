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
$sql = "SELECT * FROM trap_alarm;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable            = $row['enable'];
$port              = $row['port'];
$version           = $row['version'];

$source_ip         = $row['source_ip'];
$community         = $row['community'];
$source_ip_v3      = $row['source_ip_v3'];
    
$username          = $row['username'];  
$security_level    = $row['security_level']; 
$auth              = $row['auth']; 
$auth_psw          = $row['auth_psw'];
$priv              = $row['priv'];
$priv_psw          = $row['priv_psw'];

$checked1 = ($enable == 1) ? 'checked="checked"' : '';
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

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>SNMP Traps Receiver</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP Traps Receiver</h2>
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
                       <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_traps_enable" name="snmp_traps_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label" >
		                                Enable Trap Receiver
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div id="enable_trap" style="display: none;">
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Port:</label>
		                        <div class="col-sm-10">
		                            <input type="number" class="form-control" id="snmp_trap_port" name="snmp_traps_port" value="<?php echo $port; ?>" min="0" max="65535" readonly>
		                        </div>
		                    </div>
                            <hr>
                            
                            <div class="form-group row mb-0">
		                        <label class="col-sm-2 col-form-label">Trap Version:</label>
                                    <div class="col-sm-10">
		                            <select class="form-control default_select" id="snmp_traps_version" name="snmp_traps_version">
		                                <option id="snmp_traps_v1" value="0" <?php echo $chosen8; ?>>SNMPv1</option>
		                                <option id="snmp_traps_v2" value="1" <?php echo $chosen9; ?>>SNMPv2</option>
		                                <option id="snmp_traps_v3" value="2" <?php echo $chosen10;?>>SNMPv3</option>
		                            </select>
                                    </div>
		                    </div>
                            <br>
                        </div>
                        
                        <div id="snmpv12_trap"  style="display: none;"> 
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Source IP:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="source_ip" name="source_ip" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip; ?>">
		                        </div>
		                    </div>
                            
		                    <div class="form-group row">
		                        <label for="snmp_traps_community" class="col-sm-2 col-form-label">Community:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="community" name="community" placeholder="Enter community string (optional)" value="<?php echo $community; ?>">
		                        </div>
		                    </div>
                        </div>
                        
                        <div id="snmpv3_trap"  style="display: none;">
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Source IP:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="source_ip_v3" name="source_ip_v3" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_v3; ?>">
		                        </div>
		                    </div>
                            
			                <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">USM User:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="snmp_traps_usm_users" name="snmp_traps_usm_users" maxlength="50" value="<?php echo $username; ?>">
		                        </div>
		                    </div>
                            
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Security Level:</label>
		                        <select class="form-control default_select" id="snmp_traps_security_level" name="snmp_traps_security_level">
		                            <option id="snmp_traps_security_level1" value="0" <?php echo $chosen5; ?>>No Auth, No Priv</option>
		                            <option id="snmp_traps_security_level2" value="1" <?php echo $chosen6; ?>>Auth, No Priv</option>
		                            <option id="snmp_traps_security_level3" value="2" <?php echo $chosen7; ?>>Auth, Priv</option>
		                        </select>
		                    </div>
		                    
		                    <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Auth Algorithm:</label>
		                        <select class="form-control default_select" id="snmp_traps_auth_algorithm" name="snmp_traps_auth_algorithm">
		                            <option id="snmp_traps_auth_algorithm1" value="0" <?php echo $chosen1; ?>>MD5</option>
		                            <option id="snmp_traps_auth_algorithm2" value="1" <?php echo $chosen2; ?>>SHA</option>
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
		                            <option id="snmp_traps_privacy_algorithm1" value="0" <?php echo $chosen3; ?>>DES</option>
		                            <option id="snmp_traps_privacy_algorithm1" value="1" <?php echo $chosen4; ?>>AES</option>
		                        </select>
		                    </div>
		                    
		                    <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Privacy Password:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="snmp_traps_privacy_password" name="snmp_traps_privacy_password" maxlength="249" value="<?php echo $priv_psw; ?>">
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

<script>
    function toggleEnableVisibility() {
        const isChecked = document.getElementById('snmp_traps_enable').checked;
        var snmpenable = document.getElementById("enable_trap");
        var snmpv12 = document.getElementById("snmpv12_trap");
        var snmpv3 = document.getElementById("snmpv3_trap");
        var snmpversion = document.getElementById("snmp_traps_version").value;
        
        snmpv12.style.display = "none";
        snmpv3.style.display = "none";
        
        if (isChecked) {
            snmpenable.style.display = "block"; 
            if (snmpversion == "0" || snmpversion == "1") {
                 // Show the div if "Enable" is selected
                 snmpv12.style.display = "block";
                 snmpv3.style.display = "none";
             } else {
                 // Hide the div if "Disable" is selected
                 snmpv12.style.display = "none";
                 snmpv3.style.display = "block";
                 toggleSnmpv3();
             }            
        }
        else {
            snmpenable.style.display = "none";     
        }
    }
    
    document.getElementById('snmp_traps_enable').addEventListener('change', toggleEnableVisibility);
    document.getElementById('snmp_traps_version').addEventListener('change', toggleEnableVisibility);
    document.getElementById('snmp_traps_security_level').addEventListener('change', toggleSnmpv3);
    
    window.onload = function() {
        toggleEnableVisibility();
        toggleSnmpv2();
        toggleSnmpv3();
    };
    
    function toggleSnmpv3() {
        const sourceipv3 = document.getElementById('source_ip_v3');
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
</script>
    
<?php $con->close(); ?>    
<?php require '_assets/includes/foot-include.php'; ?>