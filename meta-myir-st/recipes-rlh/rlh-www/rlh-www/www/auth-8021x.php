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

$sql = "SELECT * FROM auth_8021x FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$enable         = $row['enable'];
$port1          = $row['port1'];
$eap            = $row['eap'];
$inner_auth     = $row['inner_auth'];
$user_id        = $row['user_id'];
$user_password  = $row['user_password'];
$anonymous_id   = $row['anonymous_id'];
$port2          = $row['port2'];
//$connect_status = $row['status'];

$con->close(); //close the mysql

$chosen2 = $chosen3 = $chosen4 = $chosen5 = $chosen6 = '';
switch ($eap) {
    case 'TLS':   $chosen2 = 'selected="selected"'; break;
    case 'TTLS':  $chosen3 = 'selected="selected"'; break;
    case 'PEAP':  $chosen4 = 'selected="selected"'; break;
    case 'MD5':   $chosen5 = 'selected="selected"'; break;
    case 'LEAP':  $chosen6 = 'selected="selected"'; break;
}

$chosen7 = $chosen8 = $chosen9 = $chosen10 = $chosen11 = '';
switch ($inner_auth) {
    case 'MSCHAPV2': $chosen7 = 'selected="selected"'; break;
    case 'PAP':      $chosen8 = 'selected="selected"'; break;
    case 'CHAP':     $chosen9 = 'selected="selected"'; break;
    case 'GTC':      $chosen10 = 'selected="selected"'; break;
    case 'MD5':      $chosen11 = 'selected="selected"'; break;
}

//$checked1 = ($status == 1) ? 'checked="checked"' : '';
//$checked2 = ($status == 0) ? 'checked="checked"' : '';

$check21 = ($enable == 1) ? 'checked="checked"' : '';
$check23 = ($port1 == 1)  ? 'checked="checked"' : '';
$check24 = ($port2 == 1)  ? 'checked="checked"' : '';

?>


<?php require '_assets/includes/head-include.php'; ?>

