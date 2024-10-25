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


// get current values for page and CURRENT STATUS
$sql = "SELECT * FROM updated FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$auth_access = $row['auth'];

if ($auth_access == 0) {
    $enable_local_8021x_message = 'Local authentication is enabled,    Radius authentication is disabled';
    $check1 = 'checked="checked"';
    $check2 = '';
}
else {
    $enable_local_8021x_message = 'Radius authentication is enabled,  The local is disabled';
    $check1 = '';
    $check2 = 'checked="checked"';
}

?>


<?php require '_assets/includes/head-include.php'; ?>

<title>Access Control</title>
</head>
<body class="bg-light">
    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Web Access Control Method</h2>
            
            <div id="error_message_snmp" class="error_message">
                <p>
                    <?php 
                        $error_message = $_SESSION['error_message'];
                        echo $error_message;
                    ?>
                </p>
            </div>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php 
                        $success_message = $_SESSION['success_message'];
                        echo $success_message;
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_local_8021x_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-access-control.php"  method="post">
			            <div class="form-group row mb-0">
		                    <!--<div class="col-sm-2">Enable/Disable:</div>-->
		                    <label for="form-check" class="col-sm-2 col-form-label">Enable/Disable:</label>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="radio" id="enable_local_8021x_1" name="enable_local_8021x" value="0"  <?php echo $check1; ?>>
		                            <label class="form-check-label" for="enable_local_8021x_1">
		                                Enable Local Authentication
		                            </label>
		                        </div>
		                    </div>
		                </div>
			            
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="radio" id="enable_local_8021x_2" name="enable_local_8021x" value="1"  <?php echo $check2; ?>>
		                            <label class="form-check-label" for="enable_local_8021x_2">
		                                Enable RADIUS Authentication 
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