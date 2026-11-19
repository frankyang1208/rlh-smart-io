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
$sql = "SELECT * FROM certificate FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$https = $row['http'];
$input = $row['input'];
$dnp = $row['dnp'];
$radius = $row['radius'];
$wpa    = $row['wpa'];
$mqtt    = $row['mqtt'];
$broker    = $row['broker'];

$http1 = $row['http1'];
$input1 = $row['input1'];
$dnp1 = $row['dnp1'];
$radius1 = $row['radius1'];
$wpa1    = $row['wpa1'];
$mqtt1   = $row['mqtt1'];
$broker1    = $row['broker1'];

$http2 = $row['http2'];
$input2 = $row['input2'];
$dnp2 = $row['dnp2'];
$radius2 = $row['radius2'];
$wpa2    = $row['wpa2'];
$mqtt2   = $row['mqtt2'];
$broker2    = $row['broker2'];

$checked1 = ($https == 1) ? 'checked="checked"' : '';
$checked2 = ($input == 1) ? 'checked="checked"' : '';
$checked3 = ($dnp == 1) ? 'checked="checked"' : '';
$checked4 = ($radius == 1) ? 'checked="checked"' : '';
$checked5 = ($wpa == 1) ? 'checked="checked"' : '';
$checked6 = ($mqtt == 1) ? 'checked="checked"' : '';
$checked7 = ($broker == 1) ? 'checked="checked"' : '';

$checked11 = ($http1== 1) ? 'checked="checked"' : '';
$checked12 = ($input1 == 1) ? 'checked="checked"' : '';
$checked13 = ($dnp1 == 1) ? 'checked="checked"' : '';
$checked14 = ($radius1 == 1) ? 'checked="checked"' : '';
$checked15 = ($wpa1 == 1) ? 'checked="checked"' : '';
$checked16 = ($mqtt1 == 1) ? 'checked="checked"' : '';
$checked17 = ($broker1 == 1) ? 'checked="checked"' : '';

$checked21 = ($http2== 1) ? 'checked="checked"' : '';
$checked22 = ($input2 == 1) ? 'checked="checked"' : '';
$checked23 = ($dnp2 == 1) ? 'checked="checked"' : '';
$checked24 = ($radius2 == 1) ? 'checked="checked"' : '';
$checked25 = ($wpa2 == 1) ? 'checked="checked"' : '';
$checked26 = ($mqtt2 == 1) ? 'checked="checked"' : '';
$checked27 = ($broker2 == 1) ? 'checked="checked"' : '';


mysqli_close($con);
?>



<?php require '_assets/includes/head-include.php'; ?>
    <script>
        function showPopup(message) {
            alert(message);
        }
    </script>
	
	<script>
        function submitForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
	    
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    if (response.message) {
                        showPopup(response.message); // Show the single message
                    }  else {
                        //showPopup(response[0].message);
                        // Loop through the response array and show each message in a popup
                        response.forEach(item => {
                            let fullmessage ="File " + item.filename + ": " + item.message;
                            showPopup(fullmessage);  // Call showPopup for each message
                        });
                    }
                } else {
                    showPopup("Upload failed. Server error.");
                }
            };
	    
            xhr.onerror = function () {
                showPopup("Upload failed. Network error.");
            };
	    
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
		
		function submitSelfForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
	    
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    showPopup(response.message);
                } else {
                    showPopup("Self-signed certificate failed to generate. Server error.");
                }
            };
	    
            xhr.onerror = function () {
                showPopup("Self-signed certificate failed to generate. Network error.");
            };
	    
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
        
        function submitDeleteForm(form) {
            var formData = new FormData(form);
            var xhr = new XMLHttpRequest();
            xhr.open("POST", form.action, true);
	    
            xhr.onload = function () {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    showPopup(response.message);
                } else {
                    showPopup("Request to delete certificate failed. Server error.");
                }
            };
	    
            xhr.onerror = function () {
                showPopup("Request to delete certificate failed. Server error.");
            };
	    
            xhr.send(formData);
            return false; // Prevent form from submitting the default way
        }
    </script>    
        
    <script>
        document.addEventListener('DOMContentLoaded', function() {
            document.getElementById('cert_file').addEventListener('change', function() {
                const fileList = document.getElementById('fileList');
                fileList.innerHTML = ''; // Clear the file list
                
                // Loop through each selected file and add the name to the list
                Array.from(this.files).forEach(file => {
                    const fileItem = document.createElement('div');
                    fileItem.textContent = file.name;
                    fileList.appendChild(fileItem);
                });
            });
        });
    </script>
        
