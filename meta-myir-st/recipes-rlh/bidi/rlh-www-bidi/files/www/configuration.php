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
?>
<?php require '_assets/includes/head-include.php'; ?>

<title>Backup and Export</title>
<style>
/* Progress bar animations */
.progress {
    height: 25px;
    margin-bottom: 20px;
}

.progress-bar {
    transition: width 0.3s ease;
}

/* Alert styling */
.alert ul {
    margin-bottom: 0;
    padding-left: 20px;
}

/* File input styling */
.form-control-file {
    padding: 10px;
    border: 2px dashed #dee2e6;
    border-radius: 5px;
    background-color: #f8f9fa;
}

.form-control-file:hover {
    border-color: #007bff;
    background-color: #e9f7fe;
}

/* Responsive adjustments */
@media (max-width: 768px) {
    .progress {
        height: 20px;
    }
    
    .btn-lg {
        width: 100%;
        margin-bottom: 10px;
    }
}

/* Add to your existing styles */
#uploadStatus {
    font-size: 0.95rem;
    line-height: 1.5;
}

#uploadStatus .small {
    font-size: 0.85rem;
    color: #666;
}

#uploadMessage {
    transition: all 0.3s ease;
}

.progress-bar {
    font-size: 0.9rem;
    line-height: 30px;
    text-shadow: 1px 1px 1px rgba(0,0,0,0.3);
}

.bg-success { background-color: #28a745 !important; }
.bg-info { background-color: #17a2b8 !important; }
.bg-warning { background-color: #ffc107 !important; }
.bg-danger { background-color: #dc3545 !important; }

/* 验证结果样式 */
#validationResult pre {
    font-family: 'Consolas', 'Monaco', monospace;
    font-size: 0.85rem;
    line-height: 1.4;
    white-space: pre-wrap;
    word-break: break-word;
    margin: 0;
}

#validationResult .text-success {
    color: #28a745 !important;
    font-weight: bold;
}

#validationResult .text-danger {
    color: #dc3545 !important;
    font-weight: bold;
}

#validationResult .text-warning {
    color: #ffc107 !important;
    font-weight: bold;
}

#validationResult .text-primary {
    color: #007bff !important;
    font-weight: bold;
}

#validationResult .card-header {
    font-weight: bold;
}

#validationResult ul {
    margin-bottom: 0;
}

/* 动画效果 */
@keyframes fadeIn {
    from { opacity: 0; transform: translateY(-10px); }
    to { opacity: 1; transform: translateY(0); }
}

#validationResult {
    animation: fadeIn 0.5s ease-out;
}

/* 响应式调整 */
@media (max-width: 768px) {
    #validationResult pre {
        font-size: 0.75rem;
    }
}

</style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Backup and Export</h2>
            <div class="error_message">
                <p>
                    <?php 
                        $error_download_sql = $_SESSION['error_download_sql'];
                        echo $error_download_sql;
                    ?>
                </p>
            </div>
            <div class="success_message">
                <p>
                    <?php 
                        $success_download_sql_msg = $_SESSION['success_download_sql'];
                        echo $success_download_sql_msg;
                    ?>
                </p>
            </div>
           
		    <!-- Backup and Export Form -->
		    <div class="card mb-4">
		        <div><b><h3>Backup and Export Device Configuration</h3></b></div>
		        <div class="card-footer bg-white">
		            <form method="post" action="_assets/admin/admin-download.php"> 
			            <div class="top_margin">
				            <button type="submit" id="download_file_button" class="btn btn-primary btn-lg">Download</button>
			            </div>      
				    </form>
		        </div>
		    </div>
		    <!-- end Backup and Export Form -->
		    
		    <!-- Import Configuration Form -->
		    <div class="card mb-4">
		        <div><b><h3>Import Device Configuration file: smart_db.sql</h3></b></div>
		        <div class="card-footer bg-white">
					<form action="_assets/admin/admin-upload-setting.php" method="post" enctype="multipart/form-data" onsubmit="return submitForm(this);">
                        <input type="file" name="sql_file" id="sql_file" accept=".sql" required>
                        <div class="top_margin">
			            	<input type="submit" class="btn btn-primary btn-lg" value="Upload and Set" name="upload" >
			            </div>
                    </form>
                    <!-- top of the page alert -->
                    <div class="alert alert-warning alert-dismissible">
                    	 Only smart_db.sql files which was downloaded from other device can be uploaded for configuration.
                    	<button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                    </div>
                    <!-- end top of the page alert -->
		        </div>
		    </div>
		    <!-- end Import Configuration Form -->
            
            <!-- Reset to Default Form -->
		    <div class="card mb-4">
		        <div><b><h3>Reset to Default Settings</h3></b></div>
		        <div class="card-footer bg-white">
					<form action="_assets/admin/admin-restore-setting.php" method="post" onsubmit="return submitFormRestore(this);">
				        <div class="top_margin">
                            <button type="submit" class="btn btn-primary btn-lg">Reset to Default Settings </button>
		                </div>
                    </form>
                </div>
		    </div>
		    <!-- end Reset to Default Form -->
			
		    <!-- the modals -->
			<?php require '_assets/includes/success-failure-modal-include.php'; ?>
			<!-- end the modals -->
		    
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>

<script>
    function showPopup(message) {
        alert(message);
    }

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
    
    function submitFormRestore(form) {
        const formData = new FormData(form);
        const xhr = new XMLHttpRequest();
        xhr.open("POST", form.action, true);

        xhr.onload = function () {
            if (xhr.status === 200) {
                try {
                    const response = JSON.parse(xhr.responseText);
                    showPopup(response.message || "An unknown error occurred.");
                } catch (e) {
                    showPopup("Failed to process the server response.");
                }
            } else {
                showPopup("Request failed. Server returned status " + xhr.status);
            }
        };

        xhr.onerror = function () {
            showPopup("Network error occurred. Please try again.");
        };

        xhr.send(formData);
        return false; // Prevent the default form submission
    }
</script>
