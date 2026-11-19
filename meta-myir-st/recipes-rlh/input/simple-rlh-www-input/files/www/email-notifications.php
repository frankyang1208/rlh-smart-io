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
$sql = "SELECT * FROM email_cnf FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$server = $row['server'];
$port = $row['email_port'];
$encryption = $row['encrpt'];
$username = $row['username'];
$password = $row['password'];
$from = $row['sender'];
$to = $row['receiver'];
$cc = $row['cc'];
$notifications_enabled = $row['email'];
//$send_test = $row['onsave'];

$checked1 = ($encryption == 1) ? 'checked="checked"' : '';
$checked2 = ($encryption != 1) ? 'checked="checked"' : '';
$checked3 = ($notifications_enabled == 1) ? 'checked="checked"' : '';

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Email</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Email Notifications
            <!-- Help link to manual -->
                <a href="manual.php?page=email.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_email_notification" class="error_message">
                <p>
                    <?php 
                        $error_message_email_notifications = $_SESSION['error_message_email_notifications'];
                        echo $error_message_email_notifications;
                    ?>
                </p>
            </div>
            <div id="success_message_email_notifications" class="success_message">
                <p>
                    <?php 
                        $success_message_email_notifications = $_SESSION['success_message_email_notifications'];
                        echo $success_message_email_notifications;
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            SMTP Server
		        </div>
		        
		        <div class="card-body">
		            <form action="_assets/admin/admin-email-notifications.php"  method="post">
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="email_enable" name="email_enable" <?php echo $checked3; ?>>
		                            <label class="form-check-label">
		                                Enable Email Notifications
		                            </label>
		                        </div>
		                    </div>
		                </div>                    
			            <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Email Server:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="email_server" name="email_server" maxlength="90" value="<?php echo $server; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="email_port" name="email_port" value="<?php echo $port; ?>" min="0" max="65535">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Encryption:</label>
		                    <div class="col-sm-10">
		                        <div class="form-check">
									<input id="email_encryption_1" class="form-check-input" type="radio" name="email_encryption" value="0" <?php echo $checked2; ?>>
									<label class="form-check-label">
										None
									</label>
			            		</div>
			            		<div class="form-check">
									<input id="email_encryption_2" class="form-check-input" type="radio" name="email_encryption" value="1" <?php echo $checked1; ?>>
									<label class="form-check-label">
										TLS
									</label>
			            		</div>
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Username:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="email_username" name="email_username" maxlength="90" value="<?php echo $username; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_password" class="col-sm-2 col-form-label">Password:</label>
		                    <div class="col-sm-10">
		                        <input type="password" class="form-control" id="email_password" name="email_password" maxlength="29" value="<?php echo $password; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="email_notifications_from" class="col-sm-2 col-form-label">From (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_from" name="email_from" maxlength="98" value="<?php echo $from; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_to" class="col-sm-2 col-form-label">To (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_to" name="email_to" maxlength="190" value="<?php echo $to; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="email_notifications_cc" class="col-sm-2 col-form-label">CC (email):</label>
		                    <div class="col-sm-10">
		                        <input type="email" class="form-control" id="email_cc" name="email_cc" maxlength="190" value="<?php echo $cc; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="email_test" name="email_test" <?php echo $checked4; ?>>
		                            <label class="form-check-label">
		                                Send Test Email (on save)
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
    
<script>
        const emailenable         = document.getElementById('email_enable');
        const emailserver         = document.getElementById('email_server');
        const emailport           = document.getElementById('email_port');
        const emailencryption1    = document.getElementById('email_encryption_1');
        const emailencryption2    = document.getElementById('email_encryption_2');
        const emailusername       = document.getElementById('email_username');
        const emailpassword       = document.getElementById('email_password');
        const emailfrom           = document.getElementById('email_from');
        const emailto             = document.getElementById('email_to');
        const emailcc             = document.getElementById('email_cc');
        const emailtest           = document.getElementById('email_test');
        
        function toggleSelect() {
            emailserver.disabled      = !emailenable.checked;
            emailport.disabled        = !emailenable.checked;
            emailencryption1.disabled = !emailenable.checked;
            emailencryption2.disabled = !emailenable.checked; 
            emailusername.disabled    = !emailenable.checked;
            emailpassword.disabled    = !emailenable.checked;
            emailfrom.disabled        = !emailenable.checked;
            emailto.disabled          = !emailenable.checked; 
            emailcc.disabled          = !emailenable.checked; 
            emailtest.disabled        = !emailenable.checked; 
            
            
        }
        // Add event listeners to all radio buttons
        emailenable.addEventListener('change', toggleSelect);
       
        // Initialize the state on page load
        document.addEventListener('DOMContentLoaded', () => {
            toggleSelect();
        });
</script>    

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>