<?php
function checkCertificates($paths, $message) {
    foreach ($paths as $path) {
        if (!file_exists($path)) {
            return "<span style='color: red;'>* $message are not present</span>";
        }
    }
    return "<span style='color: green;'>*** $message are present</span>";
}
$https_presence = checkCertificates(
    ['/etc/nginx/certs/ca.crt', '/etc/nginx/certs/server.crt', '/etc/nginx/certs/server.key'], 
    'HTTPS server certificates'
);

$input_presence = checkCertificates(
    ['/etc/ssl/input/certs/ca.crt', '/etc/ssl/input/certs/client.crt', '/etc/ssl/input/certs/client.key'], 
    'System Pairing certificates'
);

$dnp_presence = checkCertificates(
    ['/etc/ssl/dnp/certs/ca.crt', '/etc/ssl/dnp/certs/server.crt', '/etc/ssl/dnp/certs/server.key'], 
    'DNP Outstation (server) certificates'
);

$radius_presence = checkCertificates(
    ['/etc/ssl/radius/certs/ca.crt', '/etc/ssl/radius/certs/client.crt', '/etc/ssl/radius/certs/client.key'], 
    'Radius Client certificates'
);

$wpa_presence_client = checkCertificates(
    ['/etc/ssl/supplicant/certs/client.crt', '/etc/ssl/supplicant/certs/client.key', '/etc/ssl/supplicant/certs/ca.crt'], 
    '802.1x Supplicant certificates'
);

$mqtt_publisher_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/ca.crt'], 
    'MQTT Publisher CA certificate'
);

$mqtt_broker_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/broker-server.crt', '/etc/ssl/mqtt/certs/server.key', '/etc/ssl/mqtt/certs/ca.crt'], 
    'MQTT Broker certificates'
);

