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
$sql = "SELECT * FROM snmpv3_user FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// THESE ARE USED TO FILL THE FIELDS AND I'M NOT SURE WE WANT TO DO THAT !!!
//$user_name = $row['user_name'];
//$acl = $row['acl'];
//$auth_algorithm = $row['auth'];
//$auth_password = $row['auth_pass'];
//$privacy_algorithm = $row['priv'];
//$privacy_password = $row['priv_pass'];
//$security_level = $row['level'];
//$views = $row['views'];
//$context_name = $row['context'];
$context_name = "<empty>";

//if ($auth_algorithm == 0) {
//    $chosen1 = 'selected="selected"';
//    $chosen2 = '';
//}
//else {
//    $chosen1 = '';
//    $chosen2 = 'selected="selected"';
//}
//
//if ($privacy_algorithm == 0) {
//    $chosen3 = 'selected="selected"';
//    $chosen4 = '';
//}
//else {
//    $chosen3 = '';
//    $chosen4 = 'selected="selected"';
//}
//
//if ($security_level == 0) {
//    $chosen5 = 'selected="selected"';
//    $chosen6 = '';
//    $chosen7 = '';
//}
//else if ($security_level == 1) {
//    $chosen5 = '';
//    $chosen6 = 'selected="selected"';
//    $chosen7 = '';
//}
//else {
//	$chosen5 = '';
//    $chosen6 = '';
//    $chosen7 = 'selected="selected"';
//}
//
//if ($acl == 0) {
//    $chosen8 = 'selected="selected"';
//    $chosen9 = '';
//}
//else {
//    $chosen8 = '';
//    $chosen9 = 'selected="selected"';
//}



// get list of configured users
$sql2 = "SELECT * FROM snmpv3_user ORDER BY id ASC;";
$results2 = mysqli_query($con, $sql2);



