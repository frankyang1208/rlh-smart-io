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
$sql = "SELECT * FROM snmp2 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$read_community1 = $row['readcomm'];
//$read_community2 = $row['rocom2'];
$write_community1 = $row['writecomm'];
//$write_community2 = $row['wrcom2'];


// get current values for CURRENT STATUS
//$sql2 = "SELECT * FROM snmp FOR UPDATE;";
//$results2 = mysqli_query($con, $sql2);
//$row2 = mysqli_fetch_assoc($results2);

// put sql info in variables
//$snmp_port = $row2['snmp_port'];
//$enable_snmp_v1v2 = $row2['snmpv2'];
//$enable_snmp_v3 = $row2['snmpv3'];


//if ($enable_snmp_v1v2 == 1) {
//    $enable_snmp_v1v2_message = 'SNMPv1/v2c is enabled';
//    $checked1 = 'checked="checked"';
//}
//else {
//    $enable_snmp_v1v2_message = 'SNMPv1/v2c is not enabled';
//    $checked1 = '';
//}

//if ($enable_snmp_v3 == 1) {
//    $enable_snmp_v3_message = 'SNMPv3 is enabled';
//    $checked2 = 'checked="checked"';
//}
//else {
//    $enable_snmp_v3_message = 'SNMPv3 is not enabled';
//    $checked2 = '';
//}
?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMPv2 Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMPv2 Configuration</h2>
            
            <div id="error_message_snmp" class="error_message">
                <p>
                    <?php
                        $error_message_snmp = $_SESSION['error_message_snmp_v2'];
                        echo $error_message_snmp;
                    ?>
                </p>
            </div>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php
                        $success_message_snmp = $_SESSION['success_message_snmp_v2'];
                        echo $success_message_snmp;
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-snmp-v2-config.php"  method="post">
                        <div class="form-group row">
		                    <label for="snmp_read_community1" class="col-sm-2 col-form-label">Read Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_read_community1" name="snmp_read_community1" value="<?php echo $read_community1; ?>">
		                    </div>
		                </div>
		                
		                
		                <div class="form-group row">
		                    <label for="snmp_write_community1" class="col-sm-2 col-form-label">Write Community:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="snmp_write_community1" name="snmp_write_community1" value="<?php echo $write_community1; ?>">
		                    </div>
		                </div>
		                
		                
		                <hr>
                        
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