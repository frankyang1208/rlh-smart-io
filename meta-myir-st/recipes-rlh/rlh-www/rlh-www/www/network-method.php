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


// get current values for page and CURRENT STATUS
$sql = "SELECT * FROM network FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$method = $row['method'];

if ($method == 0) {
    $check1 = 'checked="checked"';
    $check2 = '';
}
else {
    $check1 = '';
    $check2 = 'checked="checked"';
}

// get current values for page
$sql = "SELECT * FROM network FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$ip1 = $row['ip1'];
$mask1 = $row['mask1'];
$gateway1 = $row['gateway1'];
$primarydns1 = $row['primarydns1'];
$mac1 = $row['mac1'];

$ip2 = $row['ip2'];
$mask2 = $row['mask2'];
$gateway2 = $row['gateway2'];
$primarydns2 = $row['primarydns2'];
$mac2 = $row['mac2'];

?>


<?php require '_assets/includes/head-include.php'; ?>

<title>Network Config Method</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Network Configuration Method</h2>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php 
                        $success_message = $_SESSION['success_message_network'];
                        echo $success_message;
                        unset($_SESSION['success_message_network']);
                    ?>
                </p>
            </div>
            
			<div class="card mb-4">
		        <div class="card-body">
                    <!-- form -->
		            <form action="_assets/admin/admin-network-method.php"  method="post">
			            <div class="form-group row mb-0">
		                    <label for="form-check" class="col-sm-2 col-form-label">Method</label>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="radio" id="enable_ipv4" name="enable_ipv4_8021x" value="0"  <?php echo $check1; ?>>
		                            <label class="form-check-label">
		                                Configure by IPv4
		                            </label>
		                        </div>
		                    </div>
		                </div>
			            
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="radio" id="enable_8021x" name="enable_ipv4_8021x" value="1"  <?php echo $check2; ?>>
		                            <label class="form-check-label">
		                                Configure by 802.1x Security 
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
                
            <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		            Copper Port (eth0)
		        </div>
		        <div class="card-body">
                    <div class="form-group row" id="ip_row1">
		                <label class="col-sm-2 ">IP Address:</label> 
                        <label class="col-sm-10"><?php echo $ip1; ?></label>
		            </div>
                    
                    <div class="form-group row" id="mask_row1">
                        <label class="col-sm-2 ">Subnet Mask:</label> 
                        <label class="col-sm-10 "><?php echo $mask1; ?></label>
		            </div>
                    
                    <div class="form-group row" id="gw_row1">
                        <label class="col-sm-2 ">Gateway:</label> 
                        <label class="col-sm-10 "><?php echo $gateway1; ?></label>
		            </div>
			        
                    <div class="form-group row" id="pridns_row1">
                        <label class="col-sm-2 ">DNS:</label> 
                        <label class="col-sm-10 "><?php echo $primarydns1; ?></label>
		            </div>
                    
                    <div class="form-group row">
                        <label class="col-sm-2 ">Mac Address:</label> 
                        <label class="col-sm-10 "><?php echo $mac1; ?></label>
		            </div>
                </div>
            </div> 
            <div class="card mb-4">                
                <div class="card-header bg-white font-weight-bold">
		            Fiber Port (eth1)
		        </div>
                <div class="card-body">
                    <div class="form-group row" id="ip_row1">
		                <label class="col-sm-2 ">IP Address:</label> 
                        <label class="col-sm-10"><?php echo $ip2; ?></label>
		            </div>
                    
                    <div class="form-group row" id="mask_row1">
                        <label class="col-sm-2 ">Subnet Mask:</label> 
                        <label class="col-sm-10 "><?php echo $mask2; ?></label>
		            </div>
                    
                    <div class="form-group row" id="gw_row1">
                        <label class="col-sm-2 ">Gateway:</label> 
                        <label class="col-sm-10 "><?php echo $gateway2; ?></label>
		            </div>
			        
                    <div class="form-group row" id="pridns_row1">
                        <label class="col-sm-2 ">DNS:</label> 
                        <label class="col-sm-10 "><?php echo $primarydns2; ?></label>
		            </div>
                    
                    <div class="form-group row">
                        <label class="col-sm-2 ">Mac Address:</label> 
                        <label class="col-sm-10 "><?php echo $mac2; ?></label>
		            </div>
                </div>
            </div>    
        </div>
    </div>

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>