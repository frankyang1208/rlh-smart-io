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
$sql = "SELECT speed1,speed2 FROM network FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$copper_port_speed = $row['speed1'];

if ( $copper_port_speed == 0 ) {
    $copper_port_speed = 'Auto Negotiation';
	$chosen0 = 'selected="selected"';
	$chosen1 = '';
	$chosen2 = '';
	$chosen3 = '';
	$chosen4 = '';
	$chosen5 = '';
}
else if ( $copper_port_speed == 1 ) {
    $copper_port_speed = '10 Half-Duplex';
	$chosen0 = '';
	$chosen1 = 'selected="selected"';
	$chosen2 = '';
	$chosen3 = '';
	$chosen4 = '';
	$chosen5 = '';
}
else if ( $copper_port_speed == 2 ) {
    $copper_port_speed = '10 Full-Duplex';
	$chosen0 = '';
	$chosen1 = '';
	$chosen2 = 'selected="selected"';
	$chosen3 = '';
	$chosen4 = '';
	$chosen5 = '';
}
else if ( $copper_port_speed == 3 ) {
    $copper_port_speed = '100 Half-Duplex';
	$chosen0 = '';
	$chosen1 = '';
	$chosen2 = '';
	$chosen3 = 'selected="selected"';
	$chosen4 = '';
	$chosen5 = '';	
}
else if ( $copper_port_speed == 4 ) {
    $copper_port_speed = '100 Full-Duplex';
	$chosen0 = '';
	$chosen1 = '';
	$chosen2 = '';
	$chosen3 = '';
	$chosen4 = 'selected="selected"';
	$chosen5 = '';	
}
else if ( $copper_port_speed == 5 ) {
    $copper_port_speed = '1000 Full';
	$chosen0 = '';
	$chosen1 = '';
	$chosen2 = '';
	$chosen3 = '';
	$chosen4 = '';
	$chosen5 = 'selected="selected"';
}
else {
    $copper_port_speed = "Copper port speed could not be found.";
}

// put sql info in variables
$fiber_port_speed = $row['speed2'];

if ( $fiber_port_speed == 0 ) {
    $fiber_port_speed = 'Auto Negotiation';
	$chosen10 = 'selected="selected"';
	$chosen11 = '';
	$chosen12 = '';
	$chosen13 = '';
	$chosen14 = '';
	$chosen15 = '';
}
else if ( $fiber_port_speed == 1 ) {
    $fiber_port_speed = '10 Half-Duplex';
	$chosen10 = '';
	$chosen11 = 'selected="selected"';
	$chosen12 = '';
	$chosen13 = '';
	$chosen14 = '';
	$chosen15 = '';
}
else if ( $fiber_port_speed == 2 ) {
    $fiber_port_speed = '10 Full-Duplex';
	$chosen10 = '';
	$chosen11 = '';
	$chosen12 = 'selected="selected"';
	$chosen13 = '';
	$chosen14 = '';
	$chosen15 = '';
}
else if ( $fiber_port_speed == 3 ) {
    $fiber_port_speed = '100 Half-Duplex';
	$chosen10 = '';
	$chosen11 = '';
	$chosen12 = '';
	$chosen13 = 'selected="selected"';
	$chosen14 = '';
	$chosen15 = '';	
}
else if ( $fiber_port_speed == 4 ) {
    $fiber_port_speed = '100 Full-Duplex';
	$chosen10 = '';
	$chosen11 = '';
	$chosen12 = '';
	$chosen13 = '';
	$chosen14 = 'selected="selected"';
	$chosen15 = '';	
}
else if ( $fiber_port_speed == 5 ) {
    $fiber_port_speed = '1000 Full';
	$chosen10 = '';
	$chosen11 = '';
	$chosen12 = '';
	$chosen13 = '';
	$chosen14 = '';
	$chosen15 = 'selected="selected"';
}
else {
    $fiber_port_speed = "Fiber port speed could not be found.";
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Ports Speed</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Ports Speed</h2>
            
		    <!-- form -->
		    <div class="card mb-4">
		        <div class="card-body">
                    
                    <p><strong>Copper Port Current Status: </strong><?php echo $copper_port_speed; ?></p>
					<p><strong>Fiber Port Current Status: </strong><?php echo $fiber_port_speed; ?></p>
                    <hr>
					
		            <form action="_assets/admin/admin-ethernet-port-speed.php"  method="post">
					    <div class="form-group row">
		                    <label for="copper_port_speed_select" class="col-sm-2 col-form-label">Copper Port:</label>
		                    <select class="form-control default_select" id="copper_port_speed_select" name="copper_port_speed_select">
		                        <option id="copper_port_speed_select0" value="0" <?php echo $chosen0; ?>>Auto Negotiation</option>
		                        <option id="copper_port_speed_select1" value="1" <?php echo $chosen1; ?>>10 Half-Duplex</option>
								<option id="copper_port_speed_select2" value="2" <?php echo $chosen2; ?>>10 Full-Duplex</option>
								<option id="copper_port_speed_select3" value="3" <?php echo $chosen3; ?>>100 Half-Duplex</option>
								<option id="copper_port_speed_select4" value="4" <?php echo $chosen4; ?>>100 Full-Duplex</option>
								<option id="copper_port_speed_select5" value="5" <?php echo $chosen5; ?>>1000 Full</option>
		                    </select>
		                </div>
					
					    <br>
		                <div class="form-group row">
		                    <label for="fiber_port_speed_select" class="col-sm-2 col-form-label">Fiber Port:</label>
		                    <select class="form-control default_select" id="fiber_port_speed_select" name="fiber_port_speed_select">
		                        <option id="fiber_port_speed_select0" value="0" <?php echo $chosen10; ?>>Auto Negotiation</option>
		                        <option id="fiber_port_speed_select1" value="1" <?php echo $chosen11; ?>>10 Half-Duplex</option>
								<option id="fiber_port_speed_select2" value="2" <?php echo $chosen12; ?>>10 Full-Duplex</option>
								<option id="fiber_port_speed_select3" value="3" <?php echo $chosen13; ?>>100 Half-Duplex</option>
								<option id="fiber_port_speed_select4" value="4" <?php echo $chosen14; ?>>100 Full-Duplex</option>
								<option id="fiber_port_speed_select5" value="5" <?php echo $chosen15; ?>>1000 Full</option>
		                    </select>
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

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>