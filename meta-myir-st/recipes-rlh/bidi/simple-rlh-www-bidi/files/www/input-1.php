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
$sql = "SELECT * FROM input WHERE id = 0 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$name = $row['name'];
$note = $row['note'];
$pair = $row['pair'];
$email = $row['email'];
$trap = $row['trap'];
$invert = $row['invert'];

if ($pair == 1) {
    $message_1 = 'System Link Syncing is turned on';
    $checked1 = 'checked="checked"';
}
else {
    $message_1 = 'System Link Syncing is turned off';
    $checked1 = '';
}

if ($email == 1) {
    $message_2 = 'Send Email Alerts is turned on';
    $checked2 = 'checked="checked"';
}
else {
    $message_2 = 'Send Email Alerts is turned off';
    $checked2 = '';
}

if ($trap == 1) {
    $message_3 = 'Send SMTP Traps is turned on';
    $checked3 = 'checked="checked"';
}
else {
    $message_3 = 'Send SMTP Traps is turned off';
    $checked3 = '';
}

if ($invert == 1) {
    $message_4 = 'Invert Input State is turned on';
    $checked4 = 'checked="checked"';
}
else {
    $message_4 = 'Invert Input State is turned off';
    $checked4 = '';
}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Input 1</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Input 1 Configuration
            <!-- Help link to manual -->
                <a href="manual.php?page=input-conf.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_input_1" class="error_message">
                <p>
                    <?php 
                        $error_message_input_1 = $_SESSION['error_message_input_1'];
                        echo $error_message_input_1;
                    ?>
                </p>
            </div>
            <div id="success_message_input_1" class="success_message">
                <p>
                    <?php 
                        $success_message_input_1 = $_SESSION['success_message_input_1'];
                        echo $success_message_input_1;
                        unset($_SESSION['success_message_input_1']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-input-1.php"  method="post">
		                <div class="form-group row">
		                    <label for="input_1_name" class="col-sm-2 col-form-label">Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="input_1_name" name="input_1_name" maxlength="50" value="<?php echo $name; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="input_1_description" class="col-sm-2 col-form-label">Description:</label>
		                    <div class="col-sm-10">
		                        <textarea maxlength="280" class="form-control" id="input_1_description" name="input_1_description" rows="6"><?php echo $note; ?></textarea>
		                    </div>
		                </div>
		  
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="input_1_1" name="input_1_1" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="input_1_1">
		                                Enable System Link Syncing
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="input_1_2" name="input_1_2" <?php echo $checked2; ?>>
		                            <label class="form-check-label" for="input_1_2">
		                                Send Email Alerts on State Change
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="input_1_3" name="input_1_3" <?php echo $checked3; ?>>
		                            <label class="form-check-label" for="input_1_3">
		                                Send Traps on State Change
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="input_1_4" name="input_1_4" <?php echo $checked4; ?>>
		                            <label class="form-check-label" for="input_1_4">
		                                Invert Input State
		                            </label>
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

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>