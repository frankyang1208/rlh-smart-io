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


// get current values for page (modbus table)
$sql = "SELECT * FROM modbus_conf FOR UPDATE;";
$results1 = mysqli_query($con, $sql);
$row1 = mysqli_fetch_assoc($results1);

// put sql info in variables
$enable_modbus_tcp = $row1['modbus'];
$tcp_port    = $row1['modbus_port'];

// get current values for modbus function conf (modbus table)
$sql = "SELECT * FROM modbus_func_conf FOR UPDATE;";
$results2 = mysqli_query($con, $sql);
$row2 = mysqli_fetch_assoc($results2);

    // f1
    $f1_address  = $row2['f1_addr'];
    $f1_quantity = $row2['f1_quantity'];
    if ($f1_address != '') { // not empty
        $f1_address_plc = '0' . $f1_address; // output plc
    }
    else {
        $f1_address_plc = '00000'; // output generic for plc
    }

    // f2
    $f2_address  = $row2['f2_addr'];
    $f2_quantity = $row2['f2_quantity'];
    if ($f2_address != '') { // not empty
        $f2_address_plc = '1' . $f2_address; // output plc
    }
    else {
        $f2_address_plc = '10000'; // output generic for plc
    }

    // f3
    $f3_address  = $row2['f3_addr'];
    $f3_quantity = $row2['f3_quantity'];
    if ($f3_address != '') { // not empty
        $f3_address_plc = '4' . $f3_address; // output plc
    }
    else {
        $f3_address_plc = '40000'; // output generic for plc
    }

    // f4
    $f4_address  = $row2['f4_addr'];
    $f4_quantity = $row2['f4_quantity'];
    if ($f4_address != '') { // not empty
        $f4_address_plc = '3' . $f4_address; // output plc
    }
    else {
        $f4_address_plc = '30000'; // output generic for plc
    }


if ($enable_modbus_tcp == 1) {
    $enable_modbus_tcp_message = 'Modbus TCP is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_modbus_tcp_message = 'Modbus TCP is not enabled';
    $checked1 = '';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Modbus TCP</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Modbus TCP</h2>
            
            <div id="error_message_modbus_tcp" class="error_message">
                <p>
                    <?php 
                        $error_message_modbus_tcp = $_SESSION['error_message_modbus_tcp'];
                        echo $error_message_modbus_tcp;
                        unset($_SESSION['error_message_modbus_tcp']);
                    ?>
                </p>
            </div>
            <div id="success_message_modbus_tcp" class="success_message">
                <p>
                    <?php 
                        $success_message_modbus_tcp = $_SESSION['success_message_modbus_tcp'];
                        echo $success_message_modbus_tcp;
                        unset($_SESSION['success_message_modbus_tcp']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
                    
                    <p><strong>Current Status: </strong><?php echo $enable_modbus_tcp_message; ?></p>
                    <hr>
                    
		            <form action="_assets/admin/admin-modbus-tcp.php"  method="post">
			            
                        <!-- first section -->
			            <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="modbus_tcp_enable" name="modbus_tcp_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="modbus_tcp_enable">
		                                Enable Modbus TCP
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="modbus_tcp_port" class="col-sm-2 col-form-label">TCP Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_tcp_port" name="modbus_tcp_port" value="<?php echo $tcp_port; ?>" min="0" max="9998">
		                    </div>
		                </div>
		                
		                <hr>
		                
                        <!-- second section -->
		                <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Function 01 Coil Status (0x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="modbus_f1_addr" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f1_addr" name="modbus_f1_addr" value="<?php echo $f1_address; ?>" min="0" max="9998"> (PLC address: <?php echo $f1_address_plc; ?>)
		                    </div>
		                </div>
				        <div class="form-group row">
		                    <label for="modbus_f1_quantity" class="col-sm-2 col-form-label">Quantity :</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f1_quantity" name="modbus_f1_quantity" value="<?php echo $f1_quantity; ?>" min="1" max="8">
		                    </div>
		                </div>
						
				<hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Function 02 Input Status (1x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="modbus_f2_addr" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f2_addr" name="modbus_f2_addr" value="<?php echo $f2_address; ?>" min="0" max="9998"> (PLC address: <?php echo $f2_address_plc; ?>)
		                    </div>
		                </div>
				        <div class="form-group row">
		                    <label for="modbus_f2_quantity" class="col-sm-2 col-form-label">Quantity :</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f2_quantity" name="modbus_f2_quantity" value="<?php echo $f2_quantity; ?>" min="1" max="8">
		                    </div>
		                </div>
                        
                                <hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Function 03 Holding Registers (4x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="modbus_f3_addr" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f3_addr" name="modbus_f3_addr" value="<?php echo $f3_address; ?>" min="0" max="9998"> (PLC address: <?php echo $f3_address_plc; ?>)
		                    </div>
		                </div>
						<div class="form-group row">
		                    <label for="modbus_f3_quantity" class="col-sm-2 col-form-label">Quantity :</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f3_quantity" name="modbus_f3_quantity" value="<?php echo $f3_quantity; ?>" min="1" max="8">
		                    </div>
		                </div>
                        
                                <hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Function 04 Input Registers (3x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="modbus_f4_addr" class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f4_addr" name="modbus_f4_addr" value="<?php echo $f4_address; ?>" min="0" max="9998"> (PLC address: <?php echo $f4_address_plc; ?>)
		                    </div>
		                </div>
				        <div class="form-group row">
		                    <label for="modbus_f4_quantity" class="col-sm-2 col-form-label">Quantity :</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f4_quantity" name="modbus_f4_quantity" value="<?php echo $f4_quantity; ?>" min="1" max="8">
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

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>
