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
$sql = "SELECT * FROM output WHERE id = 0;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$email = $row['email'];
$trap = $row['trap'];
$control = $row['control'];
$name = $row['name'];
$note = $row['note'];
$retain = $row['retain'];
$status = $row['status'];
$selected_input = $row['selected_input'];

$checked1 = ($email == 1) ? 'checked="checked"' : '';
$checked2 = ($trap == 1) ? 'checked="checked"' : '';
$checked = ['', '', ''];
$checked[$control] = 'checked="checked"';
list($checked3, $checked5, $checked6) = $checked;
$checked4 = ($retain == 1) ? 'checked="checked"' : '';

// get current values for page
$sql2 = "SELECT * FROM trap_alarm_on WHERE id = 1;";
$results2 = mysqli_query($con, $sql2);
$row2 = mysqli_fetch_assoc($results2);

// put sql info in variables
$enable_on            = $row2['enable'];
$version_on           = $row2['version'];
$source_ip_on         = $row2['source_ip'];
$community_on         = $row2['community'];
$enterprise_oid_on    = $row2['enterprise_oid'];
$agent_address_on     = $row2['agent_address'];
$generic_trap_t_on    = $row2['generic_trap_tn'];
$specific_trap_num_on = $row2['specific_trap_num'];
$trap_oid_on          = $row2['trap_oid'];
$trap_value_on        = $row2['trapvalue'];
$user_name_on         = $row2['user_name'];
$security_level_on    = $row2['security_level'];
$auth_on              = $row2['auth'];
$auth_psw_on          = $row2['auth_psw'];
$priv_on              = $row2['priv'];
$priv_psw_on          = $row2['priv_psw'];

$checked7 = ($enable_on == 1) ? 'checked="checked"' : '';

$sql3 = "SELECT * FROM trap_alarm_off WHERE id = 1;";
$results3 = mysqli_query($con, $sql3);
$row3 = mysqli_fetch_assoc($results3);

// put sql info in variables
$enable_off            = $row3['enable'];
$version_off           = $row3['version'];
$source_ip_off         = $row3['source_ip'];
$community_off         = $row3['community'];
$enterprise_oid_off    = $row3['enterprise_oid'];
$agent_address_off     = $row3['agent_address'];
$generic_trap_t_off    = $row3['generic_trap_t'];
$specific_trap_num_off = $row3['specific_trap_num'];
$trap_oid_off          = $row3['trap_oid'];
$trap_value_off        = $row3['trapvalue'];
$user_name_off         = $row3['user_name'];
$security_level_off    = $row3['security_level'];
$auth_off              = $row3['auth'];
$auth_psw_off          = $row3['auth_psw'];
$priv_off              = $row3['priv'];
$priv_psw_off          = $row3['priv_psw'];

$checked8 = ($enable_off == 1) ? 'checked="checked"' : '';
?>



