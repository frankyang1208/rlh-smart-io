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

// put sql info in variables
$dhcp1 = $row['dhcp1'];
$servername1 = $row['servername1'];
$ip1 = $row['ip1'];
$mask1 = $row['masklen1'];
$gateway1 = $row['gateway1'];
$primarydns1 = $row['primarydns1'];
$secondarydns1 = $row['secondarydns1'];
$mac1 = $row['mac1'];

$dhcp2 = $row['dhcp2'];
$servername2 = $row['servername2'];
$ip2 = $row['ip2'];
$mask2 = $row['masklen1'];
$gateway2 = $row['gateway2'];
$primarydns2 = $row['primarydns2'];
$secondarydns2 = $row['secondarydns2'];
$mac2 = $row['mac2'];

$port = $row['port_interface'];

if ($port == 0) {
    if ($dhcp1 == 1) { // they chose the second option last time
        $checked3 = '';
        $checked4 = 'checked="checked"';
    }
    else { // they chose the first option last time
        $checked3 = 'checked="checked"';
        $checked4 = '';
    }
}
else {
	if ($dhcp2 == 1) { // they chose the second option last time
        $checked3 = '';
        $checked4 = 'checked="checked"';
    }
    else { // they chose the first option last time
        $checked3 = 'checked="checked"';
        $checked4 = '';
    }
}

if ($port == 0) {
    $chosen1 = 'selected="selected"';
    $chosen2 = '';
}
else {
    $chosen1 = '';
    $chosen2 = 'selected="selected"';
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
                    ?>
                </p>
            </div>

		    <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		            Copper Port
		        </div>
		        
		        <div class="card-body">
				
				<div class="form-group row">
		            <label class="col-sm-2 col-form-label">Server Name:</label>
		            <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $servername1; ?>" readonly>
		            </div>
		        </div>
				
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">IP Address:</label>
		            <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $ip1; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Mask Length:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $mask1; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Default:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $gateway1; ?>" readonly>
		            </div>
		        </div>
				
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Primary DNS:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $primarydns1; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Secondary DNS:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $secondarydns1; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Mac Address:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $mac1; ?>" readonly>
		            </div>
		        </div>
		        
            </div>
		    
        </div>

		<div class="card mb-4">
            <div class="card-header bg-white font-weight-bold">
                Fiber Port
            </div>
                
                <div class="card-body">
		                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Server Name:</label>
		            <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $servername2; ?>" readonly>
		            </div>
		        </div>
				
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">IP Address:</label>
		            <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $ip2; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Mask Length:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $mask2; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Default:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $gateway2; ?>" readonly>
		            </div>
		        </div>
				
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Primary DNS:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $primarydns2; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Secondary DNS:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $secondarydns2; ?>" readonly>
		            </div>
		        </div>
                
                <div class="form-group row">
		            <label class="col-sm-2 col-form-label">Mac Address:</label>
                    <div class="col-sm-10">
		                <input type="text" class="form-control" style="pointer-events:none;" value="<?php echo $mac2; ?>" readonly>
		            </div>
		        </div>
		        
            </div>
        </div>	
        
        		
        <div class="content">
	        <!-- form -->
			<div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		            Configuration
            </div>
		        
		        <div class="card-body">
		            <form action="_assets/admin/admin-network.php"  method="post">
					    <div class="form-group row">
		                    <label for="network_configuration_port" class="col-sm-2 col-form-label">Port Interface:</label>
							<div class="col-sm-10">
		                        <select class="form-control default_select" id="network_configuration_port" name="network_configuration_port">
		                            <option id="network_configuration_port1" value="0" <?php echo $chosen1; ?>>Copper Port</option>
		                            <option id="network_configuration_port2" value="1" <?php echo $chosen2; ?>>Fiber Port</option>
		                        </select>
							</div>
		                </div>
						
		                <div class="form-group row">
		                    <label for="network_configuration_host_name" class="col-sm-2 col-form-label">Server Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="network_configuration_host_name" name="network_configuration_host_name" value="<?php if ($port == 0) echo $servername1; else echo $servername2; ?>">
		                    </div>
		                </div>
		                <fieldset class="form-group">
		                    <div class="row">
		                        <legend class="col-form-label col-sm-2 pt-0"></legend>
		                        <div class="col-sm-10">
		                            <div class="form-check">
		                                <input class="form-check-input" type="radio" name="network_radio" id="network_radio1" value="0" <?php echo $checked3; ?>>
		                                <label class="form-check-label" for="network_radio1">
		                                    Manual IP
		                                </label>
		                                <br>
		                                <label class="form-check-label" for="network_radio1">
		                                    <div class="inputs_within_radio">IP Address: <input type="text" id="network_radio1_1" class="form-control" name="network_info_1" value="<?php if ($port == 0) echo $ip1; else echo $ip2; ?>"></div>
		                                    <div class="inputs_within_radio">Subnet Mask Length: <input type="text" id="network_radio1_2" class="form-control" name="network_info_2" value="<?php if ($port == 0) echo $mask1; else echo $mask2; ?>"></div>
		                                    <div class="inputs_within_radio">Default Gateway: <input type="text" id="network_radio1_3" class="form-control" name="network_info_3" value="<?php if ($port == 0) echo $gateway1; else echo $gateway2; ?>"></div>
		                                    <div class="inputs_within_radio">Primary DNS: <input type="text" id="network_radio1_4" class="form-control" name="network_info_4" value="<?php if ($port == 0) echo $primarydns1; else echo $primarydns2;?>"></div>
		                                    <div class="inputs_within_radio">Secondary DNS: <input type="text" id="network_radio1_5" class="form-control" name="network_info_5" value="<?php if ($port == 0) echo $secondarydns1; else echo $secondarydns2;?>"></div>
		                                </label>
		                            </div>
		                            <div class="form-check">
		                                <input class="form-check-input" type="radio" name="network_radio" id="network_radio2" value="1" <?php echo $checked4; ?>>
		                                <label class="form-check-label" for="network_radio2">
		                                    DHCP Enabled
		                                </label>
		                            </div>
		                        </div>
		                    </div>
		                </fieldset>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                        
		            </form>
		        </div>
		        
		    </div>
		    <!-- end form -->
        </div>
     
        
    </div>

<?php $con->close(); ?>
        
<?php require '_assets/includes/foot-include.php'; ?>