<?php require '_assets/includes/db-connection-include.php'; ?>

<script>
   function togglePhase2Auth() {
     var eapMethod = document.getElementById("cable_eap_method").value;
     var phase2Auth = document.getElementById("cable_phase2_auth");

     if (eapMethod === "EAP-TTLS" || eapMethod === "PEAP") {
       phase2Auth.disabled = false;
     } else {
       phase2Auth.disabled = true;
     }
   }
   
   function togglePhase2Auth2() {
     var eapMethod = document.getElementById("fiber_eap_method").value;
     var phase2Auth = document.getElementById("fiber_phase2_auth");

     if (eapMethod === "EAP-TTLS" || eapMethod === "PEAP") {
       phase2Auth.disabled = false;
     } else {
       phase2Auth.disabled = true;
     }
   }
</script>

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
$cable_sql = "SELECT * FROM wap_supplicant FOR UPDATE;";
$cable_results = mysqli_query($con, $cable_sql);
$cable_row = mysqli_fetch_assoc($cable_results);

//$fiber_sql = "SELECT * FROM wap_supplicant WHERE id = 2 FOR UPDATE;";
//$fiber_results = mysqli_query($con, $fiber_sql);
//$fiber_row = mysqli_fetch_assoc($fiber_results);

$radius_sql = "SELECT * FROM radius_server FOR UPDATE;";
$radius_results = mysqli_query($con, $radius_sql);
$radius_row = mysqli_fetch_assoc($radius_results);


// put sql info in variables
//$cable_8021x_enable = $cable_row['enable'];
$cable_eap_method = $cable_row['eap'];
$cable_phase2_auth = $cable_row['phase_2'];
$cable_identity = $cable_row['identity'];
$cable_anonymous_identity = $cable_row['anonymous_id'];
$cable_passphrase = $cable_row['passphrase'];
//$cable_auth_timeout    = $cable_row['auth_timeout'];
//$cable_auth_interval   = $cable_row['reauth_interval'];

//$fiber_8021x_enable       = $fiber_row['enable'];
//$fiber_eap_method         = $fiber_row['eap'];
//$fiber_phase2_auth        = $fiber_row['phase_2'];
//$fiber_identity           = $fiber_row['identity'];
//$fiber_anonymous_identity = $fiber_row['anonymous_id'];
//$fiber_passphrase         = $fiber_row['passphrase'];
//$fiber_auth_timeout       = $fiber_row['auth_timeout'];
//$fiber_auth_interval      = $fiber_row['reauth_interval'];

$radius_server_ip         = $radius_row['ip'];
$radius_auth_port         = $radius_row['auth_port'];
$radius_acct_port         = $radius_row['acct_port'];
$radius_shared_secret     = $radius_row['shared_key'];
$nas_identifier           = $radius_row['nas_id'];
$auth_timeout             = $radius_row['auth_timeout'];
$reauth_interval          = $radius_row['reauth_interval'];


//if ($cable_8021x_enable == 1) {
//    $checked1 = 'checked="checked"';
//}
//else {
//    $checked1 = '';
//}

if ($cable_eap_method == 'EAP-TLS') {
    $chosen2 = 'selected="selected"'; 
    $chosen3 = '';  
    $chosen4 = ''; 
    $chosen5 = ''; 
    $chosen6 = '';     
}
else if ($cable_eap_method == 'EAP-TTLS') {
    $chosen2 = ''; 
    $chosen3 = 'selected="selected"';  
    $chosen4 = ''; 
    $chosen5 = ''; 
    $chosen6 = '';      
}
else if ($cable_eap_method == 'PEAP') {
    $chosen2 = ''; 
    $chosen3 = '';  
    $chosen4 = 'selected="selected"'; 
    $chosen5 = ''; 
    $chosen6 = '';      
}
else if ($cable_eap_method == 'EAP-MD5') {
    $chosen2 = ''; 
    $chosen3 = '';  
    $chosen4 = ''; 
    $chosen5 = 'selected="selected"'; 
    $chosen6 = '';      
}
else if ($cable_eap_method == 'LEAP') {
    $chosen2 = ''; 
    $chosen3 = '';  
    $chosen4 = ''; 
    $chosen5 = ''; 
    $chosen6 = 'selected="selected"';      
}


