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
$sql = "SELECT * FROM network FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$en_8021x_eth0          = $row['method'];
$ip_eth0                = $row['ip'];
$mask_eth0              = $row['mask'];
$gateway_eth0           = $row['gateway'];
$dns_eth0               = $row['dns'];
$mac_eth0               = $row['mac'];
$port_speed_eth0        = $row['speed'];

$row = mysqli_fetch_assoc($results);

$en_8021x_eth1          = $row['method'];
$dhcp_eth1              = $row['dhcp'];
$ip_eth1                = $row['ip'];
$mask_eth1              = $row['mask'];
$gateway_eth1           = $row['gateway'];
$dns_eth1               = $row['dns'];
$mac_eth1               = $row['mac'];
$speed_eth1             = $row['speed'];

$con->close(); //close the mysql

if ( $port_speed_eth0 == 0 ) {
    $copper_port_speed = 'Auto Negotiation';
}
else if ( $port_speed_eth0 == 1 ) {
    $copper_port_speed = '10 Half-Duplex';
}
else if ( $port_speed_eth0 == 2 ) {
    $copper_port_speed = '10 Full-Duplex';
}
else if ( $port_speed_eth0 == 3 ) {
    $copper_port_speed = '100 Half-Duplex';
}
else if ( $port_speed_eth0 == 4 ) {
    $copper_port_speed = '100 Full-Duplex';
}
else if ( $port_speed_eth0 == 5 ) {
    $copper_port_speed = '1000 Full';
}
else {
    $copper_port_speed = "Copper port speed could not be found.";
}

if ($en_8021x_eth0 == 1)
    $en_8021x_eth0_msg = 'Enabled';
else 
    $en_8021x_eth0_msg = 'Disabled';


if ( $port_speed_eth1 == 0 ) {
    $fiber_port_speed = 'Auto Negotiation';
}
else if ( $port_speed_eth1 == 1 ) {
    $fiber_port_speed = '10 Half-Duplex';
}
else if ( $port_speed_eth0 == 2 ) {
    $fiber_port_speed = '10 Full-Duplex';
}
else if ( $port_speed_eth1 == 3 ) {
    $fiber_port_speed = '100 Half-Duplex';
}
else if ( $port_speed_eth1 == 4 ) {
    $fiber_port_speed = '100 Full-Duplex';
}
else if ( $port_speed_eth1 == 5 ) {
    $fiber_port_speed = '1000 Full';
}
else {
    $fiber_port_speed = "Copper port speed could not be found.";
}

if ($en_8021x_eth1 == 1)
    $en_8021x_eth1_msg = 'Enabled';
else 
    $en_8021x_eth1_msg = 'Disabled';

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>Network Copper Port</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
        	<h2 class="mb-4">Network Details</h2>
           
            <div class="card mb-4">
		        <div class="card-body">
                    <div class="form-group row">
                        <label class="col-sm-0 col-form-label"><b> Copper Port (eth0) </b></label>
                        <label class="col-sm-10 col-form-label"> </label>
		                <label class="col-sm-2 col-form-label"> Link Speed</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_port_speed; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IEEE 802.1x</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $en_8021x_eth0_msg ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Mac Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $mac_eth0 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IP Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $ip_eth0 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Default Route</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $gateway_eth0 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> DNS</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $dns_eth0 ?></label>
		            </div>
                </div>
		    </div>
            
            <div class="card mb-4">
		        <div class="card-body">
                    <div class="form-group row">
                        <label class="col-sm-0 col-form-label"><b> Fiber Port (eth1) </b></label>
                        <label class="col-sm-10 col-form-label"> </label>
		                <label class="col-sm-2 col-form-label"> Link Speed</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_port_speed; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IEEE 802.1x</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $en_8021x_eth1_msg ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Mac Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $mac_eth1 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IP Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $ip_eth1 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Default Route</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $gateway_eth1 ?></label>
                        
                        <label class="col-sm-2 col-form-label"> DNS</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $dns_eth1 ?></label>
		            </div>
                </div>
		    </div>
        </div>
    </div> 
    
    
