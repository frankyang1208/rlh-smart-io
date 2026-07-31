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
    switch ($type) {
        case 1:
            $prefix = '0';
            break;
        case 2:
            $prefix = '1';
            break;
        case 3:
            $prefix = '4';
            break;
        case 4:
            $prefix = '3';
            break;
        default:
            $prefix = null; // Optional: Handle unexpected $type values
            break;
    }
    
    // Determine the bit width and format the number
    if (strlen((string)$adjusted_number) <= 4) {
        $formatted_number = $prefix . str_pad($adjusted_number, 4, '0', STR_PAD_LEFT);
    } else {
        $formatted_number = $prefix . str_pad($adjusted_number, 5, '0', STR_PAD_LEFT);
    }

    return $formatted_number;
}

    // f1
    $f1_address  = $row2['f1_addr'];
    if ($f1_address != '') { // not empty
        $f1_address_plc = formatPLCNumber(1,$f1_address);
    }
    else {
        $f1_address_plc = '00001'; // output generic for plc
    }

    // f2
    $f2_address  = $row2['f2_addr'];
    if ($f2_address != '') { // not empty
        $f2_address_plc = formatPLCNumber(2,$f2_address);
    }
    else {
        $f2_address_plc = '10001'; // output generic for plc
    }

    // f3
    $f3_address  = $row2['f3_addr'];
    if ($f3_address != '') { // not empty
        $f3_address_plc = formatPLCNumber(3,$f3_address);
    }
    else {
        $f3_address_plc = '40001'; // output generic for plc
    }

    // f4
    $f4_address  = $row2['f4_addr'];
    if ($f4_address != '') { // not empty
        $f4_address_plc = formatPLCNumber(4,$f4_address);
    }
    else {
        $f4_address_plc = '30001'; // output generic for plc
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

<title>Modbus TCP Slave</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Modbus TCP Slave
            <!-- Help link to manual -->
                <a href="manual.php?page=mdobus.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            <div id="error_message_modbus_tcp" class="error_message">
                <p>
                    <?php 
                        $error_message_modbus = $_SESSION['error_message_modbus'];
                        echo $error_message_modbus;
                        unset($_SESSION['error_message_modbus']);
                    ?>
                </p>
            </div>
            <div id="success_message_modbus_tcp" class="success_message">
                <p>
                    <?php 
                        $success_message_modbus = $_SESSION['success_message_modbus'];
                        echo $success_message_modbus;
                        unset($_SESSION['success_message_modbus']);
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
		                            <label class="form-check-label">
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
                        
                        <div class="form-group row"> 
			                <div class="col-sm-12">
                                 <div class="alert alert-warning alert-dismissible">
                    	            All quantities are 8.
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                 </div>
                            </div>
                        </div>                        
                        
		                <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Coils Configuration (0x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f1_addr" name="modbus_f1_addr" value="<?php echo $f1_address; ?>" min="0" max="500">(PLC address: <?php echo $f1_address_plc; ?>)
		                    </div>
		                </div>
						
				        <hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Discrete Input Configuration (1x) </h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f2_addr" name="modbus_f2_addr" value="<?php echo $f2_address; ?>" min="0" max="500">(PLC address: <?php echo $f2_address_plc; ?>)
		                    </div>
		                </div>
				        
                        <hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Holding Registers Configuration (4x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f3_addr" name="modbus_f3_addr" value="<?php echo $f3_address; ?>" min="0" max="500">(PLC address: <?php echo $f3_address_plc; ?>)
		                    </div>
		                </div>
						
                        <hr>
						
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Input Registers Configuration (3x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_f4_addr" name="modbus_f4_addr" value="<?php echo $f4_address; ?>" min="0" max="500">(PLC address: <?php echo $f4_address_plc; ?>)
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
    const modbusF1addr = document.getElementById('modbus_f1_addr');
    const modbusF2addr = document.getElementById('modbus_f2_addr');
    const modbusF3addr = document.getElementById('modbus_f3_addr');
    const modbusF4addr = document.getElementById('modbus_f4_addr');

    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        modbusTcpport.disabled = !modbusTcpenable.checked;
        modbusF1addr.disabled = !modbusTcpenable.checked;
        modbusF2addr.disabled = !modbusTcpenable.checked;
        modbusF3addr.disabled = !modbusTcpenable.checked;
        modbusF4addr.disabled = !modbusTcpenable.checked;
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
