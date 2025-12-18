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
$sql = "SELECT * FROM network WHERE id=1 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$en_8021x          = $row['method'];
$dhcp              = $row['dhcp'];
$ip                = $row['ip'];
$mask              = $row['mask'];
$gateway           = $row['gateway'];
$dns               = $row['dns'];
//$mac               = $row['mac'];
$copper_port_speed = $row['speed'];

$eap            = $row['eap'];
$inner_auth     = $row['inner_auth'];
$userid         = $row['userid'];
$password       = $row['password'];
$anonymous      = $row['anonymous'];
$priv_pass      = $row['priv_pass'];

$con->close(); //close the mysql

if ($en_8021x == 0) { // they chose the second option last time
    $chosen21 = 'selected="selected"';
    $chosen22 = '';
}
else { // they chose the first option last time
    $chosen21 = '';
    $chosen22 = 'selected="selected"';
}

$chosen2 = $chosen3 = $chosen4 = $chosen5 = $chosen6 = '';
switch ($eap) {
    case 'TLS':   $chosen2 = 'selected="selected"'; break;
    case 'TTLS':  $chosen3 = 'selected="selected"'; break;
    case 'PEAP':  $chosen4 = 'selected="selected"'; break;
    case 'MD5':   $chosen5 = 'selected="selected"'; break;
    case 'LEAP':  $chosen6 = 'selected="selected"'; break;
}

$chosen7 = $chosen8 = $chosen9 = $chosen10 = $chosen11 = '';
switch ($inner_auth) {
    case 'MSCHAPV2': $chosen7 = 'selected="selected"'; break;
    case 'PAP':      $chosen8 = 'selected="selected"'; break;
    case 'CHAP':     $chosen9 = 'selected="selected"'; break;
    case 'GTC':      $chosen10 = 'selected="selected"'; break;
    case 'MD5':      $chosen11 = 'selected="selected"'; break;
}


if ($dhcp == 0) { // they chose the second option last time
    $chosen31 = 'selected="selected"';
    $chosen32 = '';
}
else { // they chose the first option last time
    $chosen31 = '';
    $chosen32 = 'selected="selected"';
}


// Determine the display string for current speed
if ($copper_port_speed == 4) {
    $current_speed = '100 Full-Duplex';
} else if ($copper_port_speed == 5) {
    $current_speed = '1000 Full';
} else {
    $current_speed = 'Unknown';
}


 if ( file_exists('/etc/ssl/supplicant/certs/ca.crt'))
 {
     $ca_crt_presence = 'ca.crt is present';
 }
 else {
     $ca_crt_presence = 'ca.crt is not present'; 
 }
 
 if ( file_exists('/etc/ssl/supplicant/certs/client.crt'))
 {
     $client_crt_presence = 'client.crt is present';
 } else {
     $client_crt_presence = 'client.crt is not present'; 
 }
 
 if ( file_exists('/etc/ssl/supplicant/certs/client.key'))
 {
     $client_key_presence = 'client.key is present';
 } else {
     $client_key_presence = 'client.key is not present'; 
 }

