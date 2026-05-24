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

// Get online subscriber count for badge
$subscriber_count_query = "SELECT COUNT(*) as count FROM mqtt_publisher_status WHERE status = 'online'";
$subscriber_count_result = mysqli_query($con, $subscriber_count_query);
$subscriber_count = mysqli_fetch_assoc($subscriber_count_result)['count'] ?? 0;

// Fetch all allowed IPs from the database
$query = "SELECT ip FROM sub_allowed_ip";
$result = mysqli_query($con, $query);
$allowed_ips = [];
if ($result) {
    while ($row = mysqli_fetch_assoc($result)) {
        $allowed_ips[] = $row['ip'];
    }
} else {
    // Debugging: Check if query executed successfully
    echo "Error fetching data from allowed_ip table: " . mysqli_error($con);
}

$query1 = "SELECT * FROM mqtt_sub_conf";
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
//$msg       = $row1['msg'];
$connection= $row1['connection'];

$checked1 = ($enable == 1) ? 'checked="checked"' : '';
$checked2 = ($login == 1) ? 'checked="checked"' : '';
$checked3 = ($tls == 1) ? 'checked="checked"' : '';

$chosen4 = $chosen5 = $chosen6 = '';
switch ($qos) {
    case 0:  $chosen4 = 'selected="selected"'; break;
    case 1:  $chosen5 = 'selected="selected"'; break;
    case 2:  $chosen6 = 'selected="selected"'; break;
}

//$chosen7 = $chosen8 = '';
//switch ($msg) {
//    case 0:  $chosen7 = 'selected="selected"'; break;
//    case 1:  $chosen8 = 'selected="selected"'; break;
//}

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
    //$client_certs_presence = statusMessage('/etc/ssl/mqtt/certs/client.crt', 'Client certificate');
    //$client_key_presence = statusMessage('/etc/ssl/mqtt/certs/client.key', 'Client key');
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>MQTT Subscriber</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <div class="d-flex justify-content-between align-items-center mb-4">
                <h2 class="mb-0">MQTT Subscriber</h2>
                <!--
                <a href="mqtt-publisher-status.php" class="btn btn-info btn-lg">
                    <i class="fas fa-chart-line"></i> Publisher Status
                    <?php if ($subscriber_count > 0): ?>
                        <span class="badge badge-light"><?php echo $subscriber_count; ?> online</span>
                    <?php endif; ?>
                </a>
                -->
            </div>
            <!--
            <div id="connect_status" style="display: none;">
                <?php 
                    if ($connection == 1) {
                        echo '<span style="color: green;">Broker is connected.</span>';
                    } else {
                        echo '<span style="color: red;">Broker is disconnected.</span>';
                    }
                ?>
            </div>
            -->
            <div id="app_log" class="success_message" style="display: none;">
            </div>
            <div id="error_message_mqtt_sub" class="error_message">
                <p>
                    <?php 
                        $error_message_mqtt_sub = $_SESSION['error_message'];
                        echo $error_message_mqtt_sub;
                        unset($_SESSION['error_message']);
                    ?>
                </p>
            </div>
            <div id="success_message_mqtt_sub" class="success_message">
                <p>
                    <?php 
                        $success_message_mqtt_sub = $_SESSION['success_message'];
                        echo $success_message_mqtt_sub;
                        unset($_SESSION['success_message']);
                    ?>
                </p>
            </div>
            <!-- form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-mqtt-sub.php"  method="post">
                        <!-- first section -->
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="mqtt_sub_enable" name="mqtt_sub_enable" <?php echo $checked1; ?>>
                                    <label class="form-check-label">
                                        Enable MQTT Subscriber 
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
                                <input type="number" class="form-control" id="mqtt_sub_port" name="mqtt_sub_port" value="<?php echo $port; ?>" min="0" max="65535">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Subscriber Unique ID:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="client_id" name="client_id" maxlength="50" value="<?php echo $client_id; ?>" placeholder="Enter subscriber unique ID">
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
                                <input type="text" class="form-control" id="mqtt_topic" name="mqtt_topic" maxlength="90" value="<?php echo $topic; ?>" placeholder="Enter topic to subscribe">
                            </div>
                        </div>
                        
                        <!-- Format Examples Section - Fixed Alignment -->
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Accept Format</label>
                            <div class="col-sm-10">
                                <label class="col-form-label">JSON or Plain Text</label>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"></label>
                            <div class="col-sm-10">
                                <pre style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9; max-width: 800px; margin-top: 5px;">JSON Format Example：
{
    "destination": ["192.168.1.201", "192.168.1.202", "192.168.1.203"],
    "source": "192.168.1.212",
    "INPUT1": 1,
    "INPUT2": 0,
    ...
}</pre>
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label"></label>
                            <div class="col-sm-10">
                                <pre style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9; max-width: 800px; margin-top: 5px;">Plain Text Example：