<?php require '_assets/includes/head-include.php'; ?>
    <title>Relay 1 Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Relay 1 Configuration</h2>
            
            <div id="error_message_relay_1" class="error_message">
                <p>
                    <?php 
                        $error_message_relay = $_SESSION['error_message_relay'];
                        echo $error_message_relay;
                        unset($_SESSION['error_message_relay']);
                    ?>
                </p>
            </div>
            <div id="success_message_relay" class="success_message">
                <p>
                    <?php 
                        $success_message_relay = $_SESSION['success_message_relay'];
                        echo $success_message_relay;
                        unset($_SESSION['success_message_relay']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        <div class="card-body">
		            <form action="_assets/admin/admin-output-1.php"  method="post">
		            	
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="relay_name" name="relay_name" value="<?php echo $name; ?>">
		                    </div>
		                </div>
                        
                       <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Description:</label>
		                    <div class="col-sm-10">
		                        <textarea class="form-control" id="relay_description" name="relay_description" rows="3"  maxlength="100"><?php echo $note; ?></textarea>
		                    </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                        <div class="col-sm-2"><label class="col-form-label">Relay control:</label></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									  <input id="control_radio1" class="form-check-relay" type="radio" name="control_radio" value="0" <?php echo $checked3; ?>>
									  <label class="form-check-label">Turn off the relay.</label>
			            		    </div>
		                        </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                        <div class="col-sm-2"></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									  <input id="control_radio2" class="form-check-relay" type="radio" name="control_radio" value="1" <?php echo $checked5; ?>>
									  <label class="form-check-label">Turn on the relay.</label>
			            		    </div>
		                        </div>
		                </div>
		                    
		                <div class="form-group row mb-0">
		                        <div class="col-sm-2"></div>
		                        <div class="col-sm-10">
		                            <div class="form-check">
									    <input id="control_radio3" class="form-check-relay" type="radio" name="control_radio" value="2" <?php echo $checked6; ?>>
									    <label class="form-check-label"> Mapping to the input. </label>
                                        <select id="input_select" name="selected_input">
                                            <option value="0" <?php echo $selected_input == 0 ? 'selected' : ''; ?>>Input 1</option>
                                            <option value="1" <?php echo $selected_input == 1 ? 'selected' : ''; ?>>Input 2</option>
                                            <option value="2" <?php echo $selected_input == 2 ? 'selected' : ''; ?>>Input 3</option>
                                            <option value="3" <?php echo $selected_input == 3 ? 'selected' : ''; ?>>Input 4</option>
                                            <option value="4" <?php echo $selected_input == 4 ? 'selected' : ''; ?>>Input 5</option>
                                            <option value="5" <?php echo $selected_input == 5 ? 'selected' : ''; ?>>Input 6</option>
                                            <option value="6" <?php echo $selected_input == 6 ? 'selected' : ''; ?>>Input 7</option>
                                            <option value="7" <?php echo $selected_input == 7 ? 'selected' : ''; ?>>Input 8</option>
			            		        </select>
			            		   </div>
		                        </div>
		                </div>	
                        
                        <hr>
		  
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_email" name="relay_email" <?php echo $checked1; ?>>
		                            <label class="form-check-label">Send Email Alerts on State Change</label>
		                        </div>
		                    </div>
		                </div>
                        
                       <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_trap" name="relay_trap" <?php echo $checked2; ?>>
		                            <label class="form-check-label">Send Traps on State Change</label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="relay_retain" name="relay_retain" <?php echo $checked4; ?>>
		                            <label class="form-check-label">Retain Relay State on Disconnect</label>
		                        </div>
		                    </div>
		                </div>
                        
                        <hr>
                        
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Trap Alarm On:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="enable_trap_trigge_on" name="enable_trap_trigge_on" <?php echo $checked7; ?>>
		                            <label class="form-check-label">Enable SNMP Trap to Turn On the Relay</label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div id= "snmp_trap_alarm_on" style="display: none;">
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label"> SNMP Version:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="snmp_version_select_on" name="snmp_version_select_on">
		                                <option value="0" <?php echo $version_on == 0 ? 'selected' : ''; ?>>SNMPv1</option>
		                                <option value="1" <?php echo $version_on == 1 ? 'selected' : ''; ?>>SNMPv2c</option>
				                	    <option value="2" <?php echo $version_on == 2 ? 'selected' : ''; ?>>SNMPv3</option>
		                            </select>
                                </div>
		                    </div>
                            
                            <div id= "snmpv1_on" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Enterprise OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="enterprise_oid_on" placeholder="Enter Enterprise OID" value="<?php echo $enterprise_oid_on; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Agent Address:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="agent_address_on" placeholder="Enter Agent Address" value="<?php echo $agent_address_on; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" name="trap_type_select_on">
		                                    <option value="0"<?php echo $generic_trap_t_on == 0 ? 'selected' : ''; ?>>Cold Start</option>
                                            <option value="1"<?php echo $generic_trap_t_on == 1 ? 'selected' : ''; ?>>Warm Start</option>
                                            <option value="2"<?php echo $generic_trap_t_on == 2 ? 'selected' : ''; ?>>Link Down</option>
                                            <option value="3"<?php echo $generic_trap_t_on == 3 ? 'selected' : ''; ?>>Link Up</option>
                                            <option value="4"<?php echo $generic_trap_t_on == 4 ? 'selected' : ''; ?>>Authentication Failure</option>
                                            <option value="5"<?php echo $generic_trap_t_on == 5 ? 'selected' : ''; ?>>EGP Neighbor Loss</option>
                                            <option value="6"<?php echo $generic_trap_t_on == 6 ? 'selected' : ''; ?>>Enterprise Specific</option>
		                                </select>
                                    </div>
		                        </div>
                                    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Specific Trap Num:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="specific_trap_number_on" placeholder="Enter Specific Trap Number" value="<?php echo $specific_trap_num_on; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_on" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_on; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Community:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="community_on" placeholder="Enter community_on string (optional)" value="<?php echo $community_on; ?>">
		                            </div>
		                        </div>
                            </div>  <!-- end of snmpv1_on --> 
                            
                            <div id= "snmpv2c_on" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="trap_oid_v2_on" placeholder="Enter Trap OID" value="<?php echo $trap_oid_on; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap Value:</label>
		                            <div class="col-sm-10">
                                        <textarea class="form-control" name="trap_value_on" rows="3"  maxlength="100" placeholder="Enter trap values or varbinds"><?php echo $trap_value_on; ?>
                                        </textarea>
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_v2_on" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_on; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Community:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="community_v2_on" placeholder="Enter community string (optional)" value="<?php echo $community_on; ?>">
		                            </div>
		                        </div>
                            </div>  <!-- end of snmpv2c_on --> 
                            
                            <div id= "snmpv3_on" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="trap_oid_v3_on" placeholder="Enter Trap OID" value="<?php echo $trap_oid_on; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Username:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="user_name_on" placeholder="Enter SNMPv3 Username" value="<?php echo $user_name_on; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Security Level:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="security_level_select_on">
		                                    <option value="0"<?php echo $security_level_on == 0 ? 'selected' : ''; ?>>No Auth, No Priv</option>
                                            <option value="1"<?php echo $security_level_on == 1 ? 'selected' : '';  ?>>Auth, No Priv</option>
                                            <option value="2"<?php echo $security_level_on == 2 ? 'selected' : '';  ?>>Auth, Priv</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Authentication Protocol:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="auth_level_select_on">
		                                    <option value="0"<?php echo $auth_on == 0 ? 'selected' : ''; ?>>MD5</option>
                                            <option value="1"<?php echo $auth_on == 1 ? 'selected' : ''; ?>>SHA</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Authentication Password:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="auth_psw_on" placeholder="Enter Authentication Password" value="<?php echo $auth_psw_on; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Encryption Protocol:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="encryp_level_select_on">
		                                    <option value="0"<?php echo $priv_on == 0 ? 'selected' : ''; ?>>AES</option>
                                            <option value="1"<?php echo $priv_on == 1 ? 'selected' : ''; ?>>DES</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Privacy Password (Optional):</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="priv_psw_on" placeholder="Enter Privacy Password" value="<?php echo $priv_psw_on; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_v3_on" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_on; ?>">
		                            </div>
		                        </div> 
                            </div>  <!-- end of snmpv3_on --> 
                        </div>  <!-- end of snmp_trap_alarm_on -->  

                        <hr>
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Trap Alarm Off:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-relay" type="checkbox" id="enable_trap_trigge_off" name="enable_trap_trigge_off" <?php echo $checked8; ?>>
		                            <label class="form-check-label">Enable SNMP Trap to Turn Off the Relay</label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div id= "snmp_trap_alarm_off" style="display: none;">
                            <div class="form-group row">
		                        <label class="col-sm-2 col-form-label"> SNMP Version:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="snmp_version_select_off" name="snmp_version_select_off">
		                                <option value="0" <?php echo $version_off == 0 ? 'selected' : ''; ?>>SNMPv1</option>
		                                <option value="1" <?php echo $version_off == 1 ? 'selected' : ''; ?>>SNMPv2c</option>
				                	    <option value="2" <?php echo $version_off == 2 ? 'selected' : ''; ?>>SNMPv3</option>
		                            </select>
                                </div>
		                    </div>
                            
                            <div id= "snmpv1_off" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Enterprise OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="enterprise_oid_off" placeholder="Enter Enterprise OID" value="<?php echo $enterprise_oid_off; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Agent Address:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="agent_address_off" placeholder="Enter Agent Address" value="<?php echo $agent_address_off; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Generic Trap Type:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" name="trap_type_select_off">
		                                    <option value="0"<?php echo $generic_trap_t_off == 0 ? 'selected' : ''; ?>>Cold Start</option>
                                            <option value="1"<?php echo $generic_trap_t_off == 1 ? 'selected' : ''; ?>>Warm Start</option>
                                            <option value="2"<?php echo $generic_trap_t_off == 2 ? 'selected' : ''; ?>>Link Down</option>
                                            <option value="3"<?php echo $generic_trap_t_off == 3 ? 'selected' : ''; ?>>Link Up</option>
                                            <option value="4"<?php echo $generic_trap_t_off == 4 ? 'selected' : ''; ?>>Authentication Failure</option>
                                            <option value="5"<?php echo $generic_trap_t_off == 5 ? 'selected' : ''; ?>>EGP Neighbor Loss</option>
                                            <option value="6"<?php echo $generic_trap_t_off == 6 ? 'selected' : ''; ?>>Enterprise Specific</option>
		                                </select>
                                    </div>
		                        </div>
                                    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Specific Trap Num:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="specific_trap_number_off" placeholder="Enter Specific Trap Number" value="<?php echo $specific_trap_num_off; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_off" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_off; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Community:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="community_off" placeholder="Enter community_on string (optional)" value="<?php echo $community_off; ?>">
		                            </div>
		                        </div>
                            </div>  <!-- end of snmpv1_off --> 
                            
                            <div id= "snmpv2c_off" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="trap_oid_v2_off" placeholder="Enter Trap OID" value="<?php echo $trap_oid_off; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap Value:</label>
		                            <div class="col-sm-10">
                                        <textarea class="form-control" name="trap_value_off" rows="3"  maxlength="100" placeholder="Enter trap values or varbinds"><?php echo $trap_value_off; ?></textarea>
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_v2_off" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_off; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Community:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="community_v2_off" placeholder="Enter community_on string (optional)" value="<?php echo $community_off; ?>">
		                            </div>
		                        </div>
                            </div>  <!-- end of snmpv2c_off --> 
                            
                            <div id= "snmpv3_off" style="display: none;">    
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Trap OID:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="trap_oid_v3_off" placeholder="Enter Trap OID" value="<?php echo $trap_oid_off; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Username:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="user_name_off" placeholder="Enter SNMPv3 Username" value="<?php echo $user_name_off; ?>">
		                            </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Security Level:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="security_level_select_off">
		                                    <option value="0"<?php echo $security_level_off == 0 ? 'selected' : ''; ?>>No Auth, No Priv</option>
                                            <option value="1"<?php echo $security_level_off == 1 ? 'selected' : '';  ?>>Auth, No Priv</option>
                                            <option value="2"<?php echo $security_level_off == 2 ? 'selected' : '';  ?>>Auth, Priv</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Authentication Protocol:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="auth_level_select_off">
		                                    <option value="0"<?php echo $auth_off == 0 ? 'selected' : ''; ?>>MD5</option>
                                            <option value="1"<?php echo $auth_off == 1 ? 'selected' : ''; ?>>SHA</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Authentication Password:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="auth_psw_off" placeholder="Enter Authentication Password" value="<?php echo $auth_psw_off; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Encryption Protocol:</label>
		                             <div class="col-sm-10">
                                        <select class="form-control default_select" name="encryp_level_select_off">
		                                    <option value="0"<?php echo $priv_off == 0 ? 'selected' : ''; ?>>AES</option>
                                            <option value="1"<?php echo $priv_off == 1 ? 'selected' : ''; ?>>DES</option>
		                                </select>
                                    </div>
		                        </div>
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Privacy Password (Optional):</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="priv_psw_off" placeholder="Enter Privacy Password" value="<?php echo $priv_psw_off; ?>">
		                            </div>
		                        </div> 
                                
                                <div class="form-group row">
		                            <label class="col-sm-2 col-form-label">Source IP:</label>
		                            <div class="col-sm-10">
		                                <input type="text" class="form-control" name="source_ip_v3_off" placeholder="Enter trap source IP (optional)" value="<?php echo $source_ip_off; ?>">
		                            </div>
		                        </div> 
                            </div>  <!-- end of snmpv3_off --> 
                        </div>  <!-- end of snmp_trap_alarm_off -->                         
                            
		                
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		                
		            </form>
		        </div>
	        
	    	</div>
	    	<!-- end form -->
        </div>
    </div>
    
<script>
    // Get references to all radio buttons and the select element
    const radioControl1 = document.getElementById('control_radio1');
    const radioControl2 = document.getElementById('control_radio2');
    const radioControl3 = document.getElementById('control_radio3');
    const inputSelect = document.getElementById('input_select');
    
    
    // References to form elements
    const enableRelayTrapTriggerOn = document.getElementById('enable_trap_trigge_on');
    const snmpTrapAlarmOn = document.getElementById('snmp_trap_alarm_on');
    const snmpVersionSelectOn = document.getElementById('snmp_version_select_on');
    const snmpv1On = document.getElementById('snmpv1_on');
    const snmpv2cOn = document.getElementById('snmpv2c_on');
    const snmpv3On = document.getElementById('snmpv3_on');
    
     // Event Listener to toggle SNMP Trap Alarm section
     enableRelayTrapTriggerOn.addEventListener('change', () => {
         if (enableRelayTrapTriggerOn.checked) {
             snmpTrapAlarmOn.style.display = 'block';
             snmpVersionSelectOn.style.display = 'block';
             showSelectedSNMPVersionOn();
         } else {
             snmpTrapAlarmOn.style.display = 'none';
             hideAllSNMPVersionsOn(); // Hide all specific version sections when disabled
         }
     });
     
     // Event Listener to toggle specific SNMP version fields
     snmpVersionSelectOn.addEventListener('change', () => {
         const selectedVersionOn = snmpVersionSelectOn.value;
         hideAllSNMPVersionsOn();
         if (selectedVersionOn === '0') {
             snmpv1On.style.display = 'block';
         } else if (selectedVersionOn === '1') {
             snmpv2cOn.style.display = 'block';
         } else if (selectedVersionOn === '2') {
             snmpv3On.style.display = 'block';
         }
     });
     
     // Show the section corresponding to the selected SNMP version
     function showSelectedSNMPVersionOn() {
         hideAllSNMPVersionsOn(); // Hide all sections first
         const selectedVersionOn = snmpVersionSelectOn.value;
         if (selectedVersionOn === '0') {
             snmpv1On.style.display = 'block';
         } else if (selectedVersionOn === '1') {
             snmpv2cOn.style.display = 'block';
         } else if (selectedVersionOn === '2') {
             snmpv3On.style.display = 'block';
         }
     }
     
     // Helper function to hide all SNMP version sections
     function hideAllSNMPVersionsOn() {
         snmpv1On.style.display = 'none';
         snmpv2cOn.style.display = 'none';
         snmpv3On.style.display = 'none';
     }
     
     // References to form elements
     const enableRelayTrapTriggerOff = document.getElementById('enable_trap_trigge_off');
     const snmpTrapAlarmOff = document.getElementById('snmp_trap_alarm_off');
     const snmpVersionSelectOff = document.getElementById('snmp_version_select_off');
     const snmpv1Off = document.getElementById('snmpv1_off');
     const snmpv2cOff = document.getElementById('snmpv2c_off');
     const snmpv3Off = document.getElementById('snmpv3_off');
     
     // Event Listener to toggle SNMP Trap Alarm section
     enableRelayTrapTriggerOff.addEventListener('change', () => {
         if (enableRelayTrapTriggerOff.checked) {
             snmpTrapAlarmOff.style.display = 'block';
             snmpVersionSelectOff.style.display = 'block';
             showSelectedSNMPVersionOff();
         } else {
             snmpTrapAlarmOff.style.display = 'none';
             hideAllSNMPVersionsOff(); // Hide all specific version sections when disabled
         }
     });
     
     // Event Listener to toggle specific SNMP version fields
     snmpVersionSelectOff.addEventListener('change', () => {
         const selectedVersionOff = snmpVersionSelectOff.value;
         hideAllSNMPVersionsOff();
         if (selectedVersionOff === '0') {
             snmpv1Off.style.display = 'block';
         } else if (selectedVersionOff === '1') {
             snmpv2cOff.style.display = 'block';
         } else if (selectedVersionOff === '2') {
             snmpv3Off.style.display = 'block';
         }
     });
     
     // Show the section corresponding to the selected SNMP version
     function showSelectedSNMPVersionOff() {
         hideAllSNMPVersionsOff(); // Hide all sections first
         const selectedVersionOff = snmpVersionSelectOff.value;
         if (selectedVersionOff === '0') {
             snmpv1Off.style.display = 'block';
         } else if (selectedVersionOff === '1') {
             snmpv2cOff.style.display = 'block';
         } else if (selectedVersionOff === '2') {
             snmpv3Off.style.display = 'block';
         }
     }
     
     // Helper function to hide all SNMP version sections
     function hideAllSNMPVersionsOff() {
         snmpv1Off.style.display = 'none';
         snmpv2cOff.style.display = 'none';
         snmpv3Off.style.display = 'none';
     }
     
    // Function to enable or disable the select element based on the selected radio button
    function toggleSelect() {
        inputSelect.disabled = !radioControl3.checked;
    }

    // Add event listeners to all radio buttons
    radioControl1.addEventListener('change', toggleSelect);
    radioControl2.addEventListener('change', toggleSelect);
    radioControl3.addEventListener('change', toggleSelect);

    // Initialize the state on page load
    document.addEventListener('DOMContentLoaded', () => {
        toggleSelect();
        if (enableRelayTrapTriggerOn.checked) {
             snmpTrapAlarmOn.style.display = 'block';
        } else {
            snmpTrapAlarmOn.style.display = 'none';
        }
        // Trigger version change to set the correct section
        snmpVersionSelectOn.dispatchEvent(new Event('change'));
        
        if (enableRelayTrapTriggerOff.checked) {
             snmpTrapAlarmOff.style.display = 'block';
        } else {
            snmpTrapAlarmOff.style.display = 'none';
        }
        // Trigger version change to set the correct section
        snmpVersionSelectOff.dispatchEvent(new Event('change'));
    });
</script>
<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>