// 直接从文件读取MAC地址
 $mac_file_path = '/usr/local/machine-mac/eth0';
 if (file_exists($mac_file_path) && is_readable($mac_file_path)) {
     // 读取文件内容，去除前后空白字符
     $mac = trim(file_get_contents($mac_file_path));
 } else {
     // 文件不存在，设为空字符串
     $mac = '';
 }

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>Network Fiber Port</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
        	<h2 class="mb-4">Network Setting for Fiber Port</h2>
            
            <div id="port_connect_status" class="success_message" style="display: none;">
            </div>
            <div id="success_message_network" class="success_message">
                <p>
                    <?php 
                        if (isset($_SESSION['success_message'])) {
                            echo $_SESSION['success_message'];
                            unset($_SESSION['success_message']);
                        }
                       
                        if (isset($_SESSION['error_message'])) {
                            echo $_SESSION['error_message'];
                            unset($_SESSION['error_message']);
                        }
                    ?>
                </p>
            </div>
            <form id="networkForm" action="_assets/admin/admin-network-eth0.php"  method="post">
            <div class="card mb-4">
		        <div class="card-body">
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Port Speed:</label>
                        <div class="col-sm-10">
                            <!-- Show current speed only -->
                            <input type="text" class="form-control" value="<?php echo $current_speed; ?>" readonly>
                        </div>
                    </div>
                </div>
		    
            
           <!-- <div class="card mb-4"> -->
		        <div class="card-body">
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> IEEE 802.1x Security:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="enable_8021x" name="enable_8021x">
                                <option value="0"  <?php echo $chosen21; ?>>Disable</option>
                                <option value="1"  <?php echo $chosen22; ?>>Enable</option>
                            </select>
                        </div>
		            </div>
                </div>
             <!-- </div> -->
             
            
            <!-- <div class="card mb-4" id="copper_8021x" style="display: none;"> -->
                <div class="card-body" id="copper_8021x">
                    <div class="form-group row">
		                <label for="cable_eap_method" class="col-sm-2 col-form-label"> Authentication:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="cable_eap_method" name="cable_eap_method" onchange="toggleAuthVisibility()">
                                <option id="eap_method_type_cable_0" value="TLS"  <?php echo $chosen2; ?>>TLS</option>
                                <option id="eap_method_type_cable_1" value="TTLS" <?php echo $chosen3; ?>>TTLS (Tunnelled TLS)</option>
                                <option id="eap_method_type_cable_2" value="PEAP" <?php echo $chosen4; ?>>PEAP (Protected EAP)</option>
                                <option id="eap_method_type_cable_3" value="MD5"  <?php echo $chosen5; ?>>MD5</option>
                                <option id="eap_method_type_cable_4" value="LEAP" <?php echo $chosen6; ?>>LEAP</option>
                            </select>
                        </div>
		            </div>
                    
                    <div id="auth_tls" style="display: none;">
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Identity</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="tls_user_id" value="<?php echo $userid; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">User cert</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control"  value="<?php echo $client_crt_presence; ?>" readonly>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">CA cert</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control"  value="<?php echo $ca_crt_presence; ?>" readonly>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Private key</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control"  value="<?php echo $client_key_presence; ?>" readonly>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Private key password</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="priv_key_pass" name="priv_key_pass" value="<?php echo $priv_pass; ?>" maxlength="100" >
		                    </div>
		                </div>
                    </div>
                    
                    
                    <div id="auth_ttls" style="display: none;">
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Anonymous Identity</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="ttls_anonymous_id" value="<?php echo $anonymous; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">CA cert</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control"  value="<?php echo $ca_crt_presence; ?>" readonly>
		                    </div>
		                </div>
                    
                        <div class="form-group row">
		                    <label for="cable_phase2_auth" class="col-sm-2 col-form-label"> Inner authentication:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_phase2_auth" name="ttls_phase2_auth">
                                    <option id="phase2-auth_cable_0" value="MSCHAPV2"  <?php echo $chosen7; ?>>MSCHAPV2</option>
                                    <option id="phase2-auth_cable_1" value="PAP"       <?php echo $chosen8; ?>>PAP</option>
                                    <option id="phase2-auth_cable_2" value="CHAP"      <?php echo $chosen9; ?>>CHAP</option>
                                    <option id="phase2-auth_cable_4" value="MD5"       <?php echo $chosen11; ?>>MD5</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Username</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="ttls_user_id" value="<?php echo $userid; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row" id="password">
                            <label for="passphrase" class="col-sm-2 col-form-label">Password</label>
                            <div class="col-sm-10 input-group">
                                <input type="text" class="form-control" name="ttls_passphrase" value="<?php echo $password; ?>" required>
                            </div>
                        </div>
                    </div>
                    
                    <div id="auth_peap" style="display: none;">
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Anonymous Identity</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="peap_anonymous_id" value="<?php echo $anonymous; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">CA cert</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control"  value="<?php echo $ca_crt_presence; ?>" readonly>
		                    </div>
		                </div>
                    
                        <div class="form-group row">
		                    <label for="cable_phase2_auth" class="col-sm-2 col-form-label"> Inner authentication:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_phase2_auth" name="peap_phase2_auth">
                                    <option id="phase2-auth_cable_0" value="MSCHAPV2"  <?php echo $chosen7; ?>>MSCHAPV2</option>
                                    <option id="phase2-auth_cable_3" value="GTC"       <?php echo $chosen10; ?>>GTC</option>    
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Username</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="peap_user_id" value="<?php echo $userid; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row" id="password">
                            <label for="passphrase" class="col-sm-2 col-form-label">Password</label>
                            <div class="col-sm-10 input-group">
                                <input type="text" class="form-control" name="peap_passphrase" value="<?php echo $password; ?>" required>
                            </div>
                        </div>
                    </div>
                    
                    <div id="auth_md5_leap" style="display: none;">
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Username</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" name="md5_user_id" value="<?php echo $userid; ?>" maxlength="49" >
		                    </div>
		                </div>
                        
                        <div class="form-group row" id="password">
                            <label for="passphrase" class="col-sm-2 col-form-label">Password</label>
                            <div class="col-sm-10 input-group">
                                <input type="text" class="form-control" name="md5_passphrase" value="<?php echo $password; ?>" required>
                            </div>
                        </div>
                    </div>
                </div>
           <!--  </div> -->
           
                        
		   <!-- <div class="card mb-4" id="copper_ipv4"> -->
		        <div class="card-body" id="copper_ipv4">
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Mac Address:</label>
                        <div class="col-sm-10">
                            <input type="text" class="form-control" id="mac" name="mac" 
                                   value="<?php echo htmlspecialchars($mac); ?>"
                                   <?php echo file_exists('/usr/local/machine-mac/eth0') ? 'readonly' : ''; ?>>
                        </div>
                    </div>
                    
                    <!--
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Mac Address:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mac" name = "mac" value="<?php echo $mac; ?>" readonly>
		                </div>
		            </div>
                    -->
                
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Boot Method</label>
                        <div class="col-sm-10">
		                    <select class="form-control default_select" id="boot" name="boot" onchange="toggleFields()">
		                        <option id="network_copper_boot_1" value="0" <?php echo $chosen31; ?>>Static</option>
		                        <option id="network_copper_boot_2" value="1" <?php echo $chosen32; ?>>DHCP</option>
		                    </select>
				    	</div>
		            </div>
				    
                    <div class="form-group row" id="ip_row">
		                <label class="col-sm-2 col-form-label">IP Address:</label>
		                <div class="col-sm-10">
		                    <input type="text" class="form-control" id="ip" name = "ip" value="<?php echo $ip; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="mask_row">
		                <label class="col-sm-2 col-form-label">Subnet Mask:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mask" name = "mask" value="<?php echo $mask; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="gw_row">
		                <label class="col-sm-2 col-form-label">Gateway:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="gw" name = "gw" value="<?php echo $gateway; ?>" >
		                </div>
		            </div>
				    
                    <div class="form-group row" id="dns_row">
		                <label class="col-sm-2 col-form-label">DNS:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="dns" name = "dns" value="<?php echo $dns; ?>" >
		                </div>
		            </div>
                </div>
            </div>

            <div class="content">
                <div class="card mb-4">
                    <div class="card-footer bg-white">
                        <div class="d-inline" style="margin-left: 20px;">
                            <button type="submit" id="config_button" class="btn btn-primary btn-md" name="config">Config</button>
                        </div>
                    </div>
                </div> 
            </div> 
            </form>        
        </div>
    </div> 
    