if ($cable_phase2_auth == 'MSCHAPV2') {
    $chosen7  = 'selected="selected"'; 
    $chosen8  = '';  
    $chosen9  = ''; 
    $chosen10 = ''; 
    $chosen11 = '';     
}
else if ($cable_phase2_auth == 'PAP') {
    $chosen7  = ''; 
    $chosen8  = 'selected="selected"';  
    $chosen9  = ''; 
    $chosen10 = ''; 
    $chosen11 = '';      
}
else if ($cable_phase2_auth == 'CHAP') {
    $chosen7  = ''; 
    $chosen8  = '';  
    $chosen9  = 'selected="selected"'; 
    $chosen10 = ''; 
    $chosen11 = '';      
}
else if ($cable_phase2_auth == 'GTC') {
    $chosen7  = ''; 
    $chosen8  = '';  
    $chosen9  = ''; 
    $chosen10 = 'selected="selected"'; 
    $chosen11 = '';      
}
else if ($cable_phase2_auth == 'MD5') {
    $chosen7  = ''; 
    $chosen8  = '';  
    $chosen9  = ''; 
    $chosen10 = ''; 
    $chosen11 = 'selected="selected"';      
}

//if ($fiber_8021x_enable == 1) {
//    $checked51 = 'checked="checked"';
//}
//else {
//    $checked51 = '';
//}
//
//if ($fiber_eap_method == 'EAP-TLS') {
//    $chosen52 = 'selected="selected"'; 
//    $chosen53 = '';  
//    $chosen54 = ''; 
//    $chosen55 = ''; 
//    $chosen56 = '';     
//}
//else if ($fiber_eap_method == 'EAP-TTLS') {
//    $chosen52 = ''; 
//    $chosen53 = 'selected="selected"';  
//    $chosen54 = ''; 
//    $chosen55 = ''; 
//    $chosen56 = '';      
//}
//else if ($fiber_eap_method == 'PEAP') {
//    $chosen52 = ''; 
//    $chosen53 = '';  
//    $chosen54 = 'selected="selected"'; 
//    $chosen55 = ''; 
//    $chosen56 = '';      
//}
//else if ($fiber_eap_method == 'EAP-MD5') {
//    $chosen52 = ''; 
//    $chosen53 = '';  
//    $chosen54 = ''; 
//    $chosen55 = 'selected="selected"'; 
//    $chosen56 = '';      
//}
//else if ($fiber_eap_method == 'LEAP') {
//    $chosen52 = ''; 
//    $chosen53 = '';  
//    $chosen54 = ''; 
//    $chosen55 = ''; 
//    $chosen56 = 'selected="selected"';      
//}
//
//if ($fiber_phase2_auth == 'MSCHAPV2') {
//    $chosen57  = 'selected="selected"'; 
//    $chosen58  = '';  
//    $chosen59  = ''; 
//    $chosen60 = ''; 
//    $chosen61 = '';     
//}
//else if ($fiber_phase2_auth == 'PAP') {
//    $chosen57 = ''; 
//    $chosen58 = 'selected="selected"';  
//    $chosen59 = ''; 
//    $chosen60 = ''; 
//    $chosen61 = '';      
//}
//else if ($fiber_phase2_auth == 'CHAP') {
//    $chosen57 = ''; 
//    $chosen58 = '';  
//    $chosen59 = 'selected="selected"'; 
//    $chosen60 = ''; 
//    $chosen61 = '';      
//}
//else if ($fiber_phase2_auth == 'GTC') {
//    $chosen57 = ''; 
//    $chosen58 = '';  
//    $chosen59 = ''; 
//    $chosen60 = 'selected="selected"'; 
//    $chosen61 = '';      
//}
//else if ($fiber_phase2_auth == 'MD5') {
//    $chosen57 = ''; 
//    $chosen58 = '';  
//    $chosen59 = ''; 
//    $chosen60 = ''; 
//    $chosen61 = 'selected="selected"';      
//}
?>


<?php
    if (file_exists('/etc/ssl/certs/ca.key')) {
        $ca_key_presence = 'CA private key is present';
    } else {
        $ca_key_presence = 'CA private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/ca.crt')) {
        $ca_crt_presence = 'CA certificate is present';
    } else {
        $ca_crt_presence = 'CA certificate is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/client.key')) {
        $client_key_presence = 'Client private key is present';
    } else {
        $client_key_presence = 'Client private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/client.crt')) {
        $client_crt_presence = 'Client certificate is present';
    } else {
        $client_crt_presence = 'Client certificate is NOT present'; 
    }
?>


<?php require '_assets/includes/head-include.php'; ?>

