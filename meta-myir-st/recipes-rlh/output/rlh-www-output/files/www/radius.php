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

$radius_sql = "SELECT * FROM radius_server FOR UPDATE;";
$radius_results = mysqli_query($con, $radius_sql);
$radius_row = mysqli_fetch_assoc($radius_results);

$radius_server_ip         = $radius_row['ip'];
$radius_shared_secret     = $radius_row['shared_key'];
$nas_identifier           = $radius_row['nas_id'];
$auth_timeout             = $radius_row['auth_timeout'];
$reauth_interval          = $radius_row['reauth_interval'];

?>


<?php
    if (file_exists('/etc/ssl/radius/certs/ca.key')) {
        $ca_key_presence = 'CA private key is present';
    } else {
        $ca_key_presence = 'CA private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/radius/certs/ca.crt')) {
        $ca_crt_presence = 'CA certificate is present';
    } else {
        $ca_crt_presence = 'CA certificate is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/radius/certs/client.key')) {
        $client_key_presence = 'Client private key is present';
    } else {
        $client_key_presence = 'Client private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/radius/certs/client.crt')) {
        $client_crt_presence = 'Client certificate is present';
    } else {
        $client_crt_presence = 'Client certificate is NOT present'; 
    }
?>


<?php require '_assets/includes/head-include.php'; ?>

<title>Radius Authentication Settings</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Radius Server for Centralized Authentication</h2>
            <div id="error_message_radius" class="error_message">
                <p>
                    <?php 
                        $error_message_radius = $_SESSION['error_message_radius'];
                        echo $error_message_radius;
                    ?>
                </p>
            </div>
            <div id="success_message_radius" class="success_message">
                <p>
                    <?php 
                        $success_message_radius = $_SESSION['success_message_radius'];
                        echo $success_message_radius;
                        unset($_SESSION['success_message_radius']);
                    ?>
                </p>
            </div>
            
            <form action="_assets/admin/admin-radius.php"  method="post">

            <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		               RADIUS Server Settings
		        </div>
                <div class="card-body">
                        <div class="form-group row">
		                    <label for="radius_server_ip" class="col-sm-2 col-form-label">Server IP:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="radius_server_ip" name="radius_server_ip" value="<?php echo $radius_server_ip; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        <!--
                        <div class="form-group row">
		                    <label for="radius_auth_port" class="col-sm-2 col-form-label">Auth Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="radius_auth_port" name="radius_auth_port" value="<?php echo $radius_auth_port; ?>" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="radius_acct_port" class="col-sm-2 col-form-label">Acct Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="radius_acct_port" name="radius_acct_port" value="<?php echo $radius_acct_port; ?>" required>
		                    </div>
		                </div>                        
                        -->
                        <div class="form-group row">
		                    <label for="radius_shared_secret" class="col-sm-2 col-form-label">Shared Secret:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="radius_shared_secret" name="radius_shared_secret" value="<?php echo $radius_shared_secret; ?>" maxlength="249" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="nas_identifier" class="col-sm-2 col-form-label">NAS Identifier (IP):</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="nas_identifier" name="nas_identifier" value="<?php echo $nas_identifier; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="auth_timeout" class="col-sm-2 col-form-label">Auth Timeout (s):</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="auth_timeout" name="auth_timeout" value="<?php echo $auth_timeout; ?>" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="reauth_interval" class="col-sm-2 col-form-label">Re-auth Interval(s):</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="reauth_interval" name="reauth_interval" value="<?php echo $reauth_interval; ?>" required>
		                    </div>
		                </div>
                </div>
            </div>
            
            <div class="card mb-4">
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		            
		    </div> 
            
            </form>
            
            <div class="card mb-4">            
                        <div class="alert alert-warning alert-dismissible">
                        	If certificate is not available, you may upload it via the Certificates page.    &nbsp;&nbsp;&nbsp;
                            <a href="certificates.php" class="alert-link">Certificates >></a>.
                        </div>
                        <div class="form-group row">
                            <label for="message_cable" class="col-sm-2 col-form-label">Private Key file:</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $client_key_presence ?></span>
                            </div>
                            <label for="message_cable" class="col-sm-2 col-form-label">CA Certificate::</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $ca_crt_presence ?></span>
                            </div>
                            <label for="message_cable" class="col-sm-2 col-form-label">Client Certificate::</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $client_crt_presence ?></span>
                            </div>
                        </div>
            </div>
            
            <!-- end form -->            
        </div>
    </div>
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
