<?php require '_assets/includes/db-connection-include.php'; ?>

<style>
    /* Existing Styles */
    
    /* Modal styles for loading */
    .modal {
        display: none; /* Hidden by default */
        position: fixed; /* Stay in place */
        z-index: 1000; /* Sit on top */
        left: 50%;
        top: 50%;
        width: 100%; /* Full width */
        height: 100%; /* Full height */
        overflow: auto; /* Enable scroll if needed */
        background-color: rgba(0,0,0,0.4); /* Black background with opacity */
        padding-top: 100px; /* Position the modal */
    }

    .modal-content {
        background-color: #fefefe;
        margin: auto; /* Center the modal */
        padding: 10px;
        border: 1px solid #888;
        width: 20%; /* Modal width */
        text-align: center;
    }

    .spinner-border {
        display: inline-block;
        width: 3rem;
        height: 3rem;
        border: 0.3em solid currentColor;
        border-right-color: transparent;
        border-radius: 50%;
        animation: spinner-border 0.75s linear infinite;
    }

    @keyframes spinner-border {
        0% { transform: rotate(0deg); }
        100% { transform: rotate(360deg); }
    }
</style>

<script>
    function togglePhase2Auth() {
        var eapMethod = document.getElementById("cable_eap_method").value;
        var phase2Auth = document.getElementById("cable_phase2_auth");
        var password = document.getElementById("passphrase");
        
        phase2Auth.disabled = !(eapMethod === "TTLS" || eapMethod === "PEAP");
        password.disabled = (eapMethod === "TLS");
    }

    function showLoading() {
        var modal = document.getElementById("loadingModal");
        modal.style.display = "block"; // Show the loading modal

        document.getElementById("config_button").disabled = true; // Disable the button
        document.getElementById("config_button").innerText = "Joining..."; // Change button text
    }

    function closeLoading() {
        var modal = document.getElementById('loadingModal');
        modal.style.display = 'none'; // Hide the loading modal
    }
    
    function resetButton() {
        document.getElementById("config_button").disabled = false; // Re-enable the button
        document.getElementById("config_button").innerText = "CONNECTED"; // Reset button text
    }

    document.addEventListener("DOMContentLoaded", function() {
        // Add event listener to the button
        document.getElementById('config_button').addEventListener('click', function(event) {
            event.preventDefault(); // Prevent the default form submission behavior

            showLoading(); // Show the loading modal

            // You can handle the form submission here (AJAX or form submit)
            // For example, using fetch to submit the form via AJAX:
            var formData = new FormData(document.querySelector('form'));

            fetch('_assets/admin/admin-auth-8021x.php', {
                method: 'POST',
                body: formData
            })
            .then(response => response.text())
            .then(data => {
                closeLoading(); // Hide loading modal
                resetButton(); // Re-enable the button and reset its text
                alert("Network joined successfully!"); // Display success message
                // Optionally, redirect the user or update the UI with new information
            })
            .catch(error => {
                closeLoading(); // Hide loading modal
                resetButton(); // Re-enable the button and reset its text
                alert("Error joining network: " + error.message); // Display error message
            });
        });
    });

    // Close the modal when clicking outside of it
    window.onclick = function(event) {
        var modal = document.getElementById("loadingModal");
        if (event.target == modal) {
            closeLoading();
        }
    }
</script>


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

$status        = $row['status'];
$port          = $row['port'];
$eap           = $row['eap'];
$inner_auth    = $row['inner_auth'];
$user_id       = $row['user_id'];
$user_password = $row['user_password'];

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

if ($status == 1) {
    $check21 = 'checked="checked"';
    $check22 = '';
}
else {
    $check21 = '';
    $check22 = 'checked="checked"';
}

if ($port == 0) {
    $check23 = 'checked="checked"';
    $check24 = '';
}
else {
    $check23 = '';
    $check24 = 'checked="checked"';
}



?>

?>

<?php require '_assets/includes/head-include.php'; ?>

