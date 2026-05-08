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

$checked1 = ($link == 1) ? 'checked="checked"' : '';
$checked3 = ($crypto == 1) ? 'checked="checked"' : '';

?>

<?php require '_assets/includes/head-include.php'; ?>

    <title>TCP/TLS Tunnel Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">TCP/TLS Tunnel Configuration</h2>
            
            <!-- Feature Description Box -->
            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">This service creates a TCP/TLS tunnel between local and remote devices for secure data transmission.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Configure endpoints and encryption below.</small></p>
            </div>
            
            <div id="error_message_input_1" class="error_message">
                <p>
                    <?php 
                        $error_message = $_SESSION['error_message'];
                        echo $error_message;
                        unset($_SESSION['error_message']);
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
		        <div class="card-body">
		            <form action="_assets/admin/admin-tunnel-config.php"  method="post">
		                
                        <!-- Enable mapping section -->
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="system_pairing_enable" name="system_pairing_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable TCP/TLS Tunnel
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
                        <!-- Operation Mode - Dropdown Select (Compact) -->
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Operation Mode:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="system_pairing_mode" name="system_pairing_radio">
                                    <option id="mode_client" value="0" <?php echo ($type != 1) ? 'selected' : ''; ?>>Client Mode (Initiates connection)</option>
                                    <option id="mode_server" value="1" <?php echo ($type == 1) ? 'selected' : ''; ?>>Server Mode (Listens for connections)</option>
                                </select>
		                    </div>
		                </div>

                        <!-- Remote IP -->
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label" for='pairing_remote_ip'>Remote IP:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="pairing_remote_ip" name="pairing_remote_ip" value="<?php echo $pairip; ?>" maxlength="50">
                                <small id="ipHelpText" class="form-text text-muted"></small>
		                    </div>
		                </div>
                        
                        <!-- Remote Port -->
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label" for='pairing_remote_port'>Remote Port:</label>
		                    <div class="col-sm-10"> 
		                        <input type="number" class="form-control" id="pairing_remote_port" name="pairing_remote_port" value="<?php echo $port; ?>" min="0" max="65535">
                                <small id="portHelpText" class="form-text text-muted"></small>
		                    </div>
		                </div>
                        
                        <!-- Enable TLS Encryption -->
		                <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="pairing_enable_tls" name="pairing_enable_tls" <?php echo $checked3; ?>>
		                            <label class="form-check-label">
		                                Enable TLS Encryption
		                            </label>
                                    <div class="alert alert-warning alert-dismissible mt-2" style="max-width: 800px;">
                    	                Using previously saved certificates or upload new ones if needed.
                                        <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                    </div>
		                        </div>
		                    </div>
		                </div>
                        
                        <!-- Save Button -->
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
    // Get references to all elements
    const systemPairingEnable = document.getElementById('system_pairing_enable');
    const systemPairingMode = document.getElementById('system_pairing_mode');
    const systemPairingIP = document.getElementById('pairing_remote_ip');
    const systemPairingPort = document.getElementById('pairing_remote_port');
    const systemPairingTLS = document.getElementById('pairing_enable_tls');
    const ipHelpText = document.getElementById('ipHelpText');
    const portHelpText = document.getElementById('portHelpText');

    // Function to enable or disable fields based on the checkbox and update help text
    function toggleSelect() {
        const isEnabled = systemPairingEnable.checked;
        const mode = systemPairingMode.value; // '0' for Client, '1' for Server
        
        // Disable/enable fields
        systemPairingMode.disabled = !isEnabled;
        systemPairingIP.disabled = !isEnabled;
        systemPairingPort.disabled = !isEnabled;
        systemPairingTLS.disabled = !isEnabled;
        
        // Update help text based on mode if enabled
        if (isEnabled) {
            if (mode === '0') { // Client Mode
                ipHelpText.textContent = 'Client Mode: Enter the IP address of the remote device.';
                portHelpText.textContent = 'Client Mode: Remote unit\'s listening port (1-65535).';
            } else { // Server Mode
                ipHelpText.textContent = 'Server Mode: Enter the IP address to bind (or leave empty for all interfaces 0.0.0.0).';
                portHelpText.textContent = 'Server Mode: Listening port for incoming connections (1-65535).';
            }
        } else {
            ipHelpText.textContent = '';
            portHelpText.textContent = '';
        }
        
        // Additional validation for port
        validatePort();
    }
    
    // Validate port number
    function validatePort() {
        if (!systemPairingEnable.checked) return;
        
        const portValue = parseInt(systemPairingPort.value, 10);
        if (systemPairingPort.value !== '' && (isNaN(portValue) || portValue < 1 || portValue > 65535)) {
            portHelpText.innerHTML = '<span class="text-danger">⚠️ Port must be between 1 and 65535</span>';
        } else {
            toggleSelect(); // Reset to normal help text
        }
    }
    
    // Validate IP address (basic)
    function validateIP() {
        if (!systemPairingEnable.checked) return;
        
        const ip = systemPairingIP.value.trim();
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
        
        if (ip !== '' && !ipPattern.test(ip) && ip !== '0.0.0.0') {
            ipHelpText.innerHTML = '<span class="text-warning">⚠️ Please enter a valid IPv4 address</span>';
        } else {
            toggleSelect();
        }
    }
    
    // Add event listeners
    systemPairingEnable.addEventListener('change', toggleSelect);
    systemPairingMode.addEventListener('change', toggleSelect);
    systemPairingPort.addEventListener('input', validatePort);
    systemPairingIP.addEventListener('input', validateIP);
    
    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>  
    
<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>