<title>802.1x Authentication Settings</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">802.1x Authentication</h2>
            <div id="error_message_wap" class="error_message">
                <p>
                    <?php 
                        $error_message_wap = $_SESSION['error_message_wap'];
                        echo $error_message_wap;
                    ?>
                </p>
            </div>
            <div id="success_message_wap" class="success_message">
                <p>
                    <?php 
                        $success_message_wap = $_SESSION['success_message_wap'];
                        echo $success_message_wap;
                    ?>
                </p>
            </div>
            
            <div class="card mb-4">  
                <div class="card-header bg-white font-weight-bold">
		           Copper & Fiber Ports
		        </div>
                <div class="card-body">     
		            <form action="_assets/admin/admin-wap-supplicant.php"  method="post">
                        <!--
                        <div class="form-group row mb-0">
                            <label class="col-sm-2 col-form-label"> </label>
                            <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="cable_8021x_enable" name="cable_8021x_enable" <?php echo $checked1; ?>>
		                            <label class="form-check-label" for="cable_8021x_enable">
		                                Enable 802.1x 
		                            </label>
		                        </div>
                            </div>
		                </div>
                        -->
                        <div class="form-group row">
		                    <label for="cable_eap_method" class="col-sm-2 col-form-label"> EAP Method:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_eap_method" name="cable_eap_method" onchange="togglePhase2Auth()">
                                        <option id="eap_method_type_cable_0" value="EAP-TLS"  <?php echo $chosen2; ?>>EAP-TLS</option>
                                        <option id="eap_method_type_cable_1" value="EAP-TTLS" <?php echo $chosen3; ?>>EAP-TTLS</option>
                                        <option id="eap_method_type_cable_2" value="PEAP"     <?php echo $chosen4; ?>>PEAP</option>
                                        <option id="eap_method_type_cable_3" value="EAP-MD5"  <?php echo $chosen5; ?>>EAP-MD5</option>
                                        <option id="eap_method_type_cable_4" value="LEAP"     <?php echo $chosen6; ?>>LEAP</option>
                                </select>
                            </div>
		                </div>
                            
                        <div class="form-group row">
		                    <label for="cable_phase2_auth" class="col-sm-2 col-form-label"> Phase 2 Auth (Inner Auth):</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_phase2_auth" name="cable_phase2_auth" disabled>
                                        <option id="phase2-auth_cable_0" value="MSCHAPV2"  <?php echo $chosen7; ?>>MSCHAPV2</option>
                                        <option id="phase2-auth_cable_1" value="PAP"       <?php echo $chosen8; ?>>PAP</option>
                                        <option id="phase2-auth_cable_2" value="CHAP"      <?php echo $chosen9; ?>>CHAP</option>
                                        <option id="phase2-auth_cable_3" value="GTC"       <?php echo $chosen10; ?>>GTC</option>
                                        <option id="phase2-auth_cable_4" value="MD5"       <?php echo $chosen11; ?>>MD5</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="cable_identity" class="col-sm-2 col-form-label">Identity:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="cable_identity" name="cable_identity" value="<?php echo $cable_identity; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="cable_anonymous_identity" class="col-sm-2 col-form-label">Anonymous Identity:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="cable_anonymous_identity" name="cable_anonymous_identity" value="<?php echo $cable_anonymous_identity; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="cable_passphrase" class="col-sm-2 col-form-label">Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="cable_passphrase" name="cable_passphrase" value="<?php echo $cable_passphrase; ?>" maxlength="249" required>
		                    </div>
		                </div>
                        
                </div>
            </div> 
            <!--
            <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		           Fiber Port
		        </div>
                <div class="card-body">    
                        <div class="form-group row mb-0">
                            <label for="form-check" class="col-sm-2 col-form-label"></label>
                            <div class="col-sm-10">
		                    <div class="form-check">
		                        <input class="form-check-input" type="checkbox" id="fiber_8021x_enable" name="fiber_8021x_enable" <?php echo $checked51; ?>>
		                        <label class="form-check-label" for="fiber_8021x_enable">
		                            Enable 802.1x 
		                        </label>
		                    </div>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="fiber_eap_method" class="col-sm-2 col-form-label"> EAP Method:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="fiber_eap_method" name="fiber_eap_method" onchange="togglePhase2Auth2()">
                                        <option id="eap_method_type_fiber_0" value="EAP-TLS"  <?php echo $chosen52; ?>>EAP-TLS</option>
                                        <option id="eap_method_type_fiber_1" value="EAP-TTLS" <?php echo $chosen53; ?>>EAP-TTLS</option>
                                        <option id="eap_method_type_fiber_2" value="PEAP"     <?php echo $chosen54; ?>>PEAP</option>
                                        <option id="eap_method_type_fiber_3" value="EAP-MD5"  <?php echo $chosen55; ?>>EAP-MD5</option>
                                        <option id="eap_method_type_fiber_4" value="LEAP"     <?php echo $chosen56; ?>>LEAP</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="fiber_phase2_auth" class="col-sm-2 col-form-label"> Phase 2 Auth (Inner Auth):</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="fiber_phase2_auth" name="fiber_phase2_auth" disabled>
                                        <option id="phase2-auth_fiber_0" value="MSCHAPV2"  <?php echo $chosen57; ?>>MSCHAPV2</option>
                                        <option id="phase2-auth_fiber_1" value="PAP"       <?php echo $chosen58; ?>>PAP</option>
                                        <option id="phase2-auth_fiber_2" value="CHAP"      <?php echo $chosen59; ?>>CHAP</option>
                                        <option id="phase2-auth_fiber_3" value="GTC"       <?php echo $chosen60; ?>>GTC</option>
                                        <option id="phase2-auth_fiber_4" value="MD5"       <?php echo $chosen60; ?>>MD5</option>
                                </select>
                            </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="fiber_identity" class="col-sm-2 col-form-label">Identity:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="fiber_identity" name="fiber_identity" value="<?php echo $fiber_identity; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="fiber_anonymous_identity" class="col-sm-2 col-form-label">Anonymous Identity:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="fiber_anonymous_identity" name="fiber_anonymous_identity" value="<?php echo $fiber_anonymous_identity; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="fiber_passphrase" class="col-sm-2 col-form-label">Password:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="fiber_passphrase" name="fiber_passphrase" value="<?php echo $fiber_passphrase; ?>">
		                    </div>
		                </div>
                </div>
            </div>
            -->
            
            <div class="card mb-4">
                <div class="card-header bg-white font-weight-bold">
		               RADIUS Server Settings
		        </div>
                <div class="card-body">   
                        <div class="form-group row">
		                    <label for="radius_server_ip" class="col-sm-2 col-form-label">Server IP:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="radius_server_ip" name="radius_server_ip" value="<?php echo $radius_server_ip; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="radius_auth_port" class="col-sm-2 col-form-label">Auth Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="radius_auth_port" name="radius_auth_port" value="<?php echo $radius_auth_port; ?>" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="radius_acct_port" class="col-sm-2 col-form-label">Acct Port:</label>
		                    <div class="col-sm-10">
		                        <input type="number" class="form-control" id="radius_acct_port" name="radius_acct_port" value="<?php echo $radius_acct_port; ?>" required>
		                    </div>
		                </div>                        
                        
                        <div class="form-group row">
		                    <label for="radius_shared_secret" class="col-sm-2 col-form-label">Shared Secret:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="radius_shared_secret" name="radius_shared_secret" value="<?php echo $radius_shared_secret; ?>" maxlength="249" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="nas_identifier" class="col-sm-2 col-form-label">NAS Identifier:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="nas_identifier" name="nas_identifier" value="<?php echo $nas_identifier; ?>" maxlength="49" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="auth_timeout" class="col-sm-2 col-form-label">Auth Timeout (s):</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="auth_timeout" name="auth_timeout" value="<?php echo $auth_timeout; ?>" required>
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label for="reauth_interval" class="col-sm-2 col-form-label">Re-auth Interval(s):</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="reauth_interval" name="reauth_interval" value="<?php echo $reauth_interval; ?>" required>
		                    </div>
		                </div>
                </div>
            </div>                
            <div class="card mb-4">            
                        <div class="alert alert-warning alert-dismissible">
                        	If certificate is not available, you may upload it via the Certificates page.
                        </div> 
                        <div class="form-group row">
                            <label for="message_cable" class="col-sm-2 col-form-label">Private Key file:</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $client_key_presence ?></span>
                            </div>
                            <label for="message_cable" class="col-sm-2 col-form-label">CA Certificate::</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $ca_crt_presence ?></span>
                            </div>
                            <label for="message_cable" class="col-sm-2 col-form-label">Client Certificate::</label>
                            <div class="col-sm-10">
                                <span class="form-control-plaintext" id="message_cable"><?php echo $client_crt_presence ?></span>
                            </div>
                        </div>
            </div>
            <div class="card mb-4">
            
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
		            </form>
                      <!-- end form -->
		    </div>    
            
        </div>
    </div>
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