<!-- Marty added script; must come at end of code -->
<script>
    document.getElementById('cable_eap_method').addEventListener('change', togglePhase2Auth);
    window.onload = function() {
        togglePhase2Auth();
    };
    
    function togglePhase2Auth() {
        const selectedValue = document.getElementById('cable_eap_method').value;
        const phase2AuthSelect = document.getElementById('cable_phase2_auth');
        const passphraseInput = document.getElementById('passphrase');

        // Clear all options in phase2_auth
        phase2AuthSelect.innerHTML = '';

        if (selectedValue === "TTLS") {
            // Enable and add only "MSCHAPV2", "PAP", "CHAP", "MD5" options for "TTLS"
            phase2AuthSelect.disabled = false;
            phase2AuthSelect.add(new Option("MSCHAPV2", "MSCHAPV2"));
            phase2AuthSelect.add(new Option("PAP", "PAP"));
            phase2AuthSelect.add(new Option("CHAP", "CHAP"));
            phase2AuthSelect.add(new Option("MD5", "MD5"));
            passphraseInput.disabled = false; // Keep passphrase disabled for TTLS
        } else if (selectedValue === "PEAP") {
            // Enable and add only "MSCHAPV2" and "GTC" options if "PEAP" is selected
            phase2AuthSelect.disabled = false;
            phase2AuthSelect.add(new Option("MSCHAPV2", "MSCHAPV2"));
            phase2AuthSelect.add(new Option("GTC", "GTC"));
            passphraseInput.disabled = false; // Keep passphrase disabled for PEAP
        } else if (selectedValue === "TLS") {
            // Disable phase2_auth and enable passphrase for TLS
            phase2AuthSelect.disabled = true;
            passphraseInput.disabled = true;
        } else {
            // Disable both phase2_auth and passphrase for other values
            phase2AuthSelect.disabled = true;
            passphraseInput.disabled = false;
        }
    }
</script>
<!-- end Marty added script -->    

<script>
    function toggle8021xVisibility() {
        var enable8021x = document.getElementById("enable_8021x").value;
        var copper8021x = document.getElementById("copper_8021x");
        var portconnectstatus = document.getElementById("port_connect_status");
        

        if (enable8021x == "1") {
            // Show the div if "Enable" is selected
            copper8021x.style.display = "block";
            portconnectstatus.style.display = "block";
             // Enable or disable the first select input
            document.getElementById('cable_eap_method').disabled = 0;
            document.getElementById('cable_phase2_auth').disabled = 0;
            // Enable or disable user_id and anonymous_id inputs
            document.getElementById('user_id').disabled = 0;
            //document.getElementById('anonymous_id').disabled = !isEnabled;

            // Disable the passphrase input initially
            document.getElementById('passphrase').disabled = 0;
        } else {
            // Hide the div if "Disable" is selected
            copper8021x.style.display = "none";
            portconnectstatus.style.display = "none";
            // Enable or disable the first select input
            document.getElementById('cable_eap_method').disabled = 1;
            document.getElementById('cable_phase2_auth').disabled = 1;
            // Enable or disable user_id and anonymous_id inputs
            document.getElementById('user_id').disabled = 1;
            //document.getElementById('anonymous_id').disabled = !isEnabled;

            // Disable the passphrase input initially
            document.getElementById('passphrase').disabled = 1;
        }
    }
    
    
    
    // Add event listener to call toggle8021xVisibility() when DOM content is loaded
    document.addEventListener('DOMContentLoaded', function() {
        toggle8021xVisibility(); // Ensures visibility is correct on initial load
        togglePhase2Auth();
    });

    // Add event listener for the change event on the 'enable_8021x' dropdown
    document.addEventListener('change', function(event) {
        if (event.target.id === 'enable_8021x') {
            toggle8021xVisibility(); // Calls the function when dropdown value changes
        }
    });
    
    // Function to show/hide rows based on Boot Method for copper (boot1) and fiber (boot2)
    function toggleFields() {
        // Handle Copper (boot1)
        var bootMethod1 = document.getElementById("boot").value;
        var isDHCP1 = bootMethod1 == "1";  // If 'DHCP' is selected for copper

        // Show/hide copper rows (IP Address, Subnet Mask, Default, DNS)
        document.getElementById("ip_row").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("mask_row").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("gw_row").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("dns_row").style.display = isDHCP1 ? "none" : "flex";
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
    });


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
                let statusMessage = "802.1x Security ";
                
                switch (data.port_status) {
                    case "DISCONNECTED":
                        statusMessage += "Warning: Failed to connect the network, try again!";
                        break;
                    case "CONNECTED":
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