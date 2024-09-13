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
                    //showPopup(response[0].message);
                    // Loop through the response array and show each message in a popup
                    response.forEach(item => {
                        let fullmessage ="File " + item.filename + ": " + item.message;
                        showPopup(fullmessage);  // Call showPopup for each message
                    });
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
    </script>
    
    
<?php
    if (file_exists('/etc/ssl/certs/ca.key')) {
        $ca_key_presence = 'Root CA private key is present';
    } else {
        $ca_key_presence = 'Root CA private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/ca.crt')) {
        $ca_crt_presence = 'Root CA certificate is present';
    } else {
        $ca_crt_presence = 'Root CA certificate is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/server.key')) {
        $server_key_presence = 'Server private key is present';
    } else {
        $server_key_presence = 'Server private key is NOT present'; 
    }
    
    if (file_exists('/etc/ssl/certs/server.crt')) {
        $server_crt_presence = 'Server certificate is present';
    } else {
        $server_crt_presence = 'Server certificate is NOT present'; 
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
    
<title>Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Configuration</h2>
            <div class="card mb-4">
                <strong><h3>Certificate file Presence Status: </h3></strong>
                &nbsp;&nbsp;&nbsp;<?php echo $ca_key_presence; ?>
                <br>
                &nbsp;&nbsp;&nbsp;<?php echo $ca_crt_presence; ?>
                <br>
                &nbsp;&nbsp;&nbsp;<?php echo $server_key_presence; ?>
                <br>
                &nbsp;&nbsp;&nbsp;<?php echo $server_crt_presence; ?>
                <br>
                &nbsp;&nbsp;&nbsp;<?php echo $client_key_presence; ?>
                <br>
                &nbsp;&nbsp;&nbsp;<?php echo $client_crt_presence; ?>
            </div>
           
		    <!-- form -->
		    <div class="card mb-4">
		        <div><b><h3>Backup and Export Device Configuration</h3></b></div>
		        <div class="card-footer bg-white">
		            
		            <form method="post" action="../download/smart_db.csv" enctype="multipart/form-data" id="download_form"> 
			            <div class="top_margin">
				            <button type="submit" id="download_file_button" class="btn btn-primary btn-lg">Download</button>
			            </div>      
				    </form>
                    
                    <br>
                    
                    <!-- top of the page alert -->
                    <div class="alert alert-warning alert-dismissible">
                    	 Only .csv files which was downloaded from other device can be uploaded for configuration.
                    	<button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                    </div>
                    <!-- end top of the page alert -->
		            
		        </div>
		    </div>
		    <!-- end form -->
		    
		    <!-- form -->
		    <div class="card mb-4">
		        
		        <div><b><h3>Import Device Configuration file: smart_db.csv</h3></b></div>
		        
		        <div class="card-footer bg-white">
					<form action="upload.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                        <input type="file" name="csv_file" id="csv_file" accept=".csv">
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button">
			            </div>
                    </form>
		            
		        </div>
		    </div>
		    <!-- end form -->
			
			<div class="card mb-2">
			    <div><b><h3>Self-signed Certificate Generate</h3></b></div>
		        <div class="card-footer bg-white">
		            <form action="self-signed.php" method="post" onsubmit="return submitSelfForm(this);">
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Generate" id="upload_key_button">
			            </div>
                        <br>
                        <div class="alert alert-warning alert-dismissible">
                    	   Generate a new set of self-signed certificates and keys and will replace the previous ones, it will take a few seconds.
                        </div>                        
                    </form>
		        </div>
		    </div>
			
		    <div class="card mb-4">
		        
		        <div><b><h3>Certificate File Upload</h3></b></div>
		        
		        <div class="card-footer bg-white">
		            <form action="upload_cert.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                        <input type="file" name="cert_file[]" id="cert_file" accept=".crt,.key" multiple>
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button">
			            </div>
                        <br>
                        <div class="alert alert-warning alert-dismissible">
                    	   Certificates and keys file names must be: ca.key, ca.crt, server.key, server.crt, client.key, client.crt. After uploading the previous files will be replaced.
                        </div>
                    </form>
                    
				   
					<br>
					<!-- form 
					<form action="upload_key.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
					    <label>Certificate Key file ( e.g. 'yourdomain.key')</label>
						<br>
                        <input type="file" name="key_file" id="key_file" accept=".key">
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button">
			            </div>
                    </form>
		             end form -->
		        </div>
		    </div>
		    
		    
		    <!-- the modals -->
			<?php require '_assets/includes/success-failure-modal-include.php'; ?>
			<!-- end the modals -->
		    
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>