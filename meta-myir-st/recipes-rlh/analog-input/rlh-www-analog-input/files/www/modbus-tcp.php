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
$row = mysqli_fetch_assoc($results1);

// put sql info in variables
$enable_modbus_tcp = $row['modbus'];
$tcp_port    = $row['modbus_port'];

// get current values for modbus function conf (modbus table)
$holding_reg_address  = $row['holding_reg'];
if ($holding_reg_address != '') { // not empty
    $holding_reg_address_plc = formatPLCNumber(3,$holding_reg_address);
}
else {
    $holding_reg_address_plc = '40001'; // output generic for plc
}

$input_reg_address  = $row['input_reg'];
if ($input_reg_address != '') { // not empty
    $input_reg_address_plc = formatPLCNumber(4,$input_reg_address);
}
else {
    $input_reg_address_plc = '30001'; // output generic for plc
}

$format  = $row['display_format'];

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
                <a href="manual.php?page=modbus.html" class="btn btn-sm btn-outline-info ml-2">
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
                        <br>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Display Format </label>
		                    <div class="col-sm-10">
		                        <select class="form-control default_select" id="display_select" name="display_select">
		                            <option id="display_select_0" value="0" <?php if ($format == 0) echo 'selected'; ?>>32 Bit Float Big-endian</option>
                                    <option id="display_select_1" value="1" <?php if ($format == 1) echo 'selected'; ?>>32 Bit Float Big-endian byte swap</option>
                                    <option id="display_select_2" value="2" <?php if ($format == 2) echo 'selected'; ?>>32 Bit Float Little-endian</option>
                                    <option id="display_select_3" value="3" <?php if ($format == 3) echo 'selected'; ?>>32 Bit Float Little-endian byte swap</option>
		                        </select>
		                    </div>
		                </div>
                        <br>
                        <hr>
				        <div class="form-group row"> <!-- title row -->
			                <div class="col-sm-12">
				                <h5 class="bold">Holding Registers Configuration (4x)</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Address:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="modbus_holding_reg_address" name="modbus_holding_reg_address" value="<?php echo $holding_reg_address; ?>" min="0" max="500">(PLC address: <?php echo $holding_reg_address_plc; ?>)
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
		                        <input type="number" class="form-control" id="modbus_input_reg_address" name="modbus_input_reg_address" value="<?php echo $input_reg_address; ?>" min="0" max="500">(PLC address: <?php echo $input_reg_address_plc; ?>)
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
    const modbusF3addr = document.getElementById('modbus_holding_reg_address');
    const modbusF4addr = document.getElementById('modbus_input_reg_address');
    const displayselect = document.getElementById('display_select');

    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        modbusTcpport.disabled = !modbusTcpenable.checked;
        modbusF3addr.disabled = !modbusTcpenable.checked;
        modbusF4addr.disabled = !modbusTcpenable.checked;
        displayselect.disabled = !modbusTcpenable.checked;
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
