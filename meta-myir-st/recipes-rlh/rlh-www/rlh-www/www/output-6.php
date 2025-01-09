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


// get current values for page
$sql = "SELECT * FROM output WHERE id = 5 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$email = $row['email'];
$trap = $row['trap'];
$control = $row['control'];
$name = $row['name'];
$note = $row['note'];
$retain = $row['retain'];
$status = $row['status'];
$selected_input = $row['selected_input'];

if ($email == 1) {
    //$message_1 = 'Send Email Alerts is turned on';
    $checked1 = 'checked="checked"';
}
else {
    //$message_1 = 'Send Email Alerts is turned off';
    $checked1 = '';
}

if ($trap == 1) {
    //$message_2 = 'Send SNMP Traps is turned on';
    $checked2 = 'checked="checked"';
}
else {
    //$message_2 = 'Send SNMP Traps is turned off';
    $checked2 = '';
}

if ($control == 0) {
   // $message_3 = 'The relay is turned off';
    $checked3 = 'checked="checked"';
    $checked5 = '';
    $checked6 = '';
}
else if ($control == 1){
   // $message_3 = 'The relay is turned on';
    $checked3 = '';
    $checked5 = 'checked="checked"';
    $checked6 = '';
}
else if ($control == 2){
    //$message_3 = 'The relay is set to pair input automatically';
    $checked3 = '';
    $checked5 = '';
    $checked6 = 'checked="checked"';
}

if ($retain == 1) {
    //$message_4 = 'The retain is turned on';
    $checked4 = 'checked="checked"';
}
else {
   // $message_4 = 'The retain is turned off';
    $checked4 = '';
}
?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Relay 6</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Relay 6 Configuration</h2>
            
            <div id="error_message_relay_6" class="error_message">
                <p>
                    <?php 
                        $error_message_relay = $_SESSION['error_message_relay'];
                        echo $error_message_relay;
                    ?>
                </p>
            </div>
            <div id="success_message_relay_6" class="success_message">
                <p>
                    <?php 
                        $success_message_relay = $_SESSION['success_message_relay'];
                        echo $success_message_relay;
                        unset($_SESSION['success_message_relay']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        
		        <div class="card-body">
                    
		            <form action="_assets/admin/admin-output-6.php"  method="post">
		            	
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="relay_name" name="relay_name" value="<?php echo $name; ?>">
		                    </div>
		                </div>
                        
                    <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Description:</label>
		                    <div class="col-sm-10">
		                        <textarea class="form-control" id="relay_description" name="relay_description" rows="3" maxlength="100"><?php echo $note; ?></textarea>
		                    </div>
		                </div>
		  
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_email" name="relay_email" <?php echo $checked1; ?>>
		                            <label class="form-check-label" >Send Email Alerts on State Change</label>
		                        </div>
		                    </div>
		                </div>
                        
                    <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_trap" name="relay_trap" <?php echo $checked2; ?>>
		                            <label class="form-check-label" >Send Traps on State Change</label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_retain" name="relay_retain" <?php echo $checked4; ?>>
		                            <label class="form-check-label" >Retain relay state on disconnect</label>
		                        </div>
		                    </div>
		                </div>
		                
		                
		                <div class="form-group row mb-0">
		                        <div class="col-sm-2"><label class="col-form-label">Relay control:</label></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									    <input id="control_radio1" class="form-check-relay" type="radio" name="control_radio" value="0" <?php echo $checked3; ?>>
									    <label class="form-check-label">Turn off the relay.</label>
			            		    </div>
		                        </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                        <div class="col-sm-2"></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									   <input id="control_radio2" class="form-check-relay" type="radio" name="control_radio" value="1" <?php echo $checked5; ?>>
									   <label class="form-check-label">Turn on the relay.</label>
			            		    </div>
		                        </div>
		                </div>
		                    
		                <div class="form-group row mb-0">
		                        <div class="col-sm-2"></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									        <input id="control_radio3" class="form-check-relay" type="radio" name="control_radio" value="2" <?php echo $checked6; ?>>
                                            <label class="form-check-label"> Set to pair to the input. </label>
									        <select id="input_select" name="selected_input">
                                                <option value="0" <?php echo $selected_input == 0 ? 'selected' : ''; ?>>Input 1</option>
                                                <option value="1" <?php echo $selected_input == 1 ? 'selected' : ''; ?>>Input 2</option>
                                                <option value="2" <?php echo $selected_input == 2 ? 'selected' : ''; ?>>Input 3</option>
                                                <option value="3" <?php echo $selected_input == 3 ? 'selected' : ''; ?>>Input 4</option>
                                                <option value="4" <?php echo $selected_input == 4 ? 'selected' : ''; ?>>Input 5</option>
                                                <option value="5" <?php echo $selected_input == 5 ? 'selected' : ''; ?>>Input 6</option>
                                                <option value="6" <?php echo $selected_input == 6 ? 'selected' : ''; ?>>Input 7</option>
                                                <option value="7" <?php echo $selected_input == 7 ? 'selected' : ''; ?>>Input 8</option>
			            		            </select>
			            		    </div>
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
    const radioControl1 = document.getElementById('control_radio1');
    const radioControl2 = document.getElementById('control_radio2');
    const radioControl3 = document.getElementById('control_radio3');
    const inputSelect = document.getElementById('input_select');

    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        inputSelect.disabled = !radioControl3.checked;
    }

    // Add event listeners to all radio buttons
    radioControl1.addEventListener('change', toggleSelect);
    radioControl2.addEventListener('change', toggleSelect);
    radioControl3.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
    });
</script>
<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>