destination: 192.168.1.201, 192.168.1.202, 192.168.1.203
source: 192.168.2.1
INPUT1: 1
INPUT2: 0
...</pre>
                                <small class="text-muted">The field "destination" may have 1 or more IPs</small>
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
    async function fetchLogData() {
        try {
            const response = await fetch('check-mqtt-log.php');
            const data = await response.json();

            if (data.error) {
                document.getElementById("app_log").innerHTML = `<span style="color: red;">${data.error}</span>`;
            } else {
                document.getElementById("app_log").innerHTML = `<pre style="max-width:800px; white-space:pre-wrap; word-wrap:break-word;">${data.log}</pre>`; 
            }
        } catch (error) {
            console.error("Error fetching data:", error);
            document.getElementById("app_log").innerHTML = `<span style="color: red;">Error loading log data</span>`;
        }
    }
    // Fetch data every 1 second
    setInterval(fetchLogData, 1000);

    // Initial fetch when the page loads
    fetchLogData();
</script>    
    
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
        const mqttSubEnable         = document.getElementById('mqtt_sub_enable');
        const mqttbrokeraddress     = document.getElementById('broker_address');
        const mqttsubport           = document.getElementById('mqtt_sub_port');
        const mqttlogin             = document.getElementById('mqtt_login');
        const loginusername         = document.getElementById('login_username');
        const loginpassword         = document.getElementById('login_password');
        const clientid              = document.getElementById('client_id'); 
        const mqtttlsenable         = document.getElementById('mqtt_tls_enable');
        const qoslevel              = document.getElementById('qos_level');
        const mqtttopic             = document.getElementById('mqtt_topic');
        const ipInput               = document.getElementById('ipInput');
        //const messageformat         = document.getElementById('message_format');
        //var   connection            = document.getElementById('connect_status');
        var   applog                = document.getElementById('app_log');
        
        function toggleSelect() {
            mqttbrokeraddress.disabled   = !mqttSubEnable.checked;
            mqttsubport.disabled   = !mqttSubEnable.checked;
            mqttlogin.disabled     = !mqttSubEnable.checked;
            loginusername.disabled = !mqttSubEnable.checked;
            loginpassword.disabled = !mqttSubEnable.checked;
            clientid.disabled      = !mqttSubEnable.checked;
            mqtttlsenable.disabled = !mqttSubEnable.checked; 
            qoslevel.disabled      = !mqttSubEnable.checked;
            mqtttopic.disabled     = !mqttSubEnable.checked;
            ipInput.disabled       = !mqttSubEnable.checked;
            //messageformat.disabled = !mqttSubEnable.checked; 
            if (mqttSubEnable.checked) {       
                //connection.style.display = "block"; 
                applog.style.display = "block";                 
            }
            else {
                //connection.style.display = "none";
                applog.style.display = "none";
            }
        }
        
        // Add event listeners to all radio buttons
        mqttSubEnable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>