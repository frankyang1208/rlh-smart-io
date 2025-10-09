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
?>

<?php require '_assets/includes/head-include.php'; ?>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Restart</h2>

		    <!-- form -->
		    <div class="card mb-4">
		        <div class="card-body">
		            <div>The device is restarting, please wait a few minutes. </div>
					<?php exec('sudo -n /sbin/reboot');?>
		        </div>
		    </div>
		    <!-- end form -->
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>


//<?php
// reboot.php
//header('Content-Type: application/json');

//if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    // Execute the reboot command
//    $output = null;
//    $return_var = null;
//    exec('sudo -n /sbin/reboot 2>&1', $output, $return_var);

    // Check the status of the command
//    if ($return_var === 0) {
//		echo json_encode(["message" => "Successfully rebooted the device. Please wait a few minutes"]);
//    } else {
//        echo json_encode(["message" => "Failed to reboot the device"]); 
//    }
//} else { 
//     echo json_encode(["message" => "Invalid request method."]);
//}
//?>
