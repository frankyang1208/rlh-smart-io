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
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// get current values for page
$sql = "SELECT * FROM pair_i FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$link = $row['link'];
$type = $row['type'];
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
        	
            <h2 class="mb-4">TCP/TLS Tunnel Configuration
            <!-- Help link to manual -->
                <a href="manual.php?page=tunnel.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <!-- Feature Description Box -->
            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">TCP/TLS Tunnel allows secure communication between local and remote analog input /analog output units for coordinated control and monitoring.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Configure operation mode, endpoints, and encryption settings below.</small></p>
            </div>
            
            <?php if (!empty($_SESSION['error_message'])): ?>
            <div id="error_message_input_1" class="error_message">
                <p>
                    <?php 
                        $error_message = $_SESSION['error_message'];
                        echo $error_message;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <?php endif; ?>
            
            <?php if (!empty($_SESSION['success_message'])): ?>
            <div id="success_message_system_pairing" class="success_message">
                <p>
                    <?php 
                        $success_message = $_SESSION['success_message'];
                        echo $success_message;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            <?php endif; ?>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-tunnel-config.php" method="post">
		                
                        <!-- Enable mapping section -->
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="system_pairing_enable" name="system_pairing_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable TCP/TLS Tunnel Communication
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
                        <!-- Operation Mode - Dropdown Select -->
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Operation Mode:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="system_pairing_mode" name="system_pairing_radio">
                                    <option id="mode_client" value="0" <?php echo ($type != 1) ? 'selected' : ''; ?>>Client: Pair with Single Remote Unit</option>
                                    <option id="mode_server" value="1" <?php echo ($type == 1) ? 'selected' : ''; ?>>Server: Pair with Multiple Remote Units</option>
                                </select>
		                    </div>
		                </div>

                        <!-- Client IP Section (shown in Client mode) -->
                        <div class="form-group row" id="client_ip">
		                    <label class="col-sm-2 col-form-label" for='pairing_remote_ip'>Remote IP:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="pairing_remote_ip" name="pairing_remote_ip" value="<?php echo htmlspecialchars($pairip); ?>" maxlength="50">
                                <small id="ipHelpText" class="form-text text-muted"></small>
		                    </div>
		                </div>
                        
                        <!-- Server IP List Section (shown in Server mode) -->
                        <div class="form-group row" id="listen_ip">
                            <label class="col-sm-2 col-form-label">Accept IP List:</label>
                            <div class="col-sm-10">
                                <div class="d-flex mb-2">
                                    <input type="text" class="form-control mr-2" id="ipInput" placeholder="Enter IP Address" style="width: auto; flex: 1;">
                                    <button type="button" class="btn btn-primary" onclick="addIp()">Add IP</button>
                                </div>
                                <div id="ipListContainer"></div>
                                <small class="form-text text-muted">Server Mode: Add IP addresses of allowed remote units.</small>
                            </div>
                        </div>
                        
                        <!-- Port Section - Label changes based on mode -->
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label" for='pairing_remote_port' id="portLabel">Remote Port:</label>
		                    <div class="col-sm-10"> 
		                        <input type="number" class="form-control" id="pairing_remote_port" name="pairing_remote_port" value="<?php echo $port; ?>" min="1" max="65535">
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
    const clientIpSection = document.getElementById('client_ip');
    const listenIpSection = document.getElementById('listen_ip');
    const portLabel = document.getElementById('portLabel');
    const ipHelpText = document.getElementById('ipHelpText');
    const portHelpText = document.getElementById('portHelpText');

    // Function to load existing IPs from database on page load
    function loadExistingIPs() {
        fetch('get-existing-listen-ips.php')
            .then(response => response.json())
            .then(data => {
                const ipListContainer = document.getElementById('ipListContainer');
                if (ipListContainer) {
                    ipListContainer.innerHTML = '';
                    
                    if (data.length === 0) {
                        ipListContainer.innerHTML = '<div class="text-muted">No IP addresses added yet.</div>';
                    } else {
                        data.forEach(ip => {
                            const ipItem = document.createElement('div');
                            ipItem.className = 'd-flex align-items-center mb-2';
                            ipItem.innerHTML = `
                                <span class="mr-2 p-1">${escapeHtml(ip.ip_address)}</span>
                                <button type="button" class="btn btn-sm btn-outline-danger" onclick="removeIp(${ip.id}, this)">Remove</button>
                                <input type="hidden" name="allowed_ips[]" value="${escapeHtml(ip.ip_address)}">
                            `;
                            ipListContainer.appendChild(ipItem);
                        });
                    }
                }
            })
            .catch(error => console.error('Error loading IPs:', error));
    }
    
    // Helper function to escape HTML
    function escapeHtml(str) {
        if (!str) return '';
        return str.replace(/[&<>]/g, function(m) {
            if (m === '&') return '&amp;';
            if (m === '<') return '&lt;';
            if (m === '>') return '&gt;';
            return m;
        });
    }

    // Function to toggle visibility of IP sections and update labels
    function toggleSections() {
        const isEnabled = systemPairingEnable.checked;
        const mode = systemPairingMode.value; // '0' for Client, '1' for Server
        
        // Disable/enable main controls
        systemPairingMode.disabled = !isEnabled;
        systemPairingTLS.disabled = !isEnabled;
        
        if (!isEnabled) {
            // Disable everything
            systemPairingIP.disabled = true;
            systemPairingPort.disabled = true;
            clientIpSection.style.display = 'none';
            listenIpSection.style.display = 'none';
            ipHelpText.textContent = '';
            portHelpText.textContent = '';
            return;
        }
        
        // Enable port field
        systemPairingPort.disabled = false;
        
        // Show/hide sections based on mode
        if (mode === '0') { // Client Mode
            clientIpSection.style.display = 'flex';
            listenIpSection.style.display = 'none';
            systemPairingIP.disabled = false;
            portLabel.textContent = 'Remote Port:';
            ipHelpText.textContent = 'Client Mode: Enter the IP address of the remote unit.';
            portHelpText.textContent = 'Client Mode: Remote unit\'s listening port (1-65535).';
        } else { // Server Mode
            clientIpSection.style.display = 'none';
            listenIpSection.style.display = 'flex';
            systemPairingIP.disabled = true;
            portLabel.textContent = 'Listen Port:';
            ipHelpText.textContent = 'Server Mode: Listening port for incoming connections (1-65535).';
            portHelpText.textContent = 'Server Mode: Add allowed IP addresses above.';
            
            // Load existing IPs when server mode is selected and enabled
            loadExistingIPs();
        }
        
        // Validate port
        validatePort();
    }
    
    // Validate IP address
    function validateIP() {
        if (!systemPairingEnable.checked) return;
        if (systemPairingMode.value !== '0') return; // Only validate in client mode
        
        const ip = systemPairingIP.value.trim();
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
        
        if (ip !== '' && !ipPattern.test(ip)) {
            ipHelpText.innerHTML = '<span class="text-warning">⚠️ Please enter a valid IPv4 address</span>';
        } else {
            toggleSections();
        }
    }
    
    // Validate port number
    function validatePort() {
        if (!systemPairingEnable.checked) return;
        
        const portValue = parseInt(systemPairingPort.value, 10);
        if (systemPairingPort.value !== '' && (isNaN(portValue) || portValue < 1 || portValue > 65535)) {
            portHelpText.innerHTML = '<span class="text-danger">⚠️ Port must be between 1 and 65535</span>';
        } else {
            toggleSections(); // Reset to normal help text
        }
    }
    
    // Function to add IP to the list (for server mode)
    function addIp() {
        const ipInput = document.getElementById('ipInput');
        const ipAddress = ipInput.value.trim();
        
        if (!ipAddress) {
            alert('Please enter an IP address');
            return;
        }
        
        // Basic IP validation
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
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
            } else {
                alert('Error: ' + (data.message || 'Failed to add IP'));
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
                    // Check if container is empty
                    const container = document.getElementById('ipListContainer');
                    if (container && container.children.length === 0) {
                        container.innerHTML = '<div class="text-muted">No IP addresses added yet.</div>';
                    }
                } else {
                    alert('Error: ' + (data.message || 'Failed to remove IP'));
                }
            })
            .catch(error => {
                console.error('Error:', error);
                alert('Network error occurred.');
            });
        }
    }
    
    // Add event listeners
    systemPairingEnable.addEventListener('change', toggleSections);
    systemPairingMode.addEventListener('change', toggleSections);
    systemPairingPort.addEventListener('input', validatePort);
    systemPairingIP.addEventListener('input', validateIP);
    
    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSections();
    });
</script>  
    
<style>
    /* Additional styling for better UI */
    .error_message p {
        background-color: #f8d7da;
        color: #721c24;
        padding: 12px;
        border-radius: 4px;
        border-left: 4px solid #dc3545;
        margin-bottom: 20px;
    }
    
    .success_message p {
        background-color: #d4edda;
        color: #155724;
        padding: 12px;
        border-radius: 4px;
        border-left: 4px solid #28a745;
        margin-bottom: 20px;
    }
    
    #ipListContainer {
        margin-top: 8px;
    }
    
    #ipListContainer .d-flex {
        background: #f8f9fa;
        padding: 6px 10px;
        border-radius: 4px;
        border: 1px solid #e9ecef;
    }
    
    .mr-2 {
        margin-right: 8px;
    }
    
    .mt-2 {
        margin-top: 8px;
    }
    
    .mb-2 {
        margin-bottom: 8px;
    }
</style>
    
<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>