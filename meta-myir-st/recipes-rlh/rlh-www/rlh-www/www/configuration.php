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
                    showPopup(response.message);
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
<title>Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Configuration</h2>
            
            <!-- top of the page alert -->
            <div class="alert alert-warning alert-dismissible">
            	 Only .csv files which was downloaded from other device can be uploaded for configuration.
            	<button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
            </div>
            <!-- end top of the page alert -->

		    <!-- form -->
		    <div class="card mb-4">
		        <div><b>Backup and Export Device Configuration</b></div>
		        <div class="card-footer bg-white">
		            
		            <form method="post" action="../download/smart_db.csv" enctype="multipart/form-data" id="download_form"> 
			            <div class="top_margin">
				            <button type="submit" id="download_file_button" class="btn btn-primary btn-lg">Download</button>
			            </div>      
				    </form>
		            
		        </div>
		    </div>
		    <!-- end form -->
		    
		    <!-- form -->
		    <div class="card mb-4">
		        
		        <div><b>Import Device Configuration file: smart_db.csv</b></div>
		        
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
			
			<div class="card mb-4">
			    <div><b>HTTPS Certificate Generate</b></div>
		        <div class="card-footer bg-white">
		            <form action="self-signed.php" method="post" onsubmit="return submitSelfForm(this);">
					    
						<div class="alert alert-warning alert-dismissible">
                    	   Generate a new self-signed certificate and key, it will take a few seconds.
                        </div>
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Generate" id="upload_key_button">
			            </div>
                    </form>
		        </div>
		    </div>
			
		    <div class="card mb-4">
		        
		        <div><b>HTTPS Certificate File Configuration Upload</b></div>
		        
		        <div class="card-footer bg-white">
		            <form action="upload_cert.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
					    <label>SSL Certificate file ( e.g. 'yourdomain.crt')</label>
						<br>
                        <input type="file" name="cert_file" id="cert_file" accept=".crt">
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button">
			            </div>
                    </form>
                    
				   
					<br>
					<!-- form -->
					<form action="upload_key.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
					    <label>SSL Certificate Key file ( e.g. 'yourdomain.key')</label>
						<br>
                        <input type="file" name="key_file" id="key_file" accept=".key">
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload" id="upload_key_button">
			            </div>
                    </form>
		            <!-- end form -->
		        </div>
		    </div>
		    
		    
		    <!-- the modals -->
			<?php require '_assets/includes/success-failure-modal-include.php'; ?>
			<!-- end the modals -->
		    
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>