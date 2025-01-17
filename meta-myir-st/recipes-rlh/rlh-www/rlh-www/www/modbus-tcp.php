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
$sql = "SELECT * FROM modbus_conf;";
$results1 = mysqli_query($con, $sql);
$row1 = mysqli_fetch_assoc($results1);

// put sql info in variables
$enable_modbus_tcp = $row1['modbus'];
$tcp_port    = $row1['modbus_port'];

// get current values for modbus function conf (modbus table)
$sql = "SELECT * FROM modbus_func_conf;";
$results2 = mysqli_query($con, $sql);
$row2 = mysqli_fetch_assoc($results2);

function formatPLCNumber($type, $number) {
    // Validate input
    if (!is_numeric($number) || $number < 0) {
        throw new InvalidArgumentException('The number must be a non-negative integer.');
    }

    // Add 1 to the number
    $adjusted_number = $number + 1;

    // Determine the prefix based on the type
    $prefix = ($type == 0) ? '1' : '4';

    // Determine the bit width and format the number
    if (strlen((string)$adjusted_number) <= 4) {
        $formatted_number = $prefix . str_pad($adjusted_number, 4, '0', STR_PAD_LEFT);
    } else {
        $formatted_number = $prefix . str_pad($adjusted_number, 5, '0', STR_PAD_LEFT);
    }

    return $formatted_number;
}

    // f5
    $f5_address  = $row2['f5_addr'];
   // $f5_quantity = $row2['f5_quantity'];
    if ($f5_address != '') { // not empty
        $f5_address_plc = formatPLCNumber(0, $f5_address);
    }
    else {
        $f5_address_plc = '10001'; // output generic for plc
    }

    // f6
    $f6_address  = $row2['f6_addr'];
  //  $f6_quantity = $row2['f6_quantity'];
    if ($f6_address != '') { // not empty
        $f6_address_plc = formatPLCNumber(1, $f6_address);
    }
    else {
        $f6_address_plc = '40001'; // output generic for plc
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
		                    <label class="col-sm-2 col-form-label">TCP Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_tcp_port" name="modbus_tcp_port" value="<?php echo $tcp_port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <hr>
		                
                        <!-- second section -->
		                <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Function 5 Write Single Coil</h5>
                                <h5 class="bold">Function 15 Write Multiple Coils</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f5_addr" name="modbus_f5_addr" value="<?php echo $f5_address; ?>" min="0" max="65535"> (PLC address: <?php echo $f5_address_plc; ?>)
		                    </div>
		                </div>
                        <!--
				        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Quantity :</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f5_quantity" name="modbus_f5_quantity" value="<?php echo $f5_quantity; ?>" min="1" max="8">
		                    </div>
		                </div>
                        
				        <hr>
						
				        <div class="form-group row"> 
			                <div class="col-sm-12">
				                <h5 class="bold">Function 15 Write Multiple Coils</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f15_addr" name="modbus_f15_addr" value="<?php echo $f15_address; ?>" min="0" max="65535"> (PLC address: <?php echo $f15_address_plc; ?>)
		                    </div>
		                </div>
                       
				        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Quantity:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f15_quantity" name="modbus_f15_quantity" value="<?php echo $f15_quantity; ?>" min="1" max="8">
		                    </div>
		                </div>
                        -->
                                <hr>
				        <div class="form-group row"> 
			                <div class="col-sm-12">
				                <h5 class="bold">Function 6 Write Single Register</h5>
                                <h5 class="bold">Function 16 Write Multiple Registers</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f6_addr" name="modbus_f6_addr" value="<?php echo $f6_address; ?>" min="0" max="65535"> (PLC address: <?php echo $f6_address_plc; ?>)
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
    
    
<script>
    // Get references to all radio buttons and the select element
    const modbusTcpenable = document.getElementById('modbus_tcp_enable');
    const modbusTcpport = document.getElementById('modbus_tcp_port');
    const modbusF5addr = document.getElementById('modbus_f5_addr');
    //const modbusF5quantity = document.getElementById('modbus_f5_quantity');
    const modbusF6addr = document.getElementById('modbus_f6_addr');
    //const modbusF6quantity = document.getElementById('modbus_f6_quantity');
    //const modbusF15addr = document.getElementById('modbus_f15_addr');
    //const modbusF15quantity = document.getElementById('modbus_f15_quantity');
    //const modbusF16addr = document.getElementById('modbus_f16_addr');
    //const modbusF16quantity = document.getElementById('modbus_f16_quantity');

    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        modbusTcpport.disabled = !modbusTcpenable.checked;
        modbusF5addr.disabled = !modbusTcpenable.checked;
       // modbusF5quantity.disabled = !modbusTcpenable.checked;
        modbusF6addr.disabled = !modbusTcpenable.checked;
        //modbusF6quantity.disabled = !modbusTcpenable.checked;
        //modbusF15addr.disabled = !modbusTcpenable.checked;
        //modbusF15quantity.disabled = !modbusTcpenable.checked;
        //modbusF16addr.disabled = !modbusTcpenable.checked;
        //modbusF16quantity.disabled = !modbusTcpenable.checked;
    }

    // Add event listeners to all radio buttons
    modbusTcpenable.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>    

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>
