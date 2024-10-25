<?php require '_assets/includes/db-connection-include.php'; ?>

<script>
    function togglePhase2Auth() {
        var eapMethod = document.getElementById("cable_eap_method").value;
        var phase2Auth = document.getElementById("cable_phase2_auth");
        var password = document.getElementById("cable_passphrase");
        
        if (eapMethod === "TTLS" || eapMethod === "PEAP") {
            phase2Auth.disabled = false;
        } else {
            phase2Auth.disabled = true;
        }
        
        if (eapMethod === "TLS") {
            password.disabled = true;
        } else {
            password.disabled = false;
        }
    }
    
    window.onload = function() {
        togglePhase2Auth();
    };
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

$radius_sql = "SELECT * FROM radius_server FOR UPDATE;";
$radius_results = mysqli_query($con, $radius_sql);
$radius_row = mysqli_fetch_assoc($radius_results);

$radius_server_ip         = $radius_row['ip'];
$radius_auth_port         = $radius_row['auth_port'];
$radius_acct_port         = $radius_row['acct_port'];
$radius_shared_secret     = $radius_row['shared_key'];
$nas_identifier           = $radius_row['nas_id'];
$auth_timeout             = $radius_row['auth_timeout'];
$reauth_interval          = $radius_row['reauth_interval'];
$cable_eap_method         = $radius_row['eap'];
$cable_phase2_auth        = $radius_row['phase_2'];


if ($cable_eap_method == 'TLS') {
    $chosen2 = 'selected="selected"'; 
    $chosen3 = '';  
    $chosen4 = ''; 
    $chosen5 = ''; 
    $chosen6 = '';     
}
else if ($cable_eap_method == 'TTLS') {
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
else if ($cable_eap_method == 'MD5') {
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

<title>Radius Authentication Settings</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>
        <div class="content p-4">
            <h2 class="mb-4">Radius Authentication</h2>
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
            
            <form action="_assets/admin/admin-radius.php"  method="post">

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
                        <!--
                        <div class="form-group row">
		                    <label for="cable_eap_method" class="col-sm-2 col-form-label"> EAP Method:</label>
                            <div class="col-sm-10">
                                <select class="form-control default_select" id="cable_eap_method" name="cable_eap_method" onchange="togglePhase2Auth()">
                                        <option id="eap_method_type_cable_0" value="TLS"  <?php echo $chosen2; ?>>TLS</option>
                                        <option id="eap_method_type_cable_1" value="TTLS" <?php echo $chosen3; ?>>TTLS</option>
                                        <option id="eap_method_type_cable_2" value="PEAP"     <?php echo $chosen4; ?>>PEAP</option>
                                        <option id="eap_method_type_cable_3" value="MD5"  <?php echo $chosen5; ?>>MD5</option>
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
                        -->
                </div>
            </div>
            
            <div class="card mb-4">            
                        <div class="alert alert-warning alert-dismissible">
                        	If certificate is not available, you may upload it via the Certificates page.    &nbsp;&nbsp;&nbsp;
                            <a href="certificates.php" class="alert-link">Certificates >></a>.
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
		    </div> 
            <!-- end form -->            
        </div>
    </div>
    
<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>