<script>
    function toggle8021xVisibility() {
        var enable8021x = document.getElementById("enable_8021x").value;
        var copper8021x = document.getElementById("copper_8021x");
        var portconnectstatus = document.getElementById("port_connect_status");
        

        if (enable8021x == "1") {
            // Show the div if "Enable" is selected
            copper8021x.style.display = "block";
            portconnectstatus.style.display = "block";
        } else {
            // Hide the div if "Disable" is selected
            copper8021x.style.display = "none";
            portconnectstatus.style.display = "none";
        }
    }
    
    function toggleAuthVisibility() {
        var eapmethod   = document.getElementById("cable_eap_method").value;
        var authTLS     = document.getElementById("auth_tls");
        var authTTLS    = document.getElementById("auth_ttls");
        var authPEAP    = document.getElementById("auth_peap");
        var authMD5LEAP = document.getElementById("auth_md5_leap");
        
        if (eapmethod == "TLS") {
            authTLS.style.display = "block";  
            authTTLS.style.display = "none"; 
            authPEAP.style.display = "none"; 
            authMD5LEAP.style.display = "none";             
        }
        else if (eapmethod == "TTLS") {
            authTLS.style.display = "none";
            authTTLS.style.display = "block";
            authPEAP.style.display = "none"; 
            authMD5LEAP.style.display = "none";  
        }
        else if (eapmethod == "PEAP") {
            authTLS.style.display = "none";
            authTTLS.style.display = "none"; 
            authPEAP.style.display = "block"; 
            authMD5LEAP.style.display = "none"; 
        }
        else if (eapmethod == "MD5" || eapmethod == "LEAP") {
            authTLS.style.display = "none";
            authTTLS.style.display = "none"; 
            authPEAP.style.display = "none"; 
            authMD5LEAP.style.display = "block"; 
        }
    }
    
    
    
    // Add event listener to call toggle8021xVisibility() when DOM content is loaded
    document.addEventListener('DOMContentLoaded', function() {
        toggle8021xVisibility(); // Ensures visibility is correct on initial load
        toggleAuthVisibility();
    });

    // Add event listener for the change event on the 'enable_8021x' dropdown
    document.addEventListener('change', function(event) {
        if (event.target.id === 'enable_8021x') {
            toggle8021xVisibility(); // Calls the function when dropdown value changes
        }
    });
    
    // Function to show/hide rows based on Boot Method for copper (boot1) and fiber (boot2)
    function toggleFields() {
        var bootMethod = document.getElementById("boot").value;
        var isDHCP = bootMethod == "1";  // If 'DHCP' is selected
    
        // Always show rows
        document.getElementById("ip_row").style.display   = "flex";
        document.getElementById("mask_row").style.display = "flex";
        document.getElementById("gw_row").style.display   = "flex";
        document.getElementById("dns_row").style.display  = "flex";
    
        // Set readonly based on DHCP
        document.getElementById("ip").readOnly   = isDHCP;
        document.getElementById("mask").readOnly = isDHCP;
        document.getElementById("gw").readOnly   = isDHCP;
        document.getElementById("dns").readOnly  = isDHCP;
    }

    // Run the function on page load to set the initial state for both groups
    window.onload = toggleFields;

    // Add event listeners to update fields when Boot Method changes for both copper and fiber
    document.addEventListener("DOMContentLoaded", function () {
        // Run the function on page load to set the initial state for both groups
        toggleFields();
        
        // Add event listeners to update fields when Boot Method changes for both copper and fiber
        document.getElementById("boot").addEventListener("change", toggleFields);
        
        // Attach the validation to the form submission
        document.getElementById("networkForm").onsubmit = validateForm;
        
        // Add MAC address validation and formatting
        const macInput = document.getElementById("mac");
        if (!macInput.readOnly) {
            macInput.addEventListener('blur', validateMACAddress);
            macInput.addEventListener('input', function() {
                formatMACAddress(this);
            });
        }
    });
    
    // MAC Address Validation Functions
    function validateMAC(mac) {
        // Regular expression for MAC address validation
        // Supports formats: XX:XX:XX:XX:XX:XX or XX-XX-XX-XX-XX-XX
        const macPattern = /^([0-9A-Fa-f]{2}[:-]){5}([0-9A-Fa-f]{2})$/;
        return macPattern.test(mac);
    }

    // Function to validate MAC address and show error message
    function validateMACAddress() {
        const macInput = document.getElementById("mac");
        const macValue = macInput.value.trim();
        
        // If the field is readonly (file exists), skip validation
        if (macInput.readOnly) {
            return true;
        }
        
        // If field is empty, show error
        if (macValue === '') {
            alert('MAC Address cannot be empty.');
            macInput.focus();
            return false;
        }
        
        // Validate MAC address format
        if (!validateMAC(macValue)) {
            alert('Please enter a valid MAC address format.\n\nValid formats:\n- XX:XX:XX:XX:XX:XX\n- XX-XX-XX-XX-XX-XX\n\nWhere X is a hexadecimal digit (0-9, A-F).');
            macInput.focus();
            return false;
        }
        
        return true;
    }

    // Function to format MAC address as user types (optional enhancement)
    function formatMACAddress(input) {
        let value = input.value.replace(/[^0-9A-Fa-f]/g, ''); // Remove non-hex characters
        let formattedValue = '';
        
        // Format as XX:XX:XX:XX:XX:XX
        for (let i = 0; i < value.length && i < 12; i++) {
            if (i > 0 && i % 2 === 0) {
                formattedValue += ':';
            }
            formattedValue += value[i];
        }
        
        input.value = formattedValue.toUpperCase();
    }

    function validateIPv4(fieldId, fieldLabel) {
        const input = document.getElementById(fieldId).value;
       // Updated regular expression to match IPv4 addresses within range 0–255
        const ipv4Pattern = /^(25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])\.(25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])\.(25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])\.(25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])$/;
        if (!ipv4Pattern.test(input)) {
            alert(fieldLabel + ' is not a valid IPv4 address.');
            return false;
        }
        return true;
    }
    
    // Validate all input fields before form submission
    function validateForm() {
        const fields = {
            'ip': 'IP',
            'mask': 'Mask',
            'gw': 'Gateway',
            'dns': 'DNS'
        };
    
        for (const fieldId in fields) {
            const fieldLabel = fields[fieldId];
            if (!validateIPv4(fieldId, fieldLabel)) {
                return false; // Stop submission if any field is invalid
            }
        }
        return true; // Submit form if all fields are valid
    }

