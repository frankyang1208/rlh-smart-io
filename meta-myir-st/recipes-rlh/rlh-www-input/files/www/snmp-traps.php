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
$sql = "SELECT * FROM trap;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$host_server1_address = $row['server1'];
$host_server1_port = $row['port1'];
$host_server2_address = $row['server2'];
$host_server2_port = $row['port2'];

$enable_snmp_v2 = $row['snmpv2'];
$snmp_traps_community_1 = $row['comm1'];
$snmp_traps_community_2 = $row['comm2'];
    
$enable_snmp_v3 = $row['snmpv3'];  
$trapv3server = $row['trapv3server']; 
$trapv3port = $row['trapv3port']; 
$usm_user = $row['usm'];
$auth_algorithm = $row['auth'];
$auth_password = $row['auth_pass'];
$privacy_algorithm = $row['privacy'];
$privacy_password = $row['pri_pass'];
$security_level = $row['sec_lev'];
$engineid = $row['engineid'];


if ($enable_snmp_v2 == 1) {
    $enable_snmp_v2_message = 'Trap SNMPv2c is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_snmp_v2_message = 'Trap SNMPv2c is not enabled';
    $checked1 = '';
}

if ($enable_snmp_v3 == 1) {
    $enable_snmp_v3_message = 'Trap SNMPv3 is enabled';
    $checked2 = 'checked="checked"';
}
else {
    $enable_snmp_v3_message = 'Trap SNMPv3 is not enabled';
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

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>SNMP Traps</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP Traps Configuration</h2>
            
            <div class="error_message">
                <p>
                    <?php 
                        if (isset($_SESSION['error_message_snmp_traps'])) {
                            echo $_SESSION['error_message_snmp_traps'];
                            unset($_SESSION['error_message_snmp_traps']); // Optional: Clear the message after displaying
                        }
                    ?>
                </p>
            </div>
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
		            <form action="_assets/admin/admin-snmp-traps.php"  method="post">
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v1v2c" name="snmp_enable_v1v2c" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="snmp_enable_v1v2c">
		                                Enable SNMPv2c Trap
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Host Server 1</label>
		                    <div class="col-sm-10"> </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_traps_host_server_1_address" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_host_server_1_address" name="snmp_traps_host_server_1_address" maxlength="50" value="<?php echo $host_server1_address; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_traps_host_server_1_port" class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_traps_host_server_1_port" name="snmp_traps_host_server_1_port" value="<?php echo $host_server1_port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_traps_community_1" class="col-sm-2 col-form-label">Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_community_1" name="snmp_traps_community_1" maxlength="20" value="<?php echo $snmp_traps_community_1; ?>">
		                    </div>
		                </div>
                        <hr>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Host Server 2</label>
		                    <div class="col-sm-10"> </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_traps_host_server_2_address" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_host_server_2_address" name="snmp_traps_host_server_2_address" maxlength="50" value="<?php echo $host_server2_address; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_traps_host_server_2_port" class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_traps_host_server_2_port" name="snmp_traps_host_server_2_port" value="<?php echo $host_server2_port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_traps_community_2" class="col-sm-2 col-form-label">Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_community_2" name="snmp_traps_community_2" maxlength="20" value="<?php echo $snmp_traps_community_2; ?>">
		                    </div>
		                </div>
                </div>        
            </div>
            <div class="card mb-4"> 
                <div class="card-body">            
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="snmp_enable_v3" name="snmp_enable_v3" <?php echo $checked2; ?>>
		                            <label class="form-check-label" for="snmp_enable_v3">
		                                Enable SNMPv3 Trap
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Host Server Address:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_trapv3_host_server" name="snmp_trapv3_host_server" maxlength="50" value="<?php echo $trapv3server; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="snmp_trapv3_port" name="snmp_trapv3_port" value="<?php echo $trapv3port; ?>" min="0" max="65535">
		                    </div>
		                </div>
			            
			            <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">USM User:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_usm_users" name="snmp_traps_usm_users" maxlength="50" value="<?php echo $usm_user; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Security Level:</label>
		                    <select class="form-control default_select" id="snmp_traps_security_level" name="snmp_traps_security_level" onchange="toggleSecurityLevel()">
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
		                        <input type="text" class="form-control" id="snmp_traps_auth_password" name="snmp_traps_auth_password" maxlength="249" value="<?php echo $auth_password; ?>">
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
		                        <input type="text" class="form-control" id="snmp_traps_privacy_password" name="snmp_traps_privacy_password" maxlength="249" value="<?php echo $privacy_password; ?>">
		                    </div>
                        </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Engine ID:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_traps_engineid" name="snmp_traps_engineid" maxlength="20" value="<?php echo $engineid; ?>">
		                    </div>
                        </div>
                </div>        
            </div>            
            <div class="card mb-4">  
                <div class="card-body">            
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		            </form>    <!-- end form -->
		        </div>
	    	</div>
	    	
        </div>
        
    </div>



<script>
    //document.getElementById('snmp_traps_security_level').addEventListener('change', toggleSecurityLevel);
    document.getElementById('snmp_enable_v1v2c').addEventListener('change', toggleSnmpv2);
    document.getElementById('snmp_enable_v3').addEventListener('change', toggleSnmpv3);
    document.getElementById('snmp_traps_security_level').addEventListener('change', toggleSnmpv3);
    
    window.onload = function() {
        toggleSnmpv2();
        toggleSnmpv3();
        //toggleSecurityLevel();
    };
    
    function toggleSnmpv2() {
        const isChecked = document.getElementById('snmp_enable_v1v2c').checked;    
        document.getElementById('snmp_traps_community_1').disabled = !isChecked;
        document.getElementById('snmp_traps_community_2').disabled = !isChecked;
        document.getElementById('snmp_traps_host_server_1_address').disabled = !isChecked;
        document.getElementById('snmp_traps_host_server_1_port').disabled = !isChecked;
        document.getElementById('snmp_traps_host_server_2_address').disabled = !isChecked;
        document.getElementById('snmp_traps_host_server_2_port').disabled = !isChecked;
    }
    
    function toggleSnmpv3() {
        const isChecked = document.getElementById('snmp_enable_v3').checked;
        if (isChecked) {
            const securityLevelSelect = document.getElementById('snmp_traps_security_level').value;
            const authalgorithmInput = document.getElementById('snmp_traps_auth_algorithm');
            const authpasswordInput = document.getElementById('snmp_traps_auth_password');
            const privacyalgorithmInput = document.getElementById('snmp_traps_privacy_algorithm');
            const privacypasswordInput = document.getElementById('snmp_traps_privacy_password');
            
            document.getElementById('snmp_traps_usm_users').disabled = false;
            document.getElementById('snmp_traps_security_level').disabled = false;
            document.getElementById('snmp_trapv3_host_server').disabled = false;
            document.getElementById('snmp_trapv3_port').disabled = false;
            document.getElementById('snmp_traps_engineid').disabled = false;
            if (securityLevelSelect == 0) {
                // Disable Auth Algorithm, auth password, Privacy and its password
                authalgorithmInput.disabled = true;
                authpasswordInput.disabled = true;
                privacyalgorithmInput.disabled = true;
                privacypasswordInput.disabled = true;
            } else if (securityLevelSelect == 1) {
                // enable Auth Algorithm, auth password; disable Privacy and its password
                authalgorithmInput.disabled = false;
                authpasswordInput.disabled = false;
                privacyalgorithmInput.disabled = true;
                privacypasswordInput.disabled = true;
            } else if (securityLevelSelect == 2) {
                //enable all
                authalgorithmInput.disabled = false;
                authpasswordInput.disabled = false;
                privacyalgorithmInput.disabled = false;
                privacypasswordInput.disabled = false;
            }    
        }
        else {
            document.getElementById('snmp_traps_usm_users').disabled = true;
            document.getElementById('snmp_traps_security_level').disabled = true;
            document.getElementById('snmp_traps_auth_algorithm').disabled = true;
            document.getElementById('snmp_traps_auth_password').disabled = true;
            document.getElementById('snmp_traps_privacy_algorithm').disabled = true;
            document.getElementById('snmp_traps_privacy_password').disabled = true;
            document.getElementById('snmp_trapv3_host_server').disabled = true;
            document.getElementById('snmp_trapv3_port').disabled = true;
            document.getElementById('snmp_traps_engineid').disabled = true;
        }
    }
</script>
    
<?php $con->close(); ?>    
<?php require '_assets/includes/foot-include.php'; ?>