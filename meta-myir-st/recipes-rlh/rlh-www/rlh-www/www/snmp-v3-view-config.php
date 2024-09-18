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
$sql = "SELECT * FROM snmpv3_view FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);



// get list of configured users
$sql2 = "SELECT * FROM snmpv3_view ORDER BY id ASC;";
$results2 = mysqli_query($con, $sql2);



if (isset($_POST['delete'])) {
    $delete_id = $_POST['delete_id'];

    // Delete query
    $sql3 = "DELETE FROM snmpv3_view WHERE id = ?";
    $stmt = $con->prepare($sql3);
    $stmt->bind_param("i", $delete_id);
    
    if ($stmt->execute()) {
        $_SESSION['success_message_snmp_v3a'] = 'You successfully deleted a view.'; // *** success message
        $_SESSION['error_message_snmp_v3a'] = ''; // *** clear the error message because it was successful
    } else {
        $_SESSION['error_message_snmp_v3a'] = 'There was an error deleting the view.'; // add an error message to the success message
    }

    $stmt->close();

    // Redirect to refresh the page and show the updated table
    header("Location: " . $_SERVER['PHP_SELF']);
    exit();
}
?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMP v3 View Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP v3 View Configuration</h2>
            
            <div id="error_message_snmp" class="error_message">
                <p>
                    <?php
                        $error_message_snmp = $_SESSION['error_message_snmp_v3a'];
                        echo $error_message_snmp;
                    ?>
                </p>
            </div>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php
                        $success_message_snmp = $_SESSION['success_message_snmp_v3a'];
                        echo $success_message_snmp;
                    ?>
                </p>
            </div>
            
            <!-- info -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configured Views
		        </div>
		        
		        <div class="card-body">
                    
                    <!--<p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v1v2_message; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $enable_snmp_v3_message; ?>
                    </p>
                    <hr>-->
                    
                    <p>
                        <!--<strong>Configured Users: </strong>
                        <div class="card mb-4">
                            <div class="card-body">-->

                                <table id="configured_users_table" class="display" style="width:60%">
                                    <thead>
                                        <tr>
                                            <th>&nbsp;</th>
                                            <th>ID</th>
                                            <th>Name</th>
                                            <th>Type</th>
                                            <th>OID</th>
                                        </tr>
                                    </thead>					
                                    <tbody>
                                        <?php
                                            while($row2 = mysqli_fetch_array($results2)) {
                                                echo '<tr>';
                                                    echo '<td style="width: 90px;">';
                                                        echo "<form method='POST' action=''>";
                                                            echo "<input type='hidden' name='delete_id' value='" . $row2['id'] . "' />";
                                                            echo "<input type='submit' class='btn btn-outline-danger btn-sm' name='delete' value='Delete' />";
                                                    echo "</form>";
                                                    echo '</td>';
                                                    echo '<td>';
                                                        echo $row2['id'];
                                                    echo '</td>';
                                                    echo '<td>';
                                                        echo $row2['name'];
                                                    echo '</td>';
                                                    echo '<td>';
                                                        if ($row2['type'] == 0) {
                                                            echo 'Included';
                                                        }
                                                        else {
                                                            echo 'Excluded';
                                                        }
                                                    echo '</td>';
                                                    echo '<td>';
                                                        echo $row2['oid'];
                                                    echo '</td>';
                                                echo '</tr>';  
                                            }
                                        ?>
                                    </tbody>
                                    <!--<tfoot>
                                        <tr>
                                            <th class="table_foot_date">Date/Time</th>
                                            <th class="table_foot_message">Message</th>
                                        </tr>
                                    </tfoot>-->
                                </table>

                            <!--</div>
                        </div>-->
                    </p>
                    
		        </div>
	        
	    	</div>
	    	<!-- end info -->
       
       
           <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configure New View
		        </div>
		        
		        <div class="card-body">
                    
                    <form action="_assets/admin/admin-snmp-v3-view-config.php"  method="post">
                        <div class="form-group row">
		                    <label for="snmp_view_name" class="col-sm-2 col-form-label">View Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" maxlength="50" class="form-control" id="snmp_view_name" name="snmp_view_name" value="<?php //echo $snmp_view_name; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_view_type" class="col-sm-2 col-form-label">View Type:</label>
		                    <div class="col-sm-10">
		                    <select class="form-control default_select" id="snmp_view_type" name="snmp_view_type">
		                        <option id="snmp_view_type1" value="0" <?php //echo $chosen5; ?>>Included</option>
		                        <option id="snmp_view_type2" value="1" <?php //echo $chosen6; ?>>Excluded</option>
		                    </select>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_oid" class="col-sm-2 col-form-label">OID Subtree:</label>
		                    <div class="col-sm-10">
		                        <input type="text" maxlength="50" class="form-control" id="snmp_oid" name="snmp_oid" value="<?php //echo $snmp_user_oid; ?>">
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