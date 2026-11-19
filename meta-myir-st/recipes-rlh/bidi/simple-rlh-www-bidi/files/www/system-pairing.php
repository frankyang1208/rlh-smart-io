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
$sql = "SELECT * FROM pair_io FOR UPDATE;";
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

$checked1 = ($link == 1) ? 'checked="checked"' : '';
$checked5 = ($link == 1) ? '' : 'disabled="disabled"';

$checked2 = ($type == 1) ? '' : 'checked="checked"';
$checked2a = ($type == 1) ? 'checked="checked"' : '';

$checked3 = ($crypto == 1) ? 'checked="checked"' : '';
$checked4 = ($alarm == 1) ? 'checked="checked"' : '';

$message_4 = ($connection == 0) 
    ? '<font color=red>Not connected</font>' 
    : '<font color=green>Connected</font>';

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>System Pairing</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">System Pairing
            <!-- Help link to manual -->
                <a href="manual.php?page=system-pairing.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_input_1" class="error_message">
                <p>
                    <?php 
                        $error_message = $_SESSION['error_message'];
                        echo $error_message;
                    ?>
                </p>
            </div>
            <div id="success_message_system_pairing" class="success_message">
                <p>
                    <?php 
                        $success_message = $_SESSION['success_message'];
                        echo $success_message;
                        unset($_SESSION['success_message']);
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
                        <strong>System Pairing Status: </strong>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_4; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-system-pairing.php"  method="post">
		                
                        <div class="form-group row mb-0">
		                    <div class="col-sm-12">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="system_pairing_enable" name="system_pairing_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable System Pairing
		                            </label>
		                        </div>
		                    </div>
		                </div>
		               
                        <div class="form-group row mb-2">
                            <div class="col-sm-1"></div>
                        
                            <div class="col-sm-2">
                                <div class="form-check">
                                    <input id="system_pairing_radio1" class="form-check-input" type="radio" name="system_pairing_radio" value="0" <?php echo $checked2; ?>>
                                    <label class="form-check-label" for="system_pairing_radio1">Client</label>
                                </div>
                            </div>
                        
                            <div class="col-sm-2 ms-n3"> <!-- Reduce space between Client and Server -->
                                <div class="form-check">
                                    <input id="system_pairing_radio2" class="form-check-input" type="radio" name="system_pairing_radio" value="1" <?php echo $checked2a; ?>>
                                    <label class="form-check-label" for="system_pairing_radio2">Server</label>
                                </div>
                            </div>
                        </div>

                        
                        <div class="form-group row">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-8">
                                <label class="col-form-label" for='pairing_remote_ip' >Remote IP:</label>
		                        <input type="text" class="form-control" id="pairing_remote_ip" name="pairing_remote_ip" value="<?php echo $pairip; ?>">
                                <small id="ipHelpText" class="form-text text-muted"></small>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-8"> 
                                <label class="col-form-label" for='pairing_remote_port'>Remote Port:</label>
		                        <input type="number" class="form-control" id="pairing_remote_port" name="pairing_remote_port" value="<?php echo $port; ?>">
                                <small id="portHelpText" class="form-text text-muted"></small>
		                    </div>
		                </div>
                        
		                <div class="form-group row mb-0">
                            <div class="col-sm-1"></div>
		                        <div class="col-sm-11">
		                            <div class="form-check">
		                                <input class="form-check-input" type="checkbox" id="pairing_enable_tls" name="pairing_enable_tls" <?php echo $checked3; ?>>
		                                <label class="form-check-label" for="system_pairing_enable_tls">
		                                    Enable TLS Encryption
		                                </label>
                                        <h6>
                                        <div class="alert alert-warning alert-dismissible">
                    	                    Using previously saved certificates or upload new ones if needed.
                                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                        </div>
                                        </h6>
		                            </div>
		                        </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                        <div class="col-sm-12">
		                            <div class="form-check">
		                                <input class="form-check-input" type="checkbox" id="activate_system_alarm" name="activate_system_alarm" <?php echo $checked4; ?>>
		                                <label class="form-check-label">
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
    
<script>
    // Get references to all radio buttons and the select element
    const systemPairingEnable = document.getElementById('system_pairing_enable');
    const systemPairingRadio1 = document.getElementById('system_pairing_radio1');
    const systemPairingRadio2 = document.getElementById('system_pairing_radio2');
    const systemPairingIP = document.getElementById('pairing_remote_ip');
    const systemPairingPort = document.getElementById('pairing_remote_port');
    const labelip = document.querySelector("label[for='pairing_remote_ip']");  // Correct label reference
    const labelport = document.querySelector("label[for='pairing_remote_port']");  // Correct label reference
    const ipHelpText = document.getElementById('ipHelpText');
    const portHelpText = document.getElementById('portHelpText');
    
    const systemPairingTLS = document.getElementById('pairing_enable_tls');

    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        systemPairingRadio1.disabled = !systemPairingEnable.checked;
        systemPairingRadio2.disabled = !systemPairingEnable.checked;
        systemPairingTLS.disabled = !systemPairingEnable.checked;
        systemPairingIP.disabled =  !systemPairingEnable.checked;
        systemPairingPort.disabled = !systemPairingEnable.checked;
        // Adjust the label opacity based on whether the input is enabled or not
        if (systemPairingEnable.checked) {
            labelip.style.opacity = "1";  // Label looks enabled
            labelip.style.pointerEvents = "auto";  // Ensure the label is clickable if needed
            labelport.style.opacity = "1";  // Label looks enabled
            labelport.style.pointerEvents = "auto";  // Ensure the label is clickable if needed
        } else {
            labelip.style.opacity = "0.5";  // Label looks disabled
            labelip.style.pointerEvents = "none";  // Prevent clicks on the label
            labelport.style.opacity = "0.5";  // Label looks disabled
            labelport.style.pointerEvents = "none";  // Prevent clicks on the label
        }
        
        if (!systemPairingEnable.checked) {
            ipHelpText.textContent = '';
            portHelpText.textContent = '';
            return;
        }
        
        if (systemPairingRadio1.checked) {
            ipHelpText.textContent = 'Client Mode: Enter the IP address of the remote device.';
            portHelpText.textContent = 'Client Mode: Remote unit\'s listening port.';
        } else if (systemPairingRadio2.checked) {
            ipHelpText.textContent = 'Server Mode: Enter the IP address of the remote device';
            portHelpText.textContent = 'Server Mode: Listening port for incoming connections.';
        }
    }
    
    // Add event listeners to all radio buttons
    systemPairingEnable.addEventListener('change', toggleSelect);
    systemPairingRadio1.addEventListener('change', toggleSelect);
    systemPairingRadio2.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>  
    
    

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>