<title>Wired 802.1x Authentication</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Wired 802.1x Security</h2>
            <div id="port1_connect_status" class="error_message">
            </div>
            <div id="port2_connect_status" class="error_message">
            </div>
            <div id="success_message_wap" class="success_message">
                <p>
                    <?php 
                        $success_message_8021x = $_SESSION['success_message_8021x'];
                        echo $success_message_8021x;
                        unset($_SESSION['success_message_8021x']);
                    ?>
                </p>
            </div>
            
            <form action="_assets/admin/admin-auth-8021x.php"  method="post">

            <div class="card mb-4">
                <div class="card-body">
                       <div class="form-group row">
                            <div class="col-sm-2">
                               <label> Wired 802.1x</label> 
                            </div>
		                    <div class="col-sm-10">
                                <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="enable_8021x" name="enable_8021x" <?php echo $check21; ?>>
		                            <label class="form-check-label" for="enable_8021x_1">
		                                Enable 802.1x Security
		                            </label>
		                        </div> 
		                    </div>
		                </div>
                
                
                        <div class="form-group row">
                            <div class="col-sm-2">
                               <label> Select Port</label> 
                            </div>
		                    <div class="col-sm-10">
                                <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="copper_port" name="wired_port_8021x" disabled <?php echo $check23; ?>>
		                            <label class="form-check-label">
		                                Wired Copper Port
		                            </label>

		                        </div> 
                                
                                <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="fiber_port" name="fiber_port_8021x" disabled <?php echo $check24; ?>>
		                            <label class="form-check-label">
		                                Wired Fiber Port 
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        
                        <div class="form-group row">
		                    <label for="cable_eap_method" class="col-sm-2 col-form-label"> Authentication:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_eap_method" name="cable_eap_method" onchange="togglePhase2Auth()" disabled>
                                        <option id="eap_method_type_cable_0" value="TLS"  <?php echo $chosen2; ?>>TLS</option>
                                        <option id="eap_method_type_cable_1" value="TTLS" <?php echo $chosen3; ?>>TTLS (Tunnelled TLS)</option>
                                        <option id="eap_method_type_cable_2" value="PEAP" <?php echo $chosen4; ?>>PEAP (Protected EAP)</option>
                                        <option id="eap_method_type_cable_3" value="MD5"  <?php echo $chosen5; ?>>MD5</option>
                                        <option id="eap_method_type_cable_4" value="LEAP" <?php echo $chosen6; ?>>LEAP</option>
                                </select>
                            </div>
		                </div>
                            
                        <div class="form-group row">
		                    <label for="cable_phase2_auth" class="col-sm-2 col-form-label"> Phase 2 Auth (Inner Auth):</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_phase2_auth" name="cable_phase2_auth" disabled>
                                        <option id="phase2-auth_cable_0" value="MSCHAPV2"  <?php echo $chosen7; ?>>MSCHAPV2</option>
                                        <option id="phase2-auth_cable_3" value="GTC"       <?php echo $chosen10; ?>>GTC</option>
                                        <option id="phase2-auth_cable_1" value="PAP"       <?php echo $chosen8; ?>>PAP</option>
                                        <option id="phase2-auth_cable_2" value="CHAP"      <?php echo $chosen9; ?>>CHAP</option>
                                        <option id="phase2-auth_cable_4" value="MD5"       <?php echo $chosen11; ?>>MD5</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="user_id" class="col-sm-2 col-form-label">Identity</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="user_id" name="user_id" value="<?php echo $user_id; ?>" maxlength="49" disabled required>
		                    </div>
		                </div>
                        <!--
                        <div class="form-group row">
		                    <label for="user_id" class="col-sm-2 col-form-label">Anonymous ID</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="anonymous_id" name="anonymous_id" value="<?php echo $anonymous_id; ?>" maxlength="49" disabled required>
		                    </div>
		                </div>
                        -->
                        
                        <div class="form-group row" >
                            <label for="passphrase" class="col-sm-2 col-form-label">Password</label>
                            <div class="col-sm-10 input-group">
                                <input type="text" class="form-control" id="passphrase" name="passphrase" value="<?php echo $user_password; ?>" disabled required>
                            </div>
                        </div>
                       
                </div>
            </div>
            
            
            <div class="card mb-4">
                <div class="card-footer bg-white">
                    <div class="d-inline" style="margin-left: 20px;">
                        <button type="submit" id="config_button" class="btn btn-primary btn-lg" name="submit">
                           Apply
                        </button>
                    </div>
                    
                    
                </div>
		    </div> 
            
            </form>
            <!-- end form -->  
            
           
            <div class="card mb-4" id="certificates">            
                <div class="alert alert-warning alert-dismissible">
                    <a href="certificates.php" class="alert-link">Certificates >></a>
                </div> 
            </div>
        </div>
    </div>
    

<!-- Marty added script; must come at end of code -->
<script>
    document.getElementById('enable_8021x').addEventListener('change', toggleFields);
    //document.getElementById('disable_8021x').addEventListener('change', toggleFields);
    document.getElementById('cable_eap_method').addEventListener('change', togglePhase2Auth);

    // Run toggleFields on page load to initialize the form state
    //window.onload = toggleFields;
    // Run togglePhase2Auth when the window loads
    window.onload = function() {
        toggleFields();
        togglePhase2Auth();
    };

    function toggleFields() {
        const isEnabled = document.getElementById('enable_8021x').checked;

        // Enable or disable the second set of radio buttons
        document.getElementById('copper_port').disabled = !isEnabled;
        document.getElementById('fiber_port').disabled = !isEnabled;

        // Enable or disable the first select input
        document.getElementById('cable_eap_method').disabled = !isEnabled;

        // Enable or disable user_id and anonymous_id inputs
        document.getElementById('user_id').disabled = !isEnabled;
        //document.getElementById('anonymous_id').disabled = !isEnabled;

        // Disable the passphrase input initially
        document.getElementById('passphrase').disabled = true;

        if (!isEnabled) {
            // Clear and reset the select and input fields if disabled
            document.getElementById('cable_eap_method').selectedIndex = -1;
            document.getElementById('cable_phase2_auth').innerHTML = '';
            document.getElementById('cable_phase2_auth').disabled = true;
            document.getElementById('user_id').value = '';
            //document.getElementById('anonymous_id').value = '';
            document.getElementById('passphrase').value = '';
        } else {
            // Reset second select input based on current selection in cable_eap_method
            togglePhase2Auth();
        }
    }

    function togglePhase2Auth() {
        const selectedValue = document.getElementById('cable_eap_method').value;
        const phase2AuthSelect = document.getElementById('cable_phase2_auth');
        const passphraseInput = document.getElementById('passphrase');

        // Clear all options in phase2_auth
        phase2AuthSelect.innerHTML = '';

        if (selectedValue === "TTLS") {
            // Enable and add only "MSCHAPV2", "PAP", "CHAP", "MD5" options for "TTLS"
            phase2AuthSelect.disabled = false;
            phase2AuthSelect.add(new Option("MSCHAPV2", "MSCHAPV2"));
            phase2AuthSelect.add(new Option("PAP", "PAP"));
            phase2AuthSelect.add(new Option("CHAP", "CHAP"));
            phase2AuthSelect.add(new Option("MD5", "MD5"));
            passphraseInput.disabled = false; // Keep passphrase disabled for TTLS
        } else if (selectedValue === "PEAP") {
            // Enable and add only "MSCHAPV2" and "GTC" options if "PEAP" is selected
            phase2AuthSelect.disabled = false;
            phase2AuthSelect.add(new Option("MSCHAPV2", "MSCHAPV2"));
            phase2AuthSelect.add(new Option("GTC", "GTC"));
            passphraseInput.disabled = false; // Keep passphrase disabled for PEAP
        } else if (selectedValue === "TLS") {
            // Disable phase2_auth and enable passphrase for TLS
            phase2AuthSelect.disabled = true;
            passphraseInput.disabled = true;
        } else {
            // Disable both phase2_auth and passphrase for other values
            phase2AuthSelect.disabled = true;
            passphraseInput.disabled = false;
        }
    }
