<<?php 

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


// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}


// We don't have the password or email info stored in sessions so instead we can get the results from the database.
$stmt = $con->prepare('SELECT role FROM accounts WHERE id = ?');
// In this case we can use the account ID to get the account info.
$stmt->bind_param('s', $_SESSION['id']);
$stmt->execute();
$stmt->bind_result($role);
$stmt->fetch();
$stmt->close();

$current_user = $_SESSION['id'];

// get enable or disabled for the guest account
$sql = "SELECT enable FROM accounts WHERE id = 2";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enabled_or_disabled = $row['enable'];
if ( $enabled_or_disabled == 0 ) {
    $enabled_or_disabled = 'DISABLED';
    $checked1 = '';
    $checked2 = 'checked="checked"';
}
else {
    $enabled_or_disabled = 'ENABLED';
    $checked1 = 'checked="checked"';
    $checked2 = '';
}

?>

<?php require '_assets/includes/head-include.php'; ?>

    <title> Local Authentication -<?=$role?></title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Local User</h2>
            <!--
		    <div class="card mb-4">
		        <div class="card-body">
		            <h3>User account details:</h3>
                    <table>
                        <tr>
                            <td>Username:&nbsp;&nbsp;&nbsp;</td>
                            <td><strong><?=$_SESSION['name']?></strong></td>
                        </tr>
                        <tr>
                            <td>Role:&nbsp;&nbsp;&nbsp;</td>
                            <td class="user_role"><strong><?=$role?></strong></td>
                        </tr>
                    </table>
		        </div>
		    </div>
            -->
            <?php if ( $current_user == 1 ): // we only want this block to show for the admin ?>
            <div class="card mb-4">
		        <div class="card-body">
                    <h3>Disable/Enable Guest Account:</h3>
                    <p><small>The guest account has limited access and can only view an overview page without the ability to make any changes to settings.</small></p>
                    <p><strong>Current Status: </strong><?php echo $enabled_or_disabled; ?></p>
                    <div id="error_message_disable" class="error_message">
                        <p>
                            <?php 
                                $error_value_disable = $_SESSION['error_message_disable'];
                                echo $error_value_disable;
                            ?>
                        </p>
                    </div>
                    <div id="success_message_disable" class="success_message">
                        <p>
                            <?php 
                                $success_value_disable = $_SESSION['success_message_disable'];
                                echo $success_value_disable;
                            ?>
                        </p>
                    </div>
                    <div>
                        <form action="_assets/login/disable.php"  method="post">
                            <div class="form-check">
                                <input id="enable_radio" class="form-check-input" type="radio" name="disable_enable" value="1" <?php echo $checked1 ?>>
                                <label class="form-check-label" for="enable_radio">
                                    Enable
                                </label>
                            </div>

                            <div class="form-check">
                                <input id="disable_radio" class="form-check-input" type="radio" name="disable_enable" value="0" <?php echo $checked2 ?>>
                                <label class="form-check-label" for="disable_radio">
                                    Disable
                                </label>
                            </div>
                            
                            <div class="card-footer bg-white">
                                <div class="button_for_form">
                                    <button type="submit" id="save_button_disable" class="btn btn-primary btn-lg" name="submit1">Update</button>
                                </div>
                            </div>
                            
                        </form>
                    </div>
		        </div>
		    </div>
            <?php endif; ?>
            
            <div class="card mb-4">
		        <div class="card-body">
                    <h3>Change your account login info:</h3>
                    <p><small>You will be logged out and have to log back in with the new information. <strong>So make sure to write it down!</strong></small>
                        <br>
                        <small><strong>Your username and password should NOT contain any of the following characters: / \ " '.</strong></small></p>
                    <div id="error_message" class="error_message">
                        <p>
                            <?php 
                                $error_value = $_SESSION['error_message'];
                                echo $error_value;
                            ?>
                        </p>
                    </div>
                    <div>
                        <form action="
                                      <?php if ( $current_user == 1 ) { echo '_assets/login/update1.php'; } ?>
                                      <?php if ( $current_user == 2 ) { echo '_assets/login/update2.php'; } ?>
                        " method="post" autocomplete="off">
                            <label for="username">
                            </label>
                            <input type="text" name="username" placeholder="Username (5 to 20 characters)" id="username" class="form-control" required>
                            <label for="password">
                            </label>
                            <input type="password" name="password" placeholder="Password (5 to 20 characters)" id="password" class="form-control" required>
                            <label for="confirm">
                            </label>
                            <input type="password" name="confirm" placeholder="Confirm Password" id="password_confirm" class="form-control" required>
                            
                            <br>
                            
                            <div class="card-footer bg-white">
                                <div class="button_for_form">
                                    <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit2">Update</button>
                                </div>
                            </div>
                        </form>
                    </div>
		        </div>
                
		    </div>
		    
        </div>
    </div>
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>