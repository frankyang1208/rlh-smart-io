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
$sql = "SELECT * FROM network LIMIT 2;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$fiber_en_8021x          = $row['method'];
$fiber_ip                = $row['ip'];
$fiber_mask              = $row['mask'];
$fiber_gateway           = $row['gateway'];
$fiber_dns               = $row['dns'];
$fiber_mac               = $row['mac'];
$fiber_speed             = $row['speed'];

$row = mysqli_fetch_assoc($results);

$copper_en_8021x          = $row['method'];
$copper_dhcp              = $row['dhcp'];
$copper_ip                = $row['ip'];
$copper_mask              = $row['mask'];
$copper_gateway           = $row['gateway'];
$copper_dns               = $row['dns'];
$copper_mac               = $row['mac'];
$copper_speed             = $row['speed'];

$con->close(); //close the mysql

if ( $copper_speed == 0 ) {
    $copper_speed_options = 'Auto Negotiation';
}
else if ( $copper_speed == 1 ) {
    $copper_speed_options = '10 Half-Duplex';
}
else if ( $copper_speed == 2 ) {
    $copper_speed_options = '10 Full-Duplex';
}
else if ( $copper_speed == 3 ) {
    $copper_speed_options = '100 Half-Duplex';
}
else if ( $copper_speed == 4 ) {
    $copper_speed_options = '100 Full-Duplex';
}
else if ( $copper_speed == 5 ) {
    $copper_speed_options = '1000 Full';
}
else {
    $copper_speed_options = "Copper port speed could not be found.";
}

if ( $fiber_speed == 0 ) {
    $fiber_speed_options = 'Auto Negotiation';
}
else if ( $fiber_speed == 1 ) {
    $fiber_speed_options = '10 Half-Duplex';
}
else if ( $fiber_speed == 2 ) {
    $fiber_speed_options = '10 Full-Duplex';
}
else if ( $fiber_speed == 3 ) {
    $fiber_speed_options = '100 Half-Duplex';
}
else if ( $fiber_speed == 4 ) {
    $fiber_speed_options = '100 Full-Duplex';
}
else if ( $fiber_speed == 5 ) {
    $fiber_speed_options = '1000 Full';
}
else {
    $fiber_speed_options = "Fiber port speed could not be found.";
}

if ($fiber_en_8021x == 1)
    $fiber_en_8021x_msg = 'Enabled';
else 
    $fiber_en_8021x_msg = 'Disabled';


if ($copper_en_8021x == 1)
    $copper_en_8021x_msg = 'Enabled';
else 
    $copper_en_8021x_msg = 'Disabled';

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
                        <label class="col-sm-0 col-form-label"><b> Copper Port </b></label>
                        <label class="col-sm-10 col-form-label"> </label>
		                <label class="col-sm-2 col-form-label"> Link Speed</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_speed_options; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IEEE 802.1x</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_en_8021x_msg; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Mac Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_mac ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IP Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_ip ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Default Route</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_gateway ?></label>
                        
                        <label class="col-sm-2 col-form-label"> DNS</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $copper_dns ?></label>
		            </div>
                </div>
		    </div>
            <div class="card mb-4">
		        <div class="card-body">
                    <div class="form-group row">
                        <label class="col-sm-0 col-form-label"><b> Fiber Port </b></label>
                        <label class="col-sm-10 col-form-label"> </label>
		                <label class="col-sm-2 col-form-label"> Link Speed</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_speed_options; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IEEE 802.1x</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_en_8021x_msg; ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Mac Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_mac ?></label>
                        
                        <label class="col-sm-2 col-form-label"> IP Address</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_ip ?></label>
                        
                        <label class="col-sm-2 col-form-label"> Default Route</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_gateway ?></label>
                        
                        <label class="col-sm-2 col-form-label"> DNS</label>
                        <label class="col-sm-10 col-form-label"> <?php echo $fiber_dns ?></label>
		            </div>
                </div>
		    </div>
        </div>
    </div> 
       
<?php require '_assets/includes/foot-include.php'; ?>