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


// get current values for page
$sql = "SELECT * FROM dnp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_dnp_v3 = $row['link'];
$dnp_port = $row['dnp_port'];
$source = $row['src_addr'];
$destination = $row['dst_addr'];
$class_di = $row['di'];
$enable_send = $row['unsolicited'];
$enable_sync_time = $row['synctime'];
$timout = $row['timeout'];
$static_type = $row['static_type'];
$event_type = $row['event_type'];
$crypto = $row['crypto'];

if ($enable_dnp_v3 == 1) {
    $enable_dnp_v3_message = 'DNPv3 is enabled';
    $checked1 = 'checked="checked"';
}
else {
    $enable_dnp_v3_message = 'DNPv3 is not enabled';
    $checked1 = '';
}

if ($crypto == 1) {
    $crypto_message = 'DNPv3 Encryption is enabled';
    $chosen16 = ''; 
    $chosen17 = 'selected="selected"';     
}
else {
    $crypto_message = 'DNPv3 Encryption is disabled';
    $chosen16 = 'selected="selected"'; 
    $chosen17 = '';    
}

if ($static_type == 0) {
    $static_type_message = 'BI static object type is Binary Input (g1v1)';    
    $chosen9 = 'selected="selected"';
    $chosen10 = '';
}
else {
    $static_type_message = 'BI static object type is Binary Input Status(g1v2)';    
    $chosen9  = '';
    $chosen10 = 'selected="selected"'; 
}

if ($event_type == 0) {
    $event_type_message = 'BI event object type is Binary Input Change No time (g2v1)';    
    $chosen11 = 'selected="selected"';
    $chosen12 = '';
    $chosen13 = '';
}
else if ($event_type == 1) {
    $event_type_message = 'DI event object type is Binary Input Change with time (g2v2)';     
    $chosen11 = '';
    $chosen12 = 'selected="selected"';
    $chosen13 = '';  
}
else {
    $event_type_message = 'BI event object type is Binary Input Change Relative time (g2v3)';   
    $chosen11 = '';
    $chosen12 = '';
    $chosen13 = 'selected="selected"';     
}

if ($class_di == 0) {
    $di_message = 'DI in Class is class 0';
    $chosen3 = 'selected="selected"';
    $chosen4 = '';
    $chosen5 = '';
    $chosen6 = '';
}
else if ($class_di == 1) {
    $di_message = 'DI in Class is class 1';
    $chosen3 = '';
    $chosen4 = 'selected="selected"';
    $chosen5 = '';
    $chosen6 = '';
}
else if ($class_di == 2) {
    $di_message = 'DI in Class is class 2';
    $chosen3 = '';
    $chosen4 = '';
    $chosen5 = 'selected="selected"';
    $chosen6 = '';
}
else {
    $di_message = 'DI in Class is class 3';
    $chosen3 = '';
    $chosen4 = '';
    $chosen5 = '';
    $chosen6 = 'selected="selected"';
}

if ($enable_send == 1) {
    $enable_send_message = 'Send Unsolicited Messages is enabled';
    $chosen7 = 'selected="selected"';
    $chosen8 = '';
}
else {
    $enable_send_message = 'Send Unsolicited Messages is disabled';
    $chosen7 = '';
    $chosen8 = 'selected="selected"';
}