</script>


<script>
    // Function to fetch connection data from the database
    async function fetchData() {
        try {
            const response = await fetch('check-eth0-status.php');
            const data = await response.json();

            // Check for errors in the response
            if (data.error) {
                document.getElementById("port_connect_status").innerHTML = data.error;
            } else {
                // Update div content with fetched data
                //document.getElementById("connect_status").innerHTML = "802.1x Connection status:  " + data.status;
                // Update div content based on connection status
                let statusMessage = "802.1x Security Status: ";
                
                switch (data.port_status) {
                    case "CONNECTING......":
                        statusMessage += "Connecting......";
                        break;
                    case "DISCONNECTED":
                        statusMessage += "Warning: Failed to connect the network, try again!";
                        break;
                    case "COMPLETED":
                        statusMessage += "Connected and authenticated";
                        break;
                    case "ASSOCIATING":
                        statusMessage += "Attempting to associate with a network.";
                        break;  
                    case "4WAY_HANDSHAKE": 
                        statusMessage += "In the process of the 4-way WPA handshake.";
                        break;  
                    case "GROUP_HANDSHAKE":
                        statusMessage += "Group handshake in progress.";
                        break;                    
                    case "ASSOCIATED":
                        statusMessage += "Warning: Associated with a network but not yet authenticated.";
                        break;
                    case "Inactived":
                        statusMessage = "Warning: IEEE 802.1X Security is Not Active!"; // for any other statuses
                }
                
                document.getElementById("port_connect_status").innerHTML = statusMessage;
            }
        } catch (error) {
            console.error("Error fetching data:", error);
            document.getElementById("port_connect_status").innerHTML = "Copper port error loading connecting data";
        }
    }

    // Fetch data every 1 seconds
    setInterval(fetchData, 1000);

    // Initial fetch when the page loads
    fetchData();
</script>

       
<?php require '_assets/includes/foot-include.php'; ?>