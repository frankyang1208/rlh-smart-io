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

$query1 = "SELECT * FROM mqtt_pub_conf";
$results1 = mysqli_query($con, $query1);
$row1 = mysqli_fetch_assoc($results1);
// put sql info in variables
$enable    = $row1['enable'];
$broker    = $row1['broker'];
$port      = $row1['port']; 
$client_id = $row1['client_id']; 
$login     = $row1['login']; 
$username  = $row1['username'];
$password  = $row1['password'];
$tls       = $row1['tls'];
$qos       = $row1['qos'];
$topic     = $row1['topic'];

$checked1 = ($enable == 1) ? 'checked="checked"' : '';
$checked2 = ($login == 1) ? 'checked="checked"' : '';
$checked3 = ($tls == 1) ? 'checked="checked"' : '';

$chosen4 = $chosen5 = $chosen6 = '';
switch ($qos) {
    case 0:  $chosen4 = 'selected="selected"'; break;
    case 1:  $chosen5 = 'selected="selected"'; break;
    case 2:  $chosen6 = 'selected="selected"'; break;
}

?>

<?php
    function statusMessage($file, $name) {
        if (file_exists($file)) {
            return "<span style='color: green;'>** $name is present</span>";
        } else {
            return "<span style='color: red;'>* $name is not present</span>";
        }
    }
    
    $ca_crt_presence = statusMessage('/etc/ssl/mqtt/certs/ca.crt', 'CA certificate');
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>MQTT Publisher</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">MQTT Publisher</h2>
            
            <!-- Feature Description Box -->
            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">This service reads the device's input states (GPIO pins) and publishes them to the MQTT network with the specified topic. Subscribers on the network can receive real-time status updates of the device's inputs.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Messages are published periodically and immediately when input states change.</small></p>
            </div>
            
            <div id="error_message_mqtt_pub" class="error_message">
                <p>
                    <?php 
                        $error_message_mqtt_pub = $_SESSION['error_message'];
                        echo $error_message_mqtt_pub;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_pub" class="success_message">
                <p>
                    <?php 
                        $success_message_mqtt_pub = $_SESSION['success_message'];
                        echo $success_message_mqtt_pub;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-mqtt-pub.php"  method="post">
                        <!-- first section -->
			            <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_pub_enable" name="mqtt_pub_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable MQTT Publisher 
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Broker IP:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="broker_address" name="broker_address" value="<?php echo $broker; ?>" maxlength="50">
                                <small id="ip_error" class="text-danger" style="display:none;">Please enter a valid IP address.</small>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="mqtt_pub_port" name="mqtt_pub_port" value="<?php echo $port; ?>" min="0" max="65535">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Publisher Unique ID:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="client_id" name="client_id" maxlength="50" value="<?php echo $client_id; ?>" placeholder="Enter publisher unique ID">
		                    </div>
		                </div>
                        <hr>                        
                        
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_login" name="mqtt_login" <?php echo $checked2; ?>>
		                            <label class="form-check-label">
		                                Login Broker 
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
                        <div id="login">
		                    <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Username:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="login_username" name="login_username" maxlength="50" value="<?php echo $username; ?>" placeholder="Enter username">
		                        </div>
		                    </div>
                            
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label">Password:</label>
		                        <div class="col-sm-10">
		                            <input type="text" class="form-control" id="login_password" name="login_password" maxlength="240" value="<?php echo $password; ?>" placeholder="Enter Password">
		                        </div>
		                    </div>
						</div>
				        <hr>
                        
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_tls_enable" name="mqtt_tls_enable" <?php echo $checked3; ?>>
		                            <label class="form-check-label">
		                                Enable MQTT TLS 
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        <div id="certificate">
                            <div class="form-group row mb-0">
                                <div class="col-sm-2"> <label>CA Certificate:</label> </div>
                                <div class="col-sm-10"> <label> <?php echo $ca_crt_presence; ?> </label> </div>
                            
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10 alert alert-warning alert-dismissible" style="max-width: 800px;">
                                    For self-signed certificates, the MQTT broker's certificate must include the broker's IP in the SAN field.  
                                    Download <code>ca.crt/ca.key/broker-server.cnf</code> from the  
                                    <a href="certificates.php" class="alert-link">Certificates Page</a>  
                                    and generate <code>server.crt</code> using the <a href="#" id="toggleCommands" class="alert-link">following commands</a>:  
                                    <pre id="commandBlock" style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9; display: none;">openssl genrsa -out server.key 2048 <br>openssl req -new -sha256 -key server.key -out server.csr -config server.cnf <br>openssl x509 -req -days 36500 -sha256 -CA ca.crt -CAkey ca.key -CAserial ca.srl -CAcreateserial -in server.csr -out server.crt -extensions req_ext -extfile broker-server.cnf</pre>
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div> 
                            </div>    
                        </div>
                        
                        <hr>
						
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">QoS Level:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="qos_level" name="qos_level">
                                    <option id="qos_level_0" value="0" <?php echo $chosen4; ?>>QoS 0 (At most once)</option>
                                    <option id="qos_level_1" value="1" <?php echo $chosen5; ?>>QoS 1 (At least once) </option>
                                    <option id="qos_level_2" value="2" <?php echo $chosen6; ?>>QoS 2 (Exactly once)</option>
                                </select>
		                    </div>
		                </div>
						
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Topic:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="mqtt_topic" name="mqtt_topic" maxlength="90" value="<?php echo $topic; ?>" placeholder="Enter topic to publish">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Message Format:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" value="JSON (Fixed Format)" readonly disabled>
                                <small class="form-text text-muted">Messages are published in JSON format with 'from', 'status', and 'mask' fields</small>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2"></label>
		                    <div class="col-sm-10" style="max-width: 800px;">
                                <label>Example Format:</label>
                                <pre id="formatExample" style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9;">{
  "from": "192.168.1.212",
  "status": "10101010001",
  "mask": "10101111111"
}</pre>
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
    document.getElementById('broker_address').addEventListener('input', function() {
        const brokerAddress = document.getElementById('broker_address').value;
        const ipError = document.getElementById('ip_error');
        
        // Regular expression for validating an IP address
        const ipPattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;

        // Check if the input matches the IP address pattern
        if (ipPattern.test(brokerAddress)) {
            ipError.style.display = 'none';  // Hide the error message if valid
        } else {
            ipError.style.display = 'block'; // Show the error message if invalid
        }
    });
