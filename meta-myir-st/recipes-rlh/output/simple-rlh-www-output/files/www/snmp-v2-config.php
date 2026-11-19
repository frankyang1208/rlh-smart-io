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
$sql = "SELECT * FROM snmpv2 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$read_community1 = $row['readcomm'];
//$read_community2 = $row['rocom2'];
$write_community1 = $row['writecomm'];

// Step 1: Fetch snmpv3_view data into an associative array
$view_query = "SELECT id, name FROM snmpv3_view";
$result_view = $con->query($view_query);

$view_names = [];
while ($row_view = $result_view->fetch_assoc()) {
    $view_names[$row_view['id']] = $row_view['name'];
}

// Replace IDs in views column with names
$views = explode(',', $row['views']);
$view_names_list = array_map(function($id) use ($view_names) {
    return $view_names[$id] ?? $id;
}, $views);
$views_string = implode(', ', $view_names_list);
?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMPv1/v2c Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMPv1/v2c Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=snmp.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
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
                        unset($_SESSION['success_message_snmp_v2']);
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
                        
                        <div class="form-group row">
                            <label for="views" class="col-sm-2 col-form-label">Selected Views:</label>
                            <div class="col-sm-10 col-form-label">
                                <?php
                                    if (empty($views_string)) {
                                        echo "No View Selected!";
                                    } else {
                                        echo $views_string;
                                    }
                                 ?>
                            </div>
                        </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                        
                        <hr>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Views Available:</label>
                            <div class="col-sm-10">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label for="views" class="col-sm-2 col-form-label">Views:</label>
                            <div class="col-sm-10">
                                <?php
                                // Query to select all rows from the 'items' table
                                $sql4 = "SELECT id, name FROM snmpv3_view ORDER BY id ASC";
                                $result4 = $con->query($sql4);

                                // Loop through the rows and create checkboxes
                                while($row4 = $result4->fetch_assoc()) {
                                    $rowId = $row4["id"];
                                    echo "<div class='form-check'>";
                                    echo "<input class='form-check-input' type='checkbox' id='item_$rowId' name='items[]' value='$rowId'> ";
                                    echo "<label class='form-check-label' for='item_$rowId'>" . $row4["name"] . "</label><br>";
                                    echo "</div>";
                                }
                                ?>
                            </div>
                        </div>
		            </form>
		        </div>
	        
	    	</div>
	    	<!-- end form -->
        
        </div>
        
    </div>

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>