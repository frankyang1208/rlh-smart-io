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
                <div class="card-body">
                    <p>
                        <strong>System Pairing Status: </strong>
                        &nbsp;&nbsp;&nbsp;<?php echo $message_4; ?>
                    </p>
                    <hr>
                    
                    <form action="_assets/admin/admin-system-pairing.php" method="post">
                        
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
                       
                        <div class="form-group row mb-0">
                            <div class="col-sm-1"></div>
                            <div class="col-sm-11">
                                <div class="form-check">
                                    <input id="system_pairing_radio1" class="form-check-input" type="radio" name="system_pairing_radio" value="0" <?php echo $checked2; ?>>
                                    <label class="form-check-label">
                                        Client: Pair with One Remote Relay Output Unit
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-1"></div>
                            <div class="col-sm-11">
                                <div class="form-check">
                                    <input id="system_pairing_radio2" class="form-check-input" type="radio" name="system_pairing_radio" value="1" <?php echo $checked2a; ?>>
                                    <label class="form-check-label">
                                        Server: Pair with One or Many Remote Relay Output Units
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <!-- Client IP Section (shown when radio1 is checked AND pairing is enabled) -->
                        <div class="form-group row" id="client_ip">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <label class="col-form-label" for='pairing_remote_ip'>Remote IP:</label>
                                <input type="text" class="form-control" id="pairing_remote_ip" name="pairing_remote_ip" value="<?php echo $pairip; ?>">
                                <small id="ipHelpText" class="form-text text-muted"></small>
                            </div>
                        </div>
                        
                        <!-- Server IP List Section (shown when radio2 is checked AND pairing is enabled) -->
                        <div class="form-group row" id="listen_ip">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <label class="col-form-label mb-2">Accept IP List</label>
                                <div class="d-flex w-100">
                                    <input type="text" class="form-control me-2" id="ipInput" placeholder="Enter IP Address">
                                    <button type="button" class="btn btn-primary" onclick="addIp()">Add</button>
                                </div>
                                <!-- Container for displaying added IPs -->
                                <div class="mt-2" id="ipListContainer"></div>
                            </div>
                        </div>
                        
                        <!-- Port Section - Label changes based on mode -->
                        <div class="form-group row">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10"> 
                                <label class="col-form-label" for='pairing_remote_port' id="portLabel">Remote Port:</label>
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
    const clientIpSection = document.getElementById('client_ip');
    const listenIpSection = document.getElementById('listen_ip');
    const systemPairingIP = document.getElementById('pairing_remote_ip');
    const systemPairingPort = document.getElementById('pairing_remote_port');
    const portLabel = document.getElementById('portLabel');
    const labelip = document.querySelector("label[for='pairing_remote_ip']");
    const labelport = document.querySelector("label[for='pairing_remote_port']");
    const ipHelpText = document.getElementById('ipHelpText');
    const portHelpText = document.getElementById('portHelpText');
    const systemPairingTLS = document.getElementById('pairing_enable_tls');

    // Function to load existing IPs from database on page load
    function loadExistingIPs() {
        fetch('get-existing-listen-ips.php') // Create this file to fetch existing IPs
            .then(response => response.json())
            .then(data => {
                const ipListContainer = document.getElementById('ipListContainer');
                ipListContainer.innerHTML = '';
                
                data.forEach(ip => {
                    const ipItem = document.createElement('div');
                    ipItem.className = 'd-flex align-items-center mb-2';
                    ipItem.innerHTML = `
                        <span class="me-2 p-1">${ip.ip_address}</span>
                        <button type="button" class="btn btn-sm btn-outline-danger" onclick="removeIp(${ip.id}, this)">Remove</button>
                        <input type="hidden" name="allowed_ips[]" value="${ip.ip_address}">
                    `;
                    ipListContainer.appendChild(ipItem);
                });
            })
            .catch(error => console.error('Error loading IPs:', error));
    }

    // Function to handle visibility of IP sections and port label
    function toggleIpSectionsAndLabels() {
        const isEnabled = systemPairingEnable.checked;
        
        // Hide both sections initially if pairing is disabled
        if (!isEnabled) {
            clientIpSection.style.display = 'none';
            listenIpSection.style.display = 'none';
            systemPairingIP.disabled = true;
            systemPairingPort.disabled = true;
            systemPairingTLS.disabled = true;
            
            // Reset port label
            portLabel.textContent = 'Remote Port:';
            
            // Adjust label opacity
            labelip.style.opacity = "0.5";
            labelip.style.pointerEvents = "none";
            labelport.style.opacity = "0.5";
            labelport.style.pointerEvents = "none";
            
            ipHelpText.textContent = '';
            portHelpText.textContent = '';
            return;
        }
        
        // Enable/disable form elements
        systemPairingRadio1.disabled = false;
        systemPairingRadio2.disabled = false;
        systemPairingTLS.disabled = false;
        systemPairingPort.disabled = false;
        
        // Adjust label opacity
        labelip.style.opacity = "1";
        labelip.style.pointerEvents = "auto";
        labelport.style.opacity = "1";
        labelport.style.pointerEvents = "auto";
        
        // Show/hide IP sections and update labels based on selected radio
        if (systemPairingRadio1.checked) {
            // Client Mode
            clientIpSection.style.display = 'flex';
            listenIpSection.style.display = 'none';
            systemPairingIP.disabled = false;
            portLabel.textContent = 'Remote Port:';
            ipHelpText.textContent = 'Client Mode: Enter the IP address of the remote relay output unit.';
            portHelpText.textContent = 'Client Mode: Remote unit\'s listening port.';
        } else if (systemPairingRadio2.checked) {
            // Server Mode
            clientIpSection.style.display = 'none';
            listenIpSection.style.display = 'flex';
            systemPairingIP.disabled = true;
            portLabel.textContent = 'Listen Port:';
            ipHelpText.textContent = 'Server Mode: Add IP addresses of allowed remote units.';
            portHelpText.textContent = 'Server Mode: Listening port for incoming connections.';
            
            // Load existing IPs when server mode is selected
            loadExistingIPs();
        }
    }
    
    // Function to add IP to the list (for server mode) - now with AJAX
    function addIp() {
        const ipInput = document.getElementById('ipInput');
        const ipAddress = ipInput.value.trim();
        
        if (!ipAddress) {
            alert('Please enter an IP address');
            return;
        }
        
        // Basic IP validation
        const ipPattern = /^(\d{1,3}\.){3}\d{1,3}$/;
        if (!ipPattern.test(ipAddress)) {
            alert('Please enter a valid IPv4 address (e.g., 192.168.1.1)');
            return;
        }
        
        // Send AJAX request to add IP
        const formData = new FormData();
        formData.append('ip', ipAddress);
        
        fetch('add-listen-ip.php', {
            method: 'POST',
            body: formData
        })
        .then(response => response.json())
        .then(data => {
            if (data.success) {
                loadExistingIPs();
                ipInput.value = '';
                // Optionally show success message
                // alert(data.message);
            } else {
                alert('Error: ' + data.message);
            }
        })
        .catch(error => {
            console.error('Error:', error);
            alert('Network error occurred. Please try again.');
        });
    }
    
    // Function to remove IP from the list
    function removeIp(ipId, button) {
        if (confirm('Are you sure you want to remove this IP?')) {
            const formData = new FormData();
            formData.append('ip_id', ipId);
            
            fetch('delete-listen-ip.php', {
                method: 'POST',
                body: formData
            })
            .then(response => response.json())
            .then(data => {
                if (data.success) {
                    button.parentElement.remove();
                } else {
                    alert('Error: ' + data.message);
                }
            })
            .catch(error => {
                console.error('Error:', error);
                alert('Network error occurred.');
            });
        }
    }
    
    // Add event listeners
    systemPairingEnable.addEventListener('change', toggleIpSectionsAndLabels);
    systemPairingRadio1.addEventListener('change', toggleIpSectionsAndLabels);
    systemPairingRadio2.addEventListener('change', toggleIpSectionsAndLabels);

    // Initialize on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleIpSectionsAndLabels();
    });
</script>
    

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>