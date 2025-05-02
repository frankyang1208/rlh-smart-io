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

$query1 = "SELECT * FROM mqtt_broker";
$results1 = mysqli_query($con, $query1);
$row1 = mysqli_fetch_assoc($results1);
// put sql info in variables
$enable    = $row1['enable_broker'];
$port      = $row1['port']; 
$max_connections = $row1['max_connections']; 
$allow_anonymous     = $row1['allow_anonymous']; 
$username  = $row1['username'];
$password  = $row1['password'];
$tls       = $row1['enable_mqtt_tls'];


$checked1 = ($enable == 1) ? 'checked="checked"' : '';
$checked2 = ($allow_anonymous == 1) ? 'checked="checked"' : '';
$checked3 = ($tls == 1) ? 'checked="checked"' : '';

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
    $server_certs_presence = statusMessage('/etc/ssl/mqtt/certs/broker-server.crt', 'server certificate');
    $server_key_presence = statusMessage('/etc/ssl/mqtt/certs/server.key', 'server key');
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>MQTT Broker</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">MQTT Broker </h2>
            <div id="error_message_mqtt_broker" class="error_message">
                <p>
                    <?php 
                        $error_message_mqtt_broker = $_SESSION['error_message'];
                        echo $error_message_mqtt_broker;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_broker" class="success_message">
                <p>
                    <?php 
                        $success_message_mqtt_broker = $_SESSION['success_message'];
                        echo $success_message_mqtt_broker;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-mqtt-broker.php"  method="post">
                        <!-- first section -->
			            <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_broker_enable" name="mqtt_broker_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable MQTT Broker 
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Listener Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="mqtt_broker_port" name="mqtt_broker_port" value="<?php echo $port; ?>" min="0" max="65535">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Max Connections</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="mqtt_max_connections" name="mqtt_max_connections" value="<?php echo $max_connections; ?>" min="0" max="65535">
		                    </div>
		                </div>
                        <hr>
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_login" name="mqtt_login" <?php echo $checked2; ?>>
		                            <label class="form-check-label">
		                                Allow Anonymous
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
                                <div class="col-sm-2"><label>CA Certificate:</label> </div>
                                <div class="col-sm-10"><label> <?php echo $ca_crt_presence; ?> </label> </div>
                            
                                <div class="col-sm-2"><label>Server Certificate:</label> </div>
                                <div class="col-sm-10"><label> <?php echo $server_certs_presence; ?> </label> </div>
                                
                                <div class="col-sm-2"><label>Server Key:</label> </div>
                                <div class="col-sm-10"><label> <?php echo $server_key_presence; ?> </label> </div>
                                
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10 alert alert-warning alert-dismissible" style="max-width: 800px;">
                                    For self-signed certificates, the MQTT broker's certificate must include the broker's IP in the SAN field.  
                                    Download <code>ca.crt/ca.key/server.cnf</code> from the  
                                    <a href="certificates.php" class="alert-link">Certificates Page</a>  
                                    and generate <code>server.crt</code> using the <a href="#" id="toggleCommands" class="alert-link">following commands</a>:  
                                    <pre id="commandBlock" style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9; display: none;">openssl genrsa -out server.key 2048 <br>openssl req -new -sha256 -key server.key -out server.csr -config server.cnf <br>openssl x509 -req -days 36500 -sha256 -CA ca.crt -CAkey ca.key -CAserial ca.srl -CAcreateserial -in server.csr -out server.crt -extensions req_ext -extfile server.cnf</pre>
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div>
                            </div>    
                        </div>
                        
                        <hr>
						
		                					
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
document.addEventListener("DOMContentLoaded", function () {
    var checkbox = document.getElementById("mqtt_login");
    var loginDiv = document.getElementById("login");

    function toggleLoginDiv() {
        loginDiv.style.display = checkbox.checked ? "none" : "block" ;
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
        const mqtBrokerEnable         = document.getElementById('mqtt_broker_enable');
        const mqttmaxconnections    = document.getElementById('mqtt_max_connections');
        const mqttbrokerport           = document.getElementById('mqtt_broker_port');
        const mqttlogin             = document.getElementById('mqtt_login');
        const loginusername         = document.getElementById('login_username');
        const loginpassword         = document.getElementById('login_password');
        const mqtttlsenable         = document.getElementById('mqtt_tls_enable');
        
        function toggleSelect() {
            mqttbrokerport.disabled   = !mqtBrokerEnable.checked;
            mqttmaxconnections.disabled   = !mqtBrokerEnable.checked;
            mqttlogin.disabled     = !mqtBrokerEnable.checked;
            loginusername.disabled = !mqtBrokerEnable.checked;
            loginpassword.disabled = !mqtBrokerEnable.checked;
            mqtttlsenable.disabled = !mqtBrokerEnable.checked; 
        }
        
        // Add event listeners to all radio buttons
        mqtBrokerEnable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>
