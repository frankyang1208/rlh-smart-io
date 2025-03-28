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
$enable = $row1['enable'];
$port = $row1['port'];
$username = $row1['username'];
$password = $row1['password'];
$tls = $row1['tls'];
$qos = $row1['qos'];
$topic = $row1['topic'];
$message_type = $row1['message_type'];

$checked1 = ($enable == 1) ? 'checked="checked"' : '';
$checked2 = ($tls == 1) ? 'checked="checked"' : '';

$chosen3 = $chosen4 = $chosen5 = '';
switch ($qos) {
    case 0:  $chosen3 = 'selected="selected"'; break;
    case 1:  $chosen4 = 'selected="selected"'; break;
    case 2:  $chosen5 = 'selected="selected"'; break;
}

$chosen6 = $chosen7 = '';
switch ($message_type) {
    case 0:  $chosen6 = 'selected="selected"'; break;
    case 1:  $chosen7 = 'selected="selected"'; break;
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
    $client_certs_presence = statusMessage('/etc/ssl/mqtt/certs/client.crt', 'Client certificate');
    $client_key_presence = statusMessage('/etc/ssl/mqtt/certs/client.key', 'Client key');
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>MQTT Subscriber</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">MQTT Subscriber </h2>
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
		                    <label class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="mqtt_sub_port" name="mqtt_sub_port" value="<?php echo $port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <hr>
                        
		                <div class="form-group row"> 
			                <div class="col-sm-12">
				                <h5 class="bold">Login MQTT Broker</h5>
			                </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Username:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="login_username" name="login_username" maxlength="19" value="<?php echo $username; ?>" placeholder="Enter username">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="login_password" name="login_password" maxlength="240" value="<?php echo $password; ?>" placeholder="Enter Password">
		                    </div>
		                </div>
						
				        <hr>
						
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="mqtt_tls_enable" name="mqtt_tls_enable" <?php echo $checked2; ?>>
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
		                    </div>
                            
                            <div class="form-group row mb-0">
		                        <div class="col-sm-2"> <label>Client Certificate:</label></div>
		                        <div class="col-sm-10"><label> <?php echo $client_certs_presence; ?> </label>  </div>
		                    </div>
                            
                            <div class="form-group row mb-0">
		                        <div class="col-sm-2"> <label>Client Key:</label></div>
		                        <div class="col-sm-10"> <label> <?php echo $client_key_presence; ?> </label></div>
		                    </div>
                            
                            <div class="alert alert-warning alert-dismissible">
                    	       One or more required certificates or the key are missing. Please upload them via the 
                               <a href="certificates.php" class="alert-link">Certificates Management Page</a>.
                               <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                            </div> 
                        </div>
                        
                        <hr>
						
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">QoS Level:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="qos_level" name="qos_level">
                                    <option id="qos_level_0" value="0" <?php echo $chosen3; ?>>QoS 0 (At most once)</option>
                                    <option id="qos_level_1" value="1" <?php echo $chosen4; ?>>QoS 1 (At least once) </option>
                                    <option id="qos_level_2" value="2" <?php echo $chosen5; ?>>QoS 2 (Exactly once)</option>
                                </select>
		                    </div>
		                </div>
						
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Topic:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="mqtt_topic" name="mqtt_topic" maxlength="90" value="<?php echo $topic; ?>" placeholder="Enter topic to subscribe">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Message Source IP Filter</label>
		                    <div class="col-sm-10 d-flex">
                                <div class="d-flex">
		                           <input type="text" class="form-control me-2" id="ipInput" placeholder="Enter IP Address">
                                   <button type="button" class="btn btn-primary" onclick="addIp()">Add</button>
                                </div>
                                
		                    </div>
		                </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2"></label>
                            <div class="col-sm-10">
                                <ul id="ipList" class="mt-2 list-unstyled">
                                    <?php 
                                    if (!empty($allowed_ips)) {
                                        foreach ($allowed_ips as $ip) {
                                            echo '<li id="ip-' . $ip . '" class="d-flex align-items-center mt-2">
                                                    <span style="margin-right: 15px; width: 150px; display: inline-block; overflow: hidden; text-overflow: ellipsis;">' . $ip . '</span>
                                                    <button type="button" class="btn btn-danger btn-sm" onclick="deleteIp(\'' . $ip . '\')">Delete</button>
                                                  </li>';
                                        }
                                    } else {
                                        echo '<li>No IPs available.</li>';
                                    }
                                    ?>
                                </ul>
                            </div>
                        </div>

                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Accepted Message Format</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="message_format" name="message_format">
                                    <option id="data_format_0" value="0" <?php echo $chosen6; ?>>JSON</option>
                                    <option id="data_format_1" value="1" <?php echo $chosen7; ?>>Plain Text </option>
                                </select>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Format Example</label>
                            <label class="col-sm-10 col-form-label">The field destination may have 1 or more IPs </label>
                            <label class="col-sm-2 col-form-label"></label>
		                    <div class="col-sm-10">
                               <pre id="formatExample" style="border: 1px solid #ccc; padding: 10px; background: #f9f9f9;"></pre>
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
    // Set the format example based on the initial value of the message format input
    document.addEventListener("DOMContentLoaded", function() {
        const format = document.getElementById("message_format").value;
        let example = "";
        
        if (format == 0) {
            example = '{\n "destination":["192.168.1.201", "192.168.1.202", "192.168.1.203"],\n  "source": "192.168.1.212",\n  "INPUT1": 1,\n  "INPUT2":0,\n ...\n}';
        } else {
            example = "destination: 192.168.1.201, 192.168.1.202, 192.168.1.203\nsource: 192.168.2.1\nINPUT1:1\nINPUT2:0\n...\n";
        }
        
        // Set the initial example text
        document.getElementById("formatExample").textContent = example;
    });

    // Update the format example when the format is changed
    document.getElementById("message_format").addEventListener("change", function() {
        const format = this.value;
        let example = "";
        
        if (format == 0) {
            example = '{\n "destination":["192.168.1.201", "192.168.1.202", "192.168.1.203"],\n  "source": "192.168.1.212",\n  "INPUT1": 1,\n  "INPUT2":0,\n ...\n}';
        } else {
            example = "destination: 192.168.1.201, 192.168.1.202, 192.168.1.203\nsource: 192.168.2.1\nINPUT1:1\nINPUT2:0\n...\n";
        }

        document.getElementById("formatExample").textContent = example;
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
        const mqttsubport           = document.getElementById('mqtt_sub_port');
        const loginusername         = document.getElementById('login_username');
        const loginpassword         = document.getElementById('login_password');
        const mqtttlsenable         = document.getElementById('mqtt_tls_enable');
        const qoslevel              = document.getElementById('qos_level');
        const mqtttopic             = document.getElementById('mqtt_topic');
        const ipInput               = document.getElementById('ipInput');
        const messageformat         = document.getElementById('message_format');
        
        function toggleSelect() {
            mqttsubport.disabled   = !mqttSubEnable.checked;
            loginusername.disabled = !mqttSubEnable.checked;
            loginpassword.disabled = !mqttSubEnable.checked;
            mqtttlsenable.disabled = !mqttSubEnable.checked; 
            qoslevel.disabled      = !mqttSubEnable.checked;
            mqtttopic.disabled     = !mqttSubEnable.checked;
            ipInput.disabled       = !mqttSubEnable.checked;
            messageformat.disabled = !mqttSubEnable.checked; 
            
        }
        // Add event listeners to all radio buttons
        mqttSubEnable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>




<script>
document.getElementById("ipInput").addEventListener("keypress", function(event) {
        if (event.key === "Enter") {
            event.preventDefault(); // Prevent form submission if inside a form
            addIp(); // Call the function that is triggered by the button
        }
    });

function isValidIp(ip) {
    // Regular expression to check for a valid IPv4 address
    var pattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
    return pattern.test(ip);
}

function addIp() {
    var ipInput = document.getElementById("ipInput");
    var ipValue = ipInput.value.trim();
    
    if (ipValue === "") {
        return; // Prevent adding empty IPs
    }
    
    // Validate the IP format
    if (!isValidIp(ipValue)) {
        alert("Error: Invalid IP address format.");
        return; // Prevent adding invalid IP
    }
    
    var ipList = document.getElementById("ipList");
    var noIpMessage = ipList.querySelector("li");
    if (noIpMessage && noIpMessage.textContent === "No IPs available.") {
        ipList.removeChild(noIpMessage); // Remove the "No IPs available" message
    }
    
    // Check if the ip already exists in the list
    var existingIps = ipList.getElementsByTagName("li");
    for (var i = 0; i < existingIps.length; i++) {
        var listItem = existingIps[i];
        if (listItem.id === "ip-" + ipValue) {
            alert("Error: IP '" + ipValue + "' already exists.");
            return; // Prevent adding duplicate ip
        }
    }

    var listItem = document.createElement("li");
    listItem.classList.add("d-flex", "align-items-center", "mt-2");
    listItem.id = "ip-" + ipValue; // Set the ID as "ip-[ip]"
    
    

    var ipSpan = document.createElement("span");
    ipSpan.textContent = ipValue;
    ipSpan.style.marginRight = "15px"; // Increased spacing between IP and Delete button
    ipSpan.style.width = "150px"; // Set width to 150px
    ipSpan.style.display = "inline-block"; // Use inline-block for the element
    ipSpan.style.overflow = "hidden"; // Hide any overflowed content
    ipSpan.style.textOverflow = "ellipsis"; // Add ellipsis if content overflows

    var deleteButton = document.createElement("button");
    deleteButton.textContent = "Delete";
    deleteButton.type = "button"; // Ensure the button is not of type "submit"
    deleteButton.classList.add("btn", "btn-danger", "btn-sm");
    deleteButton.onclick = function () {
        deleteIp(ipValue); // Pass the IP and list item to delete it from the table
    };

    listItem.appendChild(ipSpan);
    listItem.appendChild(deleteButton);
    ipList.appendChild(listItem);

    ipInput.value = ""; // Clear input field after adding

    // Send the IP to the database via AJAX
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "add_ip.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    xhr.send("ip=" + encodeURIComponent(ipValue));
}

function deleteIp(ip) {
    // Find the list item (li) for the IP
    var listItem = document.getElementById("ip-" + ip);
    
    // Send the IP to be deleted from the database via AJAX
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "delete_ip.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    xhr.onreadystatechange = function() {
        if (xhr.readyState == 4 && xhr.status == 200) {
            // If the IP is successfully deleted from the database, remove the list item
            if (listItem) {
                listItem.parentNode.removeChild(listItem);
            }

            // If the list is now empty, add the "No IPs available." message
            if (ipList.children.length === 0) {
                var noIpMessage = document.createElement("li");
                noIpMessage.textContent = "No IPs available.";
                ipList.appendChild(noIpMessage);
            }
        }
    };
    xhr.send("ip=" + encodeURIComponent(ip));
}

</script>

<?php $con->close(); ?>    
    
<?php require '_assets/includes/foot-include.php'; ?>