</script>
<!-- end Marty added script -->


<script>
    // Function to fetch connection data from the database
    async function fetchData() {
        try {
            const response = await fetch('check-status.php');
            const data = await response.json();

            // Check for errors in the response
            if (data.error) {
                document.getElementById("port1_connect_status").innerHTML = data.error;
                document.getElementById("port2_connect_status").innerHTML = data.error;
            } else {
                // Update div content with fetched data
                //document.getElementById("connect_status").innerHTML = "802.1x Connection status:  " + data.status;
                // Update div content based on connection status
                let statusMessage = "Copper Port Status: ";
                
                switch (data.port1_status) {
                    case "DISCONNECTED":
                        statusMessage += "Failed to connect the network, try again!";
                        break;
                    case "CONNECTED":
                        statusMessage += "Connected and authenticated";
                        break;
                    case "ASSOCIATING":
                        statusMessage += "Attempting to associate with a network.";
                        break;  
                    case "4WAY_HANDSHAKE": 
                        statusMessage += "In the process of the 4-way WPA handshake.";
                        break;  
                    case "GROUP_HANDSHAKE":
                        statusMessage += "Group handshake in progress.";
                        break;                    
                    case "ASSOCIATED":
                        statusMessage += "Associated with a network but not yet authenticated.";
                        break;
                    default:
                        statusMessage += data.status; // for any other statuses
                }
                
                document.getElementById("port1_connect_status").innerHTML = statusMessage;
                
                let statusMessage2 = "Fiber Port Status: ";
                
                switch (data.port2_status) {
                    case "DISCONNECTED":
                        statusMessage2 += "Failed to connect the network, try again!";
                        break;
                    case "CONNECTED":
                        statusMessage2 += "Connected and authenticated";
                        break;
                    case "ASSOCIATING":
                        statusMessage2 += "Attempting to associate with a network.";
                        break;  
                    case "4WAY_HANDSHAKE": 
                        statusMessage2 += "In the process of the 4-way WPA handshake.";
                        break;  
                    case "GROUP_HANDSHAKE":
                        statusMessage2 += "Group handshake in progress.";
                        break;                    
                    case "ASSOCIATED":
                        statusMessage2 += "Associated with a network but not yet authenticated.";
                        break;
                    default:
                        statusMessage2 += data.status; // for any other statuses
                }
                
                document.getElementById("port2_connect_status").innerHTML = statusMessage2;
            }
        } catch (error) {
            console.error("Error fetching data:", error);
            document.getElementById("port1_connect_status").innerHTML = "Copper port error loading connecting data";
            document.getElementById("port2_connect_status").innerHTML = "Fiber port error loading connecting data";
        }
    }

    // Fetch data every 1 seconds
    setInterval(fetchData, 1000);

    // Initial fetch when the page loads
    fetchData();
</script>


<?php require '_assets/includes/foot-include.php'; ?>