if ($enable_sync_time == 1) {
    $enable_sync_time_message = 'Time Synchronization with the master station is enabled';
    $chosen14 = 'selected="selected"';
    $chosen15 = '';
}
else {
    $enable_sync_time_message = 'Time Synchronization with the master station is disabled';
    $chosen14 = '';
    $chosen15 = 'selected="selected"';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>DNP</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">DNPv3 TCP</h2>
            <div id="connect_status" class="success_message" style="display: none;">
                <?php 
                     if ($connection==1) echo "Master is connected.";
                     else echo "Master is disconnected.";
                ?>
            </div>
            <div id="error_message_dnp" class="error_message">
                <p>
                    <?php 
                        $error_message_dnp = $_SESSION['error_message_dnp'];
                        echo $error_message_dnp;
                        unset($_SESSION['error_message_dnp']);
                    ?>
                </p>
            </div>
            <div id="success_message_dnp" class="success_message">
                <p>
                    <?php 
                        $success_message_dnp = $_SESSION['success_message_dnp'];
                        echo $success_message_dnp;
                        unset($_SESSION['success_message_dnp']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
            <div class="card mb-4">            
		        <form action="_assets/admin/admin-dnp.php"  method="post">
			        
			        <div class="form-group row mb-0">
		                <div class="col-sm-2"></div>
		                <div class="col-sm-10">
		                    <div class="form-check">
		                        <input class="form-check-input" type="checkbox" id="dnp_enable" name="dnp_enable" <?php echo $checked1; ?>>
		                        <label class="form-check-label" for="dnp_enable">
		                            Enable DNPv3
		                        </label>
		                    </div>
		                </div>
		            </div>
			        
			        <div class="form-group row">
		                <label class="col-sm-2 col-form-label">DNP Port:</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_port" name="dnp_port"  value="<?php echo $dnp_port; ?>" min="0" max="65535">
		                </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> Encryption:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="dnp_encryption" name="dnp_encryption">
                                    <option id="dnp_encryption_0" value="0" <?php echo $chosen16; ?>>None</option>
                                    <option id="dnp_encryption_1" value="1" <?php echo $chosen17; ?>>TLS</option>
                            </select>
                        </div>
		            </div>
		            
		            <hr>
                    
                    <div class="form-group row"> <!-- title row -->
			            <div class="col-sm-12">
				            <h5 class="bold">Data Link Layer Addressing</h5>
			            </div>
		            </div>
		            
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Local:</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_source" name="dnp_source" value="<?php echo $source; ?>" min="0" max="65535">
		                </div>
		            </div>
		            
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Remote:</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_destination" name="dnp_destination" value="<?php echo $destination; ?>" min="0" max="65535">
		                </div>
		            </div>
		            
		            <hr>
                    
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> BI Static Object Type:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="static_object_type" name="static_object_type">
                                    <option id="static_object_type_0" value="0" <?php echo $chosen9; ?>>Binary Input (g1v1)</option>
                                    <option id="static_object_type_1" value="1" <?php echo $chosen10; ?>>Binary Input Status (g1v2)</option>
                            </select>
                        </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> BI Event Object Type:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="event_object_type" name="event_object_type">
                                    <option id="event_object_type_0" value="0" <?php echo $chosen11; ?>>Binary Input Change No Time (g2v1)</option>
                                    <option id="event_object_type_1" value="1" <?php echo $chosen12; ?>>Binary Input Change with Time (g2v2)</option>
                                    <option id="event_object_type_2" value="2" <?php echo $chosen13; ?>>Binary Input Change Relative Time (g2v3)</option>
                            </select>
                        </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> BI in Class:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="dnp_object_class" name="dnp_object_class">
                                    <option id="dnp_object_class_0" value="0" <?php echo $chosen3; ?>>Class 0 (static data)</option>
                                    <option id="dnp_object_class_1" value="1" <?php echo $chosen4; ?>>Class 1 (event data)</option>
                                    <option id="dnp_object_class_2" value="2" <?php echo $chosen5; ?>>Class 2 (event data)</option>
                                    <option id="dnp_object_class_3" value="3" <?php echo $chosen6; ?>>Class 3 (event data)</option>
                            </select>
                        </div>
		            </div>
                    
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label"> Send Unsolicited Messages:</label>
                        <div class="col-sm-10">
                            <select class="form-control default_select" id="dnp_unsolicited_messages" name="dnp_unsolicited_messages">
                                    <option id="dnp_unsolicited_messages_1" value="1" <?php echo $chosen7; ?>>Enable</option>
                                    <option id="dnp_unsolicited_messages_2" value="0" <?php echo $chosen8; ?>>Disable</option>
                            </select>
                        </div>
		            </div>
                    
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Response Timeout (ms):</label>
		                <div class="col-sm-10">
		                    <input type="number" class="form-control" id="dnp_timeout" name="dnp_timeout" value="<?php echo $timout; ?>" min="0" max="65535">
		                </div>
		            </div>
                    
                    <hr>
                    
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Relay Features Covered:</label>
		                <div class="col-sm-10">
                           <p>
                           <strong>- Binary Output Variations:</strong> <br>
                           <span style="padding-left: 20px;">- CROB (Object 12, Variations 1 and 2)</span><br>
                           <span style="padding-left: 20px;">- Binary Output Status (Object 10, Variations 1 and 2).</span><br>
                           <strong>- Command Modes:</strong><br> 
                           <span style="padding-left: 20px;">- LATCH_ON, LATCH_OFF, PULSE_ON, PULSE_OFF.</span><br>
                           <strong>- Select-Operate Model:</strong><br>
                           <span style="padding-left: 20px;">Select validates the request, Operate performs the action.</span><br>
                           </p>
		                </div>
		            </div>
                    
                    <div class="card-footer bg-white">
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                    </div>
		        </form>
                <!-- end form -->
		    </div>
        </div>
    </div>
    
<script>
    // Get references to all radio buttons and the select element
    const dnpEnable      = document.getElementById('dnp_enable');
    const dnpPort        = document.getElementById('dnp_port');
    const dnpEncryption  = document.getElementById('dnp_encryption');
    const dnpSource      = document.getElementById('dnp_source');
    const dnpDestination = document.getElementById('dnp_destination');
    
    const staticobjecttype = document.getElementById('static_object_type');
    const eventobjecttype = document.getElementById('event_object_type');
    const dnpobjectclass = document.getElementById('dnp_object_class');
    
    const dnpUnsolicited = document.getElementById('dnp_unsolicited_messages');
    const dnpTimeout     = document.getElementById('dnp_timeout');
    var   connection     = document.getElementById('connect_status');
    
   
    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        dnpPort.disabled = !dnpEnable.checked;
        dnpEncryption.disabled = !dnpEnable.checked; 
        dnpSource.disabled = !dnpEnable.checked;
        staticobjecttype.disabled = !dnpEnable.checked;
        eventobjecttype.disabled = !dnpEnable.checked;
        dnpobjectclass.disabled = !dnpEnable.checked;
        dnpDestination.disabled = !dnpEnable.checked;
        dnpUnsolicited.disabled = !dnpEnable.checked;
        dnpTimeout.disabled = !dnpEnable.checked; 
        if (dnpEnable.checked)        
            connection.style.display = "block";         
        else 
            connection.style.display = "none";
    }

    // Add event listeners to all radio buttons
    dnpEnable.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>      
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