// delete users
if (isset($_POST['delete'])) {
    $delete_id = $_POST['delete_id'];

    // Delete query
    $sql3 = "DELETE FROM snmpv3_user WHERE id = ?";
    $stmt = $con->prepare($sql3);
    $stmt->bind_param("i", $delete_id);
    
    if ($stmt->execute()) {
        $_SESSION['success_message_snmp_v3'] = 'You successfully deleted a user.'; // *** success message
        $_SESSION['error_message_snmp_v3'] = ''; // *** clear the error message because it was successful
    } else {
        $_SESSION['error_message_snmp_v3'] = 'There was an error deleting the user.'; // add an error message to the success message
    }

    $stmt->close();

    // Redirect to refresh the page and show the updated table
    header("Location: " . $_SERVER['PHP_SELF']);
    exit();
}
?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMP v3 User Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">SNMP v3 User Configuration</h2>
            
            <div id="error_message_snmp" class="error_message">
                <p>
                    <?php
                        $error_message_snmp = $_SESSION['error_message_snmp_v3'];
                        echo $error_message_snmp;
                    ?>
                </p>
            </div>
            <div id="success_message_snmp" class="success_message">
                <p>
                    <?php
                        $success_message_snmp = $_SESSION['success_message_snmp_v3'];
                        echo $success_message_snmp;
                    ?>
                </p>
            </div>
            
            <!-- info -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configured Users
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

                                <?php
                                // Step 1: Fetch snmpv3_view data into an associative array
                                $view_query = "SELECT id, name FROM snmpv3_view";
                                $result_view = $con->query($view_query);

                                $view_names = [];
                                while ($row_view = $result_view->fetch_assoc()) {
                                    $view_names[$row_view['id']] = $row_view['name'];
                                }

                                // Step 2: Fetch snmpv3_user data
                                $user_query = "SELECT * FROM snmpv3_user";
                                $result_user = $con->query($user_query);

                                // Step 3: Generate the HTML table with <thead> and <tbody>
                                echo '<table id="configured_users_table" class="display" style="width:100%">';
                                echo "<thead>
                                    <tr>
                                        <th>&nbsp;</th>
                                        <th>ID</th>
                                        <th>User Name</th>
                                        <th>ACL</th>
                                        <th>Auth</th>
                                        <th>Auth Pass</th>
                                        <th>Priv</th>
                                        <th>Priv Pass</th>
                                        <th>Level</th>
                                        <th>Views</th>
                                    </tr>
                                </thead>
                                <tbody>";

                                while ($row_user = $result_user->fetch_assoc()) {
                                    // variables
                                    $id = $row_user['id'];
                                    $user_name = $row_user['user_name'];
                                    $acl = $row_user['acl'];
                                        if ($row_user['acl'] == 0) {
                                            $acl = 'Read';
                                        } elseif ($row_user['acl'] == 1) {
                                            $acl = 'Read & Write';
                                        } else {
                                            $acl = 'ERROR!!!';
                                        }
                                    $auth = $row_user['auth'];
                                        if ($row_user['auth'] == 0) {
                                            $auth = 'MD5';
                                        } elseif ($row_user['auth'] == 1) {
                                            $auth = 'SHA';
                                        } else {
                                            $auth = 'ERROR!!!';
                                        }
                                    $auth_pass = $row_user['auth_pass'];
                                    $priv = $row_user['priv'];
                                        if ($row_user['priv'] == 0) {
                                            $priv = 'DES';
                                        } elseif ($row_user['priv'] == 1) {
                                            $priv = 'AES';
                                        } else {
                                            $priv = 'ERROR!!!';
                                        }
                                    $priv_pass = $row_user['priv_pass'];
                                    $level = $row_user['level'];
                                        if ($row_user['level'] == 0) {
                                            $level = 'no auth, no priv';
                                        } elseif ($row_user['level'] == 1) {
                                            $level = 'auth,no priv';
                                        } elseif ($row_user['level'] == 2) {
                                            $level = 'auth,priv';
                                        } else {
                                            $level = 'ERROR!!!';
                                        }
                                    // Replace IDs in views column with names
                                    $views = explode(',', $row_user['views']);
                                    $view_names_list = array_map(function($id) use ($view_names) {
                                        return $view_names[$id] ?? $id;
                                    }, $views);
                                    $views_string = implode(', ', $view_names_list);

                                    echo "<tr>
                                        <td>
                                            <form method='POST' action=''>
                                                <input type='hidden' name='delete_id' value='{$id}' />
                                                <input type='submit' class='btn btn-outline-danger btn-sm' name='delete' value='Delete' />
                                            </form>
                                        </td>
                                        <td>{$id}</td>
                                        <td>{$user_name}</td>
                                        <td>{$acl}</td>
                                        <td>{$auth}</td>
                                        <td>{$auth_pass}</td>
                                        <td>{$priv}</td>
                                        <td>{$priv_pass}</td>
                                        <td>{$level}</td>
                                        <td>{$views_string}</td>
                                    </tr>";
                                }

                                echo "</tbody>
                                </table>";
                                ?>



                            <!--</div>
                        </div>-->
                    </p>
                    
		        </div>
	        
	    	</div>
	    	<!-- end info -->
       
       
           <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configure New User
		        </div>
		        
		        <div class="card-body">
                    
                    <form action="_assets/admin/admin-snmp-v3-user-config.php"  method="post">
                        <div class="form-group row">
		                    <label for="snmp_user_name" class="col-sm-2 col-form-label">USM User:</label>
		                    <div class="col-sm-10">
		                        <input type="text" maxlength="50" class="form-control" id="snmp_user_name" name="snmp_user_name" value="<?php //echo $user_name; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="snmp_user_acl" class="col-sm-2 col-form-label">User ACL:</label>
		                    <div class="col-sm-10">
                                <select class="form-control default_select" id="snmp_user_acl" name="snmp_user_acl">
                                    <option id="snmp_user_acl1" value="0" <?php //echo $chosen8; ?>>Read</option>
                                    <option id="snmp_user_acl2" value="1" <?php //echo $chosen9; ?>>Read &amp; Write</option>
                                </select>
                            </div>
		                </div>
                    
		                <div class="form-group row">
		                    <label for="snmp_auth_algorithm" class="col-sm-2 col-form-label">Auth Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_auth_algorithm" name="snmp_auth_algorithm">
		                        <option id="snmp_auth_algorithm1" value="0" <?php //echo $chosen1; ?>>MD5</option>
		                        <option id="snmp_auth_algorithm2" value="1" <?php //echo $chosen2; ?>>SHA</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_auth_password" class="col-sm-2 col-form-label">Auth Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" minlength="8" maxlength="100" class="form-control" id="snmp_auth_password" name="snmp_auth_password" value="<?php //echo $auth_password; ?>">
		                    </div>
		                </div>
		                <div class="form-group row">
		                    <label for="snmp_privacy_algorithm" class="col-sm-2 col-form-label">Privacy Algorithm:</label>
		                    <select class="form-control default_select" id="snmp_privacy_algorithm" name="snmp_privacy_algorithm">
		                        <option value="0" <?php //echo $chosen3; ?>>DES</option>
		                        <option value="1" <?php //echo $chosen4; ?>>AES</option>
		                    </select>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_privacy_password" class="col-sm-2 col-form-label">Privacy Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" minlength="8" maxlength="100" class="form-control" id="snmp_privacy_password" name="snmp_privacy_password" value="<?php //echo $privacy_password; ?>">
		                    </div>
		                </div>
		                
		                <div class="form-group row">
		                    <label for="snmp_security_level" class="col-sm-2 col-form-label">Security Level:</label>
		                    <div class="col-sm-10">
		                    <select class="form-control default_select" id="snmp_security_level" name="snmp_security_level">
		                        <option id="snmp_security_level1" value="0" <?php //echo $chosen5; ?>>no auth,no priv</option>
		                        <option id="snmp_security_level2" value="1" <?php //echo $chosen6; ?>>auth,no priv</option>
		                        <option id="snmp_security_level3" value="2" <?php //echo $chosen7; ?>>auth,priv</option>
		                    </select>
		                    </div>
		                </div>
                        
<!--
                        <div class="form-group row">
                            <label for="views" class="col-sm-2 col-form-label">Views:</label>

                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="a1" />
                                    <label class="form-check-label" for="a1">A1</label>
                                </div>
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="a2" />
                                    <label class="form-check-label" for="a2">A2</label>
                                </div>
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="b1" />
                                    <label class="form-check-label" for="b1">B1</label>
                                </div>
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="b2" />
                                    <label class="form-check-label" for="b2">B2</label>
                                </div>
                            </div>
                        </div>
-->
                          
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
                           
                        <div class="form-group row">
		                    <label for="snmp_context_name" class="col-sm-2 col-form-label">Context Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" style="pointer-events:none;" id="snmp_context_name" name="snmp_context_name" value="<?php echo $context_name; ?>" disabled>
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