</script>    

<script>
document.addEventListener("DOMContentLoaded", function () {
    var checkbox = document.getElementById("mqtt_login");
    var loginDiv = document.getElementById("login");

    function toggleLoginDiv() {
        loginDiv.style.display = checkbox.checked ? "block" : "none";
    }

    // Initialize the visibility based on the initial state of the checkbox
    toggleLoginDiv();

    // Add event listener to update visibility when checkbox is toggled
    checkbox.addEventListener("change", toggleLoginDiv);
});

document.getElementById("toggleCommands").addEventListener("click", function(event) {
        event.preventDefault();
        var commandBlock = document.getElementById("commandBlock");
        if (commandBlock.style.display === "none") {
            commandBlock.style.display = "block";
        } else {
            commandBlock.style.display = "none";
        }
    });
</script>

<script>
document.addEventListener("DOMContentLoaded", function () {
    var checkbox = document.getElementById("mqtt_tls_enable");
    var certificateDiv = document.getElementById("certificate");

    function toggleCertificateDiv() {
        certificateDiv.style.display = checkbox.checked ? "block" : "none";
    }

    // Initialize the visibility based on the initial state of the checkbox
    toggleCertificateDiv();

    // Add event listener to update visibility when checkbox is toggled
    checkbox.addEventListener("change", toggleCertificateDiv);
});
</script>

<script>
        const mqttPubEnable         = document.getElementById('mqtt_pub_enable');
        const mqttbrokeraddress     = document.getElementById('broker_address');
        const mqttsubport           = document.getElementById('mqtt_pub_port');
        const mqttlogin             = document.getElementById('mqtt_login');
        const loginusername         = document.getElementById('login_username');
        const loginpassword         = document.getElementById('login_password');
        const clientid              = document.getElementById('client_id'); 
        const mqtttlsenable         = document.getElementById('mqtt_tls_enable');
        const qoslevel              = document.getElementById('qos_level');
        const mqtttopic             = document.getElementById('mqtt_topic');
        
        function toggleSelect() {
            mqttbrokeraddress.disabled   = !mqttPubEnable.checked;
            mqttsubport.disabled   = !mqttPubEnable.checked;
            mqttlogin.disabled     = !mqttPubEnable.checked;
            loginusername.disabled = !mqttPubEnable.checked;
            loginpassword.disabled = !mqttPubEnable.checked;
            clientid.disabled      = !mqttPubEnable.checked;
            mqtttlsenable.disabled = !mqttPubEnable.checked; 
            qoslevel.disabled      = !mqttPubEnable.checked;
            mqtttopic.disabled     = !mqttPubEnable.checked;
        }
        
        // Add event listeners to all radio buttons
        mqttPubEnable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>