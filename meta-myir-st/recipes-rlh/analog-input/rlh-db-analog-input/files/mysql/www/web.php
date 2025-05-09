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
$sql = "SELECT * FROM web FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_http = $row['http'];
$http_port = $row['http_port'];
$enable_https = $row['https'];
$https_port = $row['https_port'];
//$auto_logout = $row['autoout'];

if ($enable_http == 1) {
    $enable_http = 'enabled on port ' . $http_port . '.';
    $checked1 = 'checked="checked"';
}
else {
    $enable_http = ' not enabled.';
    $checked1 = '';
}

if ($enable_https == 1) {
    $enable_https = 'enabled on port ' . $https_port . '.';
    $checked2 = 'checked="checked"';
}
else {
    $enable_https = ' not enabled.';
    $checked2 = '';
}

//if ($auto_logout == 1) {
//    $auto_logout = 'enabled.';
//    $checked3 = 'checked="checked"';
//}
//else {
//    $auto_logout = ' not enabled.';
//    $checked3 = '';
//}

?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Web</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Web Configuration</h2>
            
            <div id="error_message_web" class="error_message">
                <p>
                    <?php 
                        $error_message_web = $_SESSION['error_message_web'];
                        echo $error_message_web;
                    ?>
                </p>
            </div>
            <div id="success_message_web" class="success_message">
                <p>
                    <?php 
                        $success_message_web = $_SESSION['success_message_web'];
                        echo $success_message_web;
                        unset($_SESSION['success_message_web']);
                    ?>
                </p>
            </div>

		    <!-- form -->
			<div class="card mb-4">
			    <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;HTTP is <?php echo $enable_http; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;HTTPS is <?php echo $enable_https; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;Auto logout is <?php echo $auto_logout; ?>
                    </p>
                    <hr>
                    
			        <form action="_assets/admin/admin-web.php"  method="post">
			            
			            <div class="form-check">
			                <input class="form-check-input" type="checkbox" id="web_checkbox1" name="web_checkbox1" <?php echo $checked1; ?>>
			                    Enable HTTP
			                    <div class="inputs_within_radio">Set Port: <input type="number" id="web_checkbox1_data" class="form-control" name="web_checkbox1_data" value="<?php echo $http_port; ?>" min="0" max="65535"></div>
			            </div>
			            
			            <div class="form-check">
			                <input class="form-check-input" type="checkbox" id="web_checkbox2" name="web_checkbox2" <?php echo $checked2; ?>>
			                    Enable HTTPS
			                    <div class="inputs_within_radio">Set Port: <input type="number" id="web_checkbox2_data" class="form-control" name="web_checkbox2_data" value="<?php echo $https_port; ?>" min="0" max="65535"></div>
			            </div>
                        <!--
			            <div class="form-check">
			                <input class="form-check-input" type="checkbox" id="web_checkbox3" name="web_checkbox3" <?php echo $checked3; ?>>
			                    Enable Auto Logout after 10 minutes of inactivity
			            </div>
                        -->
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