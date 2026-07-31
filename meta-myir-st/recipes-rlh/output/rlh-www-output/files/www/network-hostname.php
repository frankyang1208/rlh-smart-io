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
$sql = "SELECT * FROM device_hosts FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$hostname = $row['name'];
$con->close(); 
 
?>



<?php require '_assets/includes/head-include.php'; ?>

<title>Network Hostname</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
        	<h2 class="mb-4">Network Hostname
            <!-- Help link to manual -->
                <a href="manual.php?page=getting-started.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_battery_pack" class="error_message">
                <p>
                    <?php 
                        $error_message_host = $_SESSION['error_message_host'];
                        echo $error_message_host;
                    ?>
                </p>
            </div>
            <div id="success_message_network" class="success_message">
                <p>
                    <?php 
                        $success_message_host = $_SESSION['success_message_host'];
                        echo $success_message_host;
                        unset($_SESSION['success_message_host']);
                    ?>
                </p>
            </div>
            
            <form id="networkForm" action="_assets/admin/admin-hostname.php"  method="post">
            <div class="card mb-4">
		        <div class="card-body">
                    <div class="form-group row">
                        <div class="col-12">
                            <div class="alert alert-warning alert-dismissible fade show mb-4" role="alert">
                                This hostname will be used to access the device on the network using <strong>hostname.local</strong> (e.g., <code>mydevice.local</code>). 
                                 The hostname must be a valid DNS hostname, meaning it can contain letters, numbers, and hyphens, but must start and end with a letter or number. It should also be unique within the local network.
                                <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                    <span aria-hidden="true">&times;</span>
                                </button>
                            </div>
                        </div>
                    
                        <label for="hostname" class="col-sm-2 col-form-label">Host Name:</label>
                        <div class="col-sm-10">
                            <input type="text" class="form-control" id="hostname" name="hostname" value="<?php echo $hostname; ?>" maxlength="90">
                        </div>
                    </div>
                    <div class="card-footer bg-white">
                        <div class="d-inline">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                    </div>
                </div>
            </div>
            </form>        
        </div>
    </div>    


        
<?php require '_assets/includes/foot-include.php'; ?>