?>

    
<title>Certs Management</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Certs Management
            <!-- Help link to manual -->
                <a href="manual.php?page=certificate.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            <div id="success_message" class="success_message">
                <p>
                    <?php 
                        $success_message_self = $_SESSION['success_message_self'];
                        echo $success_message_self;
                        unset($_SESSION['success_message_self']);
                    ?>
                </p>
            </div>
            <div id="success_message_upload" class="success_message">
                <p>
                    <?php 
                        $success_message_upload = $_SESSION['success_message_upload'];
                        echo $success_message_upload;
                        unset($_SESSION['success_message_upload']);
                    ?>
                </p>
            </div>
            <div class="card mb-4 p-3">
                <h3 class="font-weight-bold">Certificate Files Status:</h3>
                <ul class="list-unstyled ml-3">
                    <li><?php echo $https_presence; ?></li>
                    <li><?php echo $input_presence; ?></li>
                    <li><?php echo $dnp_presence; ?></li>
                    <li><?php echo $radius_presence; ?></li>
                    <li><?php echo $wpa_presence_client; ?></li>
                    <li><?php echo $mqtt_publisher_presence; ?></li>
                    <li><?php echo $mqtt_broker_presence; ?></li>
                </ul>
            </div>
			<div class="card mb-4 top_margin"> 
		        <div><b><h3>Download Certificates</h3></b></div>
		        <div class="card-footer bg-white">
		            <form method="post" action="_assets/admin/admin-download-certs.php"> 
			            <div>
			                <button type="submit" id="download_file_button" class="btn btn-primary btn-lg">Download</button>
			            </div>      
			        </form>
		        </div>
            </div>    
            <div class="card mb-4 top_margin">    
			    <div><b><h3>Self-signed Certificate Generate</h3></b></div>
		        <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-self-signed.php" method="post" onsubmit="return submitSelfForm(this);"> 
                        <div>
			            	<input type="submit" class="btn btn-primary btn-lg" value="Generate" name="selfgenerate" id="upload_key_button">
			            </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server" name="https_server" <?php echo $checked1; ?>>
		                    <label class="form-check-label" for="https_server">
		                        HTTPS (Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client" name="input_tls_client" <?php echo $checked2; ?>>
		                    <label class="form-check-label" for="input_tls_client">
		                        Pairing TLS (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server" name="dnp_tls_server" <?php echo $checked3; ?>>
		                    <label class="form-check-label" for="dnp_tls_server">
		                        DNP TLS (Outstation/Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client" name="radius_auth_client" <?php echo $checked4; ?>>
		                    <label class="form-check-label" for="radius_auth_client">
		                        Web Access By Radius Client
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant" name="wpa_supplicant" <?php echo $checked5; ?>>
		                    <label class="form-check-label" for="wpa_supplicant">
		                        802.1x Supplicant (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt" name="mqtt" <?php echo $checked6; ?>>
		                    <label class="form-check-label">
		                        MQTT Publisher (ca.crt)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker" name="broker" <?php echo $checked7; ?>>
		                    <label class="form-check-label">
		                        MQTT Broker (Server & ca.crt)
		                    </label>
                        </div>
                        <br>
                        <div class="alert alert-warning alert-dismissible " style="max-width: 800px;">
                    	   Generate a new set of self-signed certificates and will replace the previous ones, it will take a few seconds.
                           <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                        </div>                        
                    </form>
		        </div>
		    </div>
			
		    <div class="card mb-4 top_margin"> 
		        
		        <div><b><h3>Certificate File Upload</h3></b></div>
		        
		        <div class="card-footer bg-white">
                    <!--
		            <form action="upload_cert.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                    -->
                    <form action="_assets/admin/admin-upload-cert.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                        <input type="file" name="cert_file[]" id="cert_file" accept=".crt,.key" multiple>
                        <div id="fileList"></div> <!-- This div will show the file names -->
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button"  name="uploadgenerate" >
			            </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server1" name="https_server1" <?php echo $checked11; ?>>
		                    <label class="form-check-label" for="https_server">
		                        HTTPS (Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client1" name="input_tls_client1" <?php echo $checked12; ?>>
		                    <label class="form-check-label" for="input_tls_client">
		                        Pairing TLS (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server1" name="dnp_tls_server1" <?php echo $checked13; ?>>
		                    <label class="form-check-label" for="dnp_tls_server">
		                        DNP TLS (Outstation/Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client1" name="radius_auth_client1" <?php echo $checked14; ?>>
		                    <label class="form-check-label" for="radius_auth_client">
		                        Web Access By Radius Client
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant1" name="wpa_supplicant1" <?php echo $checked15; ?>>
		                    <label class="form-check-label" for="wpa_supplicant1">
		                        802.1x Supplicant (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt1" name="mqtt1" <?php echo $checked16; ?>>
		                    <label class="form-check-label">
		                        MQTT Publisher (ca.crt)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker1" name="broker1" <?php echo $checked17; ?>>
		                    <label class="form-check-label">
		                        MQTT Broker (Server & ca.crt)
		                    </label>
                        </div>
                        <br>
                        <div class="alert alert-warning alert-dismissible " style="max-width: 800px;">
                    	   Certificates and keys file names must be: ca.key, ca.crt, server.key, server.crt, client.key, client.crt. After uploading the previous files will be replaced.
                           <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                        </div>
                    </form>
					<br>
		        </div>
		    </div>
            
            <div class="card mb-4 top_margin"> 
			    <div><b><h3>Certificate Files Delete</h3></b></div>
		        <div class="card-footer bg-white">
                   
                    <form action="_assets/admin/admin-delete-certs.php" method="post" onsubmit="return submitDeleteForm(this);"> 
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Delete" name="deletecerts" id="delete_key_button" >
			            </div>
                        <br>
                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server" name="https_server" <?php echo $checked21; ?>>
		                    <label class="form-check-label" for="https_server">
		                        HTTPS (Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="input_tls_client" name="input_tls_client" <?php echo $checked22; ?>>
		                    <label class="form-check-label" for="input_tls_client">
		                        Pairing TLS (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server" name="dnp_tls_server" <?php echo $checked23; ?>>
		                    <label class="form-check-label" for="dnp_tls_server">
		                        DNP TLS (Outstation/Server)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client" name="radius_auth_client" <?php echo $checked24; ?>>
		                    <label class="form-check-label" for="radius_auth_client">
		                        Web Access By Radius Client
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant" name="wpa_supplicant" <?php echo $checked25; ?>>
		                    <label class="form-check-label" for="wpa_supplicant">
		                        802.1x Supplicant (Client)
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt" name="mqtt" <?php echo $checked26; ?>>
		                    <label class="form-check-label">
		                        MQTT Publisher
		                    </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker" name="broker" <?php echo $checked27; ?>>
		                    <label class="form-check-label">
		                        MQTT Broker
		                    </label>
                        </div>
                        <br>
                    </form>
		        </div>
		    </div>
            
		    <!-- the modals -->
			<?php require '_assets/includes/success-failure-modal-include.php'; ?>
			<!-- end the modals -->
		    
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>