<title>Wired 802.1x Authentication</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Wired IEEE 802.1x Authentication</h2>
            <div id="error_message_wap" class="error_message">
                <p>
                    <?php 
                        $error_message_8021x = $_SESSION['error_message_8021x'];
                        echo $error_message_8021x;
                    ?>
                </p>
            </div>
            <div id="success_message_wap" class="success_message">
                <p>
                    <?php 
                        $success_message_8021x = $_SESSION['success_message_8021x'];
                        echo $success_message_8021x;
                    ?>
                </p>
            </div>
            
            <form action="_assets/admin/admin-auth-8021x.php"  method="post">

            <div class="card mb-4">
                <div class="card-body">
                       <div class="form-group row">
                            <div class="col-sm-2">
                               <label> Wired 802.1x status</label> 
                            </div>
		                    <div class="col-sm-10">
                                <div class="form-check">
		                            <input class="form-check-input" type="radio" id="enable_8021x" name="8021x_status" value="1"  <?php echo $check21; ?>>
		                            <label class="form-check-label" for="enable_8021x_1">
		                                Enabled
		                            </label>
		                        </div> 
                                
                                <div class="form-check">
		                            <input class="form-check-input" type="radio" id="disable_8021x" name="8021x_status" value="0"  <?php echo $check22; ?>>
		                            <label class="form-check-label" for="enable_8021x_2">
		                                Disabled 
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
		                            <input class="form-check-input" type="radio" id="copper_port" name="port_8021x" value="0"  <?php echo $check23; ?>>
		                            <label class="form-check-label" for="port_8021x">
		                                Wired Copper Port
		                            </label>
		                        </div> 
                                
                                <div class="form-check">
		                            <input class="form-check-input" type="radio" id="fiber_port" name="port_8021x" value="1"  <?php echo $check24; ?>>
		                            <label class="form-check-label" for="port_8021x">
		                                Wired Fiber Port 
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        
                        <div class="form-group row">
		                    <label for="cable_eap_method" class="col-sm-2 col-form-label"> EAP Method:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_eap_method" name="cable_eap_method" onchange="togglePhase2Auth()">
                                        <option id="eap_method_type_cable_0" value="TLS"  <?php echo $chosen2; ?>>TLS</option>
                                        <option id="eap_method_type_cable_1" value="TTLS" <?php echo $chosen3; ?>>TTLS</option>
                                        <option id="eap_method_type_cable_2" value="PEAP" <?php echo $chosen4; ?>>PEAP</option>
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
                                        <option id="phase2-auth_cable_1" value="PAP"       <?php echo $chosen8; ?>>PAP</option>
                                        <option id="phase2-auth_cable_2" value="CHAP"      <?php echo $chosen9; ?>>CHAP</option>
                                        <option id="phase2-auth_cable_3" value="GTC"       <?php echo $chosen10; ?>>GTC</option>
                                        <option id="phase2-auth_cable_4" value="MD5"       <?php echo $chosen11; ?>>MD5</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="user_id" class="col-sm-2 col-form-label">User ID</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="user_id" name="user_id" value="<?php echo $user_id; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row" >
                            <label for="passphrase" class="col-sm-2 col-form-label">Password</label>
                            <div class="col-sm-10 input-group">
                                <input type="text" class="form-control" id="passphrase" name="passphrase" value="<?php echo $user_password; ?>" required>
                            </div>
                        </div>
                       
                </div>
            </div>
            
            
            <div class="card mb-4">
                <!--
                <div class="card-footer bg-white">
                    <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                </div>
                -->
                <div class="card-footer bg-white">
                    <div class="d-inline">
                        <button type="submit" id="save_button" class="btn btn-primary btn-md" name="submit">Save</button>
                    </div>
                    <div class="d-inline" style="margin-left: 20px;">
                        <button type="submit" id="config_button" class="btn btn-primary btn-md" name="config" onclick="showLoading()">
                           Join to the Network
                        </button>
                    </div>
                    
                    
                </div>
		    </div> 
            
            </form>
            <!-- end form -->  
            
             <!-- Loading Modal -->
            <div id="loadingModal" class="modal">
                <div class="modal-content">
                    <h3>Please wait...</h3>
                    <div class="spinner-border" role="status"></div>
                    <p>Joining the network, this may take a moment.</p>
                </div>
            </div>

            
            <div class="card mb-4" id="certificates">            
                <div class="alert alert-warning alert-dismissible">
                    <a href="certificates.php" class="alert-link">Certificates >></a>.
                </div> 
            </div>
            <!--
            <div class="card mb-4">
		        <div class="card-body">
			        <table class="display" style="width:100%">
					    <thead style="border-bottom: 1px solid black;">
							<tr>
								<th>EAP Method</th>
								<th>Inner Auth</th>
                                <th>Requires Password</th>
                                <th>Requires Certificate</th>
							</tr>
						</thead>
						<tbody>
                            <tr style="border-bottom: 1px solid black;">
                               <td>EAP-TLS</td> 
                               <td>Not applicable (Phase 2 is not needed)</td>
                               <td>No </td>
                               <td>Yes (Client and Server Certificates) </td>
                            </tr>
                            <tr style="border-bottom: 1px solid black;">
                               <td>EAP-TTLS</td> 
                               <td>PAP, CHAP, MSCHAP, MSCHAPv2</td>
                               <td>Yes (for inner authentication) </td>
                               <td>Yes (Server Certificates only) </td>
                            </tr>
                            <tr style="border-bottom: 1px solid black;">
                               <td>PEAP</td> 
                               <td>MSCHAPv2, GTC</td>
                               <td>Yes (for inner authentication) </td>
                               <td>Yes (Server Certificates only) </td>
                            </tr>
                            <tr style="border-bottom: 1px solid black;">
                               <td>EAP-MD5</td> 
                               <td>Not applicable (Phase 2 is not needed)</td>
                               <td>Yes </td>
                               <td>No (no certificates)</td>
                            </tr>
                            <tr style="border-bottom: 1px solid black;">
                               <td>LEAP</td> 
                               <td>Not applicable (Phase 2 is not needed)</td>
                               <td>Yes </td>
                               <td>No (no certificates)</td>
                            </tr>
						</tbody>
					</table>
		        </div>
		    </div>
            -->
            
                      
        </div>
    </div>
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
