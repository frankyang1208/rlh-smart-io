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
$sql = "SELECT * FROM network FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$copper_node_name = $row['servername1'];
$fiber_node_name = $row['servername2'];

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>Node Name</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>
    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	<h2 class="mb-4">NetBIOS Node Name</h2>
            
            <div id="error_message_battery_pack" class="error_message">
                <p>
                    <?php 
                        $error_message_nodename = $_SESSION['error_message_nodename'];
                        echo $error_message_nodename;
                    ?>
                </p>
            </div>
            <div id="success_message_nodename" class="success_message">
                <p>
                    <?php 
                        $success_message_nodename = $_SESSION['success_message_nodename'];
                        echo $success_message_nodename;
                    ?>
                </p>
            </div>

		    <div class="card mb-4">
                <br>
                <form action="_assets/admin/admin-nodename.php"  method="post">
				    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Copper Port:</label>
                        <div class="col-sm-10">
		                        <input type="text" class="form-control" id="copper_node_name" name="copper_node_name" value="<?php echo $copper_node_name; ?>" maxlength="16">
		                </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Fiber Port:</label>
                        <div class="col-sm-10">
		                        <input type="text" class="form-control" id="fiber_node_name" name="fiber_node_name" value="<?php echo $copper_node_name; ?>" maxlength="16">
		                </div>
		            </div>
                    <div class="card-footer bg-white">
                        <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                    </div>
		        </form>
                
            </div>    
        </div>
        
    </div>

<?php $con->close(); ?>
        
<?php require '_assets/includes/foot-include.php'; ?>