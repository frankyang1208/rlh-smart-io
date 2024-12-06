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

<title>Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Configuration</h2>
           
		    <!-- form -->
		    <div class="card mb-4">
		        <div><b><h3>Backup and Export Device Configuration</h3></b></div>
		        <div class="card-footer bg-white">
		            
		            <form method="post" action="_assets/admin/admin-download.php"> 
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
            
            <br>
            <!-- form -->
		    <div class="card mb-4">
		        
		        <div><b><h3>Restore to Factory Settings</h3></b></div>
		        
		        <div class="card-footer bg-white">
					<div class="top_margin">
				            <button type="submit"  class="btn btn-primary btn-lg">Restore to Factory Settings</button>
		            </div>
                </div>
		    </div>
		    <!-- end form -->
			
		    <!-- the modals -->
			<?php require '_assets/includes/success-failure-modal-include.php'; ?>
			<!-- end the modals -->
		    
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>