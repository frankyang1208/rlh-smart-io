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
$sql = "SELECT * FROM network WHERE id=2;";
$results = mysqli_query($con, $sql);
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


if ($en_8021x_eth1 == 1)
    $en_8021x_eth1_msg = 'Enabled';
else 
    $en_8021x_eth1_msg = 'Disabled';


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
                        <label class="col-sm-0 col-form-label"><b> Copper Port (eth1) </b></label>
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
       
<?php require '_assets/includes/foot-include.php'; ?>