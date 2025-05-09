<?php require '_assets/includes/db-connection-include.php'; ?>

<script>
    // Function to show/hide rows based on Boot Method for copper (boot1) and fiber (boot2)
    function toggleFields() {
        // Handle Copper (boot1)
        var bootMethod1 = document.getElementById("boot1").value;
        var isDHCP1 = bootMethod1 == "1";  // If 'DHCP' is selected for copper

        // Show/hide copper rows (IP Address, Subnet Mask, Default, DNS)
        document.getElementById("ip_row1").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("mask_row1").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("gw_row1").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("pridns_row1").style.display = isDHCP1 ? "none" : "flex";
        document.getElementById("secdns_row1").style.display = isDHCP1 ? "none" : "flex";

        // Handle Fiber (boot2)
        var bootMethod2 = document.getElementById("boot2").value;
        var isDHCP2 = bootMethod2 == "1";  // If 'DHCP' is selected for fiber

        // Show/hide fiber rows (IP Address, Subnet Mask, Default, DNS)
        document.getElementById("ip_row2").style.display = isDHCP2 ? "none" : "flex";
        document.getElementById("mask_row2").style.display = isDHCP2 ? "none" : "flex";
        document.getElementById("gw_row2").style.display = isDHCP2 ? "none" : "flex";
        document.getElementById("pridns_row2").style.display = isDHCP2 ? "none" : "flex";
        document.getElementById("secdns_row2").style.display = isDHCP2 ? "none" : "flex";
    }

    // Run the function on page load to set the initial state for both groups
    window.onload = toggleFields;

    // Add event listeners to update fields when Boot Method changes for both copper and fiber
    //document.getElementById("boot1").addEventListener("change", toggleFields);
    //document.getElementById("boot2").addEventListener("change", toggleFields);
    document.addEventListener("DOMContentLoaded", function () {
        // Run the function on page load to set the initial state for both groups
        toggleFields();
        
        // Add event listeners to update fields when Boot Method changes for both copper and fiber
        document.getElementById("boot1").addEventListener("change", toggleFields);
        document.getElementById("boot2").addEventListener("change", toggleFields);
        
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
            'ip1': 'eth0 IP',
            'mask1': 'eth0 mask',
            'gw1': 'eth0 gateway',
            'pridns1': 'eth0 primary DNS',
            'secdns1': 'eth0 secondary DNS',
            'ip2': 'eth1 IP',
            'mask2': 'eth1 mask',
            'gw2': 'eth1 gateway',
            'pridns2': 'eth1 primary DNS',
            'secdns2': 'eth1 secondary DNS'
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

// put sql info in variables
$hostname = $row['servername1'];

$dhcp1 = $row['dhcp1'];
$ip1 = $row['ip1'];
$mask1 = $row['mask1'];
$gateway1 = $row['gateway1'];
$primarydns1 = $row['primarydns1'];
$secondarydns1 = $row['secondarydns1'];
$mac1 = $row['mac1'];

$dhcp2 = $row['dhcp2'];
$ip2 = $row['ip2'];
$mask2 = $row['mask2'];
$gateway2 = $row['gateway2'];
$primarydns2 = $row['primarydns2'];
$secondarydns2 = $row['secondarydns2'];
$mac2 = $row['mac2'];

if ($dhcp1 == 0) { // they chose the second option last time
    $chosen1 = 'selected="selected"';
    $chosen2 = '';
}
else { // they chose the first option last time
    $chosen1 = '';
    $chosen2 = 'selected="selected"';
}

if ($dhcp2 == 0) { // they chose the second option last time
    $chosen3 = 'selected="selected"';
    $chosen4 = '';
}
else { // they chose the first option last time
    $chosen3 = '';
    $chosen4 = 'selected="selected"';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>Network</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
        	<h2 class="mb-4">Network</h2>
            
            <div id="error_message_battery_pack" class="error_message">
                <p>
                    <?php 
                        $error_message_network = $_SESSION['error_message_network'];
                        echo $error_message_network;
                    ?>
                </p>
            </div>
            <div id="success_message_network" class="success_message">
                <p>
                    <?php 
                        $success_message_network = $_SESSION['success_message_network'];
                        echo $success_message_network;
                        unset($_SESSION['success_message_network']);
                    ?>
                </p>
            </div>
            
            <form id="networkForm" action="_assets/admin/admin-network.php"  method="post">
            <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		            Web Server name or Host name
		        </div>
		        
		        <div class="card-body">
                
                <div class="form-group row" id="ip_row1">
		            <label class="col-sm-2 col-form-label">Name:</label>
		            <div class="col-sm-10">
		                <input type="text" class="form-control" id="hostname" name = "hostname" value="<?php echo $hostname; ?>" maxlength="90">
		            </div>
		        </div>
                </div>
            </div>
            
            
		    <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		            Copper Port (eth0)
		        </div>
		        
		        <div class="card-body">
                
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Boot Method</label>
                        <div class="col-sm-10">
		                    <select class="form-control default_select" id="boot1" name="boot1" onchange="toggleFields()">
		                        <option id="network_copper_boot_1" value="0" <?php echo $chosen1; ?>>Static</option>
		                        <option id="network_copper_boot_2" value="1" <?php echo $chosen2; ?>>DHCP</option>
		                    </select>
				    	</div>
		            </div>
				    
                    <div class="form-group row" id="ip_row1">
		                <label class="col-sm-2 col-form-label">IP Address:</label>
		                <div class="col-sm-10">
		                    <input type="text" class="form-control" id="ip1" name = "ip1" value="<?php echo $ip1; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="mask_row1">
		                <label class="col-sm-2 col-form-label">Subnet Mask:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mask1" name = "mask1" value="<?php echo $mask1; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="gw_row1">
		                <label class="col-sm-2 col-form-label">Gateway:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="gw1" name = "gw1" value="<?php echo $gateway1; ?>" >
		                </div>
		            </div>
				    
                    <div class="form-group row" id="pridns_row1">
		                <label class="col-sm-2 col-form-label">Primary DNS:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="pridns1" name = "pridns1" value="<?php echo $primarydns1; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="secdns_row1">
		                <label class="col-sm-2 col-form-label">Secondary DNS:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="secdns1" name = "secdns1" value="<?php echo $secondarydns1; ?>" >
		                </div>
		            </div>
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Mac Address:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mac1" name = "mac1" value="<?php echo $mac1; ?>" readonly>
		                </div>
		            </div>
                
                </div>
            </div>


		    <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
                    Fiber Port (eth1)
                </div>
                <div class="card-body">
               
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Boot Method</label>
                        <div class="col-sm-10">
		                    <select class="form-control default_select" id="boot2" name="boot2" onchange="toggleFields()">
		                        <option id="network_fiber_boot_1" value="0" <?php echo $chosen3; ?>>Static</option>
		                        <option id="network_fiber_boot_2" value="1" <?php echo $chosen4; ?>>DHCP</option>
		                    </select>
				    	</div>
		            </div>
		            
                    <div class="form-group row" id="ip_row2">
		                <label class="col-sm-2 col-form-label">IP Address:</label>
		                <div class="col-sm-10">
		                    <input type="text" class="form-control" id="ip2" name = "ip2" value="<?php echo $ip2; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="mask_row2">
		                <label class="col-sm-2 col-form-label">Subnet Mask:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mask2" name = "mask2" value="<?php echo $mask2; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="gw_row2">
		                <label class="col-sm-2 col-form-label">Gateway:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="gw2" name = "gw2" value="<?php echo $gateway2; ?>" >
		                </div>
                        
		            </div>
				    
                    <div class="form-group row" id="pridns_row2">
		                <label class="col-sm-2 col-form-label">Primary DNS:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="pridns2" name = "pridns2" value="<?php echo $primarydns2; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row" id="secdns_row2">
		                <label class="col-sm-2 col-form-label">Secondary DNS:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="secdns2" name = "secdns2" value="<?php echo $secondarydns2; ?>" >
		                </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Mac Address:</label>
                        <div class="col-sm-10">
		                    <input type="text" class="form-control" id="mac2" name = "mac2" value="<?php echo $mac2; ?>" readonly>
		                </div>
		            </div>
                </div>
            </div>	
        
            <div class="content">
                <div class="card mb-4">
                    <div class="card-footer bg-white">
                        <div class="d-inline">
                            <button type="submit" id="save_button" class="btn btn-primary btn-md" name="submit">Save</button>
                        </div>
                        <div class="d-inline" style="margin-left: 20px;">
                            <button type="submit" id="config_button" class="btn btn-primary btn-md" name="config">Config</button>
                        </div>
                        <!--
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        -->
                    </div>
                </div> 
            </div> 
            </form>        
        </div>
    </div>    

<?php $con->close(); ?>
        
<?php require '_assets/includes/foot-include.php'; ?>