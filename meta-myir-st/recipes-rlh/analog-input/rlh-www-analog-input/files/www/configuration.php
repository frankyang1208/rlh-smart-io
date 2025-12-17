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

<title>Configuration</title>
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
        	
            <h2 class="mb-4">Configuration</h2>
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
			
		    <!-- Firmware Upgrade Form -->
            <div class="card mb-4">
                <div><b><h3>Firmware Upgrade</h3></b></div>
                <div class="card-footer bg-white">
                    <form id="firmwareUploadForm" method="post">
                        <div class="form-group">
                            <label for="firmware_file">Select firmware file:</label>
                            <input type="file" id="firmware_file" accept=".ext4"
                                   required class="form-control-file">
                            <small class="form-text text-muted">Firmware 500MB ~ 650MB, uploaded in safe chunks</small>
                        </div>
                    
                        <!-- Progress Container -->
                        <div id="uploadProgressContainer" style="display:none;">
                            <div class="progress mb-2" style="height: 30px;">
                                <div id="uploadProgressBar" class="progress-bar progress-bar-striped progress-bar-animated"
                                     role="progressbar" style="width:0%; font-weight: bold;">
                                </div>
                            </div>
                            <div id="uploadStatus" class="text-center mb-3" style="min-height: 60px;">
                                <!-- Status messages will appear here -->
                            </div>
                        </div>
                    
                        <div class="top_margin">
                            <button type="submit" id="startUploadBtn" class="btn btn-primary btn-lg">
                                Upload and Upgrade Firmware
                            </button>
                            <button type="button" id="cancelUploadBtn" class="btn btn-secondary btn-lg" style="display:none;">
                                Cancel Upload
                            </button>
                        </div>
                    </form>
            
                    <!-- Warning Alert -->
                    <div class="alert alert-danger alert-dismissible mt-3">
                        <strong>Warning:</strong> 
                        <ul>
                            <li>Do not turn off the device during firmware upgrade.</li>
                            <li>Do not refresh or close this webpage.</li>
                            <li>Ensure you have selected the correct firmware file.</li>
                            <li>The device will automatically reboot after the upgrade is complete.</li>
                            <li>The upgrade process may take 20 ~ 30 minutes.</li>
                        </ul>
                        <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                            <span aria-hidden="true">×</span>
                        </button>
                    </div>
                </div>
            </div>
            <!-- End Firmware Upgrade Form -->
		    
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

<script>
document.addEventListener('DOMContentLoaded', function() {
    const CHUNK_SIZE = 2 * 1024 * 1024; // 2 MB
    let uploadAbort = false;
    let currentFilename = '';
    let currentPhase = 'upgrading'; // 'idle', 'uploading', 'validating', 'upgrading'
    let checkMergeInterval = null; // 添加这个变量的声明
    
    // Elements
    const startUploadBtn = document.getElementById('startUploadBtn');
    const cancelUploadBtn = document.getElementById('cancelUploadBtn');
    const firmwareForm = document.getElementById('firmwareUploadForm');
    const uploadProgressBar = document.getElementById('uploadProgressBar');
    const uploadStatus = document.getElementById('uploadStatus');
    const uploadProgressContainer = document.getElementById('uploadProgressContainer');
    
    // 添加消息显示区域
    const messageDisplay = document.createElement('div');
    messageDisplay.id = 'uploadMessage';
    messageDisplay.className = 'alert alert-info mt-3';
    messageDisplay.style.display = 'none';
    firmwareForm.parentNode.insertBefore(messageDisplay, firmwareForm.nextSibling);
    
    // 更新按钮文本的函数
    function updateButtons(phase) {
        currentPhase = phase;
        
        switch(phase) {
            case 'uploading':
                startUploadBtn.innerHTML = '<i class="fas fa-upload"></i> Uploading';
                startUploadBtn.disabled = true;
                cancelUploadBtn.innerHTML = '<i class="fas fa-times"></i> Cancel Upload';
                cancelUploadBtn.style.display = 'inline-block';
                cancelUploadBtn.disabled = false;
                break;
                
            case 'validating':
                startUploadBtn.innerHTML = '<i class="fas fa-search"></i> Verifying';
                startUploadBtn.disabled = true;
                cancelUploadBtn.innerHTML = '<i class="fas fa-times"></i> Cancel Verification';
                cancelUploadBtn.style.display = 'none'; // 隐藏取消按钮
                cancelUploadBtn.disabled = false;
                break;
                
            case 'upgrading':
                startUploadBtn.innerHTML = '<i class="fas fa-sync-alt fa-spin"></i> Upgrading';
                startUploadBtn.disabled = true;
                cancelUploadBtn.innerHTML = '<i class="fas fa-times"></i> Cancel Upgrade';
                cancelUploadBtn.style.display = 'none'; // 隐藏取消按钮
                cancelUploadBtn.disabled = false;
                break;
                
            case 'rebooting':
                startUploadBtn.innerHTML = '<i class="fas fa-power-off fa-spin"></i> Rebooting';
                startUploadBtn.disabled = true;
                cancelUploadBtn.style.display = 'none'; // 隐藏取消按钮
                break;    
                
            default: // 'idle'
                startUploadBtn.innerHTML = 'Upload and Upgrade Firmware';
                startUploadBtn.disabled = false;
                cancelUploadBtn.style.display = 'none';
                cancelUploadBtn.disabled = false;
                break;
        }
    }
    
    // 表单提交事件
    firmwareForm.addEventListener('submit', async function(e) {
        e.preventDefault();
        await startUpload();
        //await startActualUpgrade();
        //await triggerReboot();
    });
    
    // 取消按钮事件
    cancelUploadBtn.addEventListener('click', () => {
        uploadAbort = true;
        cancelUploadBtn.disabled = true;
        
        // 根据当前阶段显示不同的取消文本
        switch(currentPhase) {
            case 'uploading':
                cancelUploadBtn.innerHTML = '<i class="fas fa-spinner fa-spin"></i> Cancelling Upload...';
                showMessage('Upload cancellation requested...', 'warning');
                break;
            case 'validating':
                cancelUploadBtn.innerHTML = '<i class="fas fa-spinner fa-spin"></i> Cancelling Verification...';
                showMessage('Verification cancellation requested...', 'warning');
                break;
            case 'upgrading':
                cancelUploadBtn.innerHTML = '<i class="fas fa-spinner fa-spin"></i> Cancelling Upgrade...';
                showMessage('Upgrade cancellation requested...', 'warning');
                break;
        }
        
        // 清理间隔
        if (checkMergeInterval) {
            clearInterval(checkMergeInterval);
            checkMergeInterval = null;
        }
    });
    
    async function startUpload() {
        const fileInput = document.getElementById('firmware_file');
        
        if (!fileInput.files.length) {
            showMessage('Please choose a firmware (.ext4) file.', 'danger');
            return;
        }
        
        const file = fileInput.files[0];
        currentFilename = file.name;
        
        // 扩展名检查
        if (!file.name.toLowerCase().endsWith(".ext4")) {
            showMessage('Only .ext4 firmware files are allowed.', 'danger');
            return;
        }
        
        const totalChunks = Math.ceil(file.size / CHUNK_SIZE);
        const fileSizeMB = (file.size / (1024 * 1024)).toFixed(1);
        
        // 更新按钮为上传状态
        updateButtons('uploading');
        
        // 显示UI
        uploadProgressContainer.style.display = 'block';
        
        // 重置进度
        uploadProgressBar.style.width = '0%';
        uploadProgressBar.className = 'progress-bar progress-bar-striped progress-bar-animated bg-info';
        
        showMessage(`Starting upload: ${file.name} (${fileSizeMB} MB)`, 'info');
        
        uploadAbort = false;
        
        try {
            // 1. 上传所有分块
            for (let i = 0; i < totalChunks; i++) {
                if (uploadAbort) {
                    showMessage('Upload cancelled by user.', 'warning');
                    resetUploadUI();
                    return;
                }
                
                const start = i * CHUNK_SIZE;
                const end = Math.min(start + CHUNK_SIZE, file.size);
                const chunkBlob = file.slice(start, end);
                
                const formData = new FormData();
                formData.append("chunk", chunkBlob);
                formData.append("filename", file.name);
                formData.append("chunk_index", i.toString());
                formData.append("total_chunks", totalChunks.toString());
                formData.append("total_file_size", file.size.toString());
                
                // 更新进度
                const pct = Math.floor(((i + 1) / totalChunks) * 100);
                uploadProgressBar.style.width = pct + "%";
                
                // 计算已上传MB
                const uploadedMB = Math.min(((i + 1) * CHUNK_SIZE / (1024 * 1024)), file.size / (1024 * 1024)).toFixed(1);
                uploadStatus.innerHTML = `
                    <div><i class="fas fa-upload"></i> Uploading: <strong>${pct}%</strong></div>
                    <div>Chunk: <strong>${i + 1}/${totalChunks}</strong></div>
                    <div>Progress: <strong>${uploadedMB} MB / ${fileSizeMB} MB</strong></div>
                `;
                
                try {
                    const response = await fetch("_assets/admin/chunk-upload.php", {
                        method: "POST",
                        body: formData
                    });
                    
                    const result = await response.json();
                    
                    if (!result.success) {
                        showMessage(`Upload error: ${result.error}`, 'danger');
                        uploadProgressBar.className = 'progress-bar bg-danger';
                        resetUploadUI();
                        return;
                    }
                    
                } catch (error) {
                    showMessage(`Network error: ${error.message}`, 'danger');
                    uploadProgressBar.className = 'progress-bar bg-danger';
                    resetUploadUI();
                    return;
                }
            }
            
            // 2. 所有分块上传完成 - 开始合并
            await startMergeProcess();
            
        } catch (error) {
            showMessage(`Unexpected error: ${error.message}`, 'danger');
            uploadProgressBar.className = 'progress-bar bg-danger';
            setTimeout(() => {
                resetUploadUI();
            }, 3000);
        }
    }
    
    async function startMergeProcess() {
        // 更新UI显示合并状态
        uploadProgressBar.style.width = '100%';
        uploadProgressBar.className = 'progress-bar bg-warning progress-bar-striped progress-bar-animated';
        
        showMessageNoAutoHide('All chunks uploaded. Starting assembly process...', 'info');
        
        // 显示合并动画
        let assemblyDots = '';
        const assemblyInterval = setInterval(() => {
            assemblyDots = assemblyDots.length >= 3 ? '' : assemblyDots + '.';
            uploadStatus.innerHTML = `
                <div><i class="fas fa-cogs"></i> Starting assembly${assemblyDots}</div>
                <div class="small">Please wait</div>
            `;
        }, 500);
        
        try {
            // 1. 快速启动合并进程
            const startResponse = await fetch(
                "_assets/admin/start-merge.php?filename=" + encodeURIComponent(currentFilename)
            );
            
            clearInterval(assemblyInterval);
            
            if (!startResponse.ok) {
                throw new Error(`Start failed: ${startResponse.status}`);
            }
            
            const startResult = await startResponse.json();
            
            if (!startResult.success) {
                throw new Error(startResult.error || 'Failed to start merge');
            }
            
            const processId = startResult.process_id;
            
            // 2. 开始轮询状态
            await pollMergeStatus(processId);
            
        } catch (error) {
            clearInterval(assemblyInterval);
            showMessage(`Start error: ${error.message}`, 'danger');
            uploadProgressBar.className = 'progress-bar bg-danger';
            uploadStatus.innerHTML = `<div class="text-danger"><i class="fas fa-exclamation-triangle"></i> Start failed: ${error.message}</div>`;
            
            setTimeout(() => {
                resetUploadUI();
            }, 5000);
        }
    }

    async function pollMergeStatus(processId) {
        console.log('Starting poll for process:', processId);
        showMessage('Assembly in progress. Please wait...', 'info');
        
        let pollCount = 0;
        const maxPolls = 600;
        
        uploadProgressBar.style.width = '100%';
        uploadProgressBar.className = 'progress-bar bg-warning progress-bar-striped progress-bar-animated';
        
        return new Promise((resolve, reject) => {
            checkMergeInterval = setInterval(async () => {
                pollCount++;
                
                console.log(`Poll attempt ${pollCount}/${maxPolls} for process: ${processId}`);
                
                if (pollCount > maxPolls) {
                    console.error('Poll timeout after', maxPolls, 'attempts');
                    clearInterval(checkMergeInterval);
                    showMessage('Assembly timeout after 10 minutes.', 'danger');
                    uploadProgressBar.className = 'progress-bar bg-danger';
                    reject(new Error('Assembly timeout'));
                    return;
                }
                
                try {
                    const statusUrl = "_assets/admin/check-merge-status.php?process_id=" + 
                                     encodeURIComponent(processId) + "&_=" + Date.now();
                    
                    console.log('Fetching status from:', statusUrl);
                    
                    const statusResponse = await fetch(statusUrl, {
                        cache: 'no-store',
                        headers: {
                            'Cache-Control': 'no-cache',
                            'Pragma': 'no-cache'
                        }
                    });
                    
                    console.log('Status response:', statusResponse.status, statusResponse.statusText);
                    
                    if (!statusResponse.ok) {
                        console.warn('Status response not OK:', statusResponse.status);
                        uploadStatus.innerHTML = `
                            <div class="text-warning"><i class="fas fa-sync-alt fa-spin"></i> Checking status... (attempt ${pollCount})</div>
                            <div class="small">Server error: ${statusResponse.status}</div>
                        `;
                        return;
                    }
                    
                    const responseText = await statusResponse.text();
                    console.log('Response text:', responseText.substring(0, 500));
                    
                    let statusResult;
                    try {
                        statusResult = JSON.parse(responseText);
                    } catch (e) {
                        console.error('Failed to parse JSON:', e.message, 'Response:', responseText);
                        throw new Error('Invalid JSON response');
                    }
                    
                    console.log('Parsed result:', statusResult);
                    
                    if (!statusResult.success) {
                        console.warn('Status result not successful:', statusResult.error);
                        
                        if (statusResult.status === 'not_found') {
                            console.log('Process not found, checking if file exists...');
                            clearInterval(checkMergeInterval);
                            // 检查文件是否存在
                            try {
                                const fileCheck = await fetch("_assets/admin/check-file-exists.php?filename=" + encodeURIComponent(currentFilename));
                                if (fileCheck.ok) {
                                    resolve();
                                } else {
                                    reject(new Error('File not found after merge'));
                                }
                            } catch (e) {
                                reject(e);
                            }
                            return;
                        }
                        
                        uploadStatus.innerHTML = `
                            <div class="text-warning"><i class="fas fa-sync-alt fa-spin"></i> Checking status... (attempt ${pollCount})</div>
                            <div class="small">${statusResult.error || 'Unknown error'}</div>
                        `;
                        return;
                    }
                    
                    const status = statusResult.data;
                    
                    // 更新进度显示
                    if (status && status.progress !== undefined) {
                        uploadProgressBar.style.width = status.progress + '%';
                        
                        if (status.progress < 50) {
                            uploadProgressBar.className = 'progress-bar bg-warning progress-bar-striped progress-bar-animated';
                        } else if (status.progress < 100) {
                            uploadProgressBar.className = 'progress-bar bg-info progress-bar-striped progress-bar-animated';
                        } else {
                            uploadProgressBar.className = 'progress-bar bg-success';
                        }
                    }
                    
                    uploadStatus.innerHTML = `
                        <div><i class="fas fa-cog fa-spin"></i> Assembly: <strong>${status?.progress || 0}%</strong></div>
                        <div class="small">${status?.message || 'Processing...'}</div>
                        <div class="small text-muted">Status: ${status?.status || 'unknown'}</div>
                    `;
                    
                    let isCompleted = false;
                    
                    if (status && status.status === 'completed') {
                        isCompleted = true;
                    }
                    else if (status && status.progress >= 100 && 
                             status.processed_chunks >= status.total_chunks) {
                        console.log('Auto-detected completion: progress 100% and all chunks processed');
                        isCompleted = true;
                    }
                    else if (status && status.success === true) {
                        console.log('Auto-detected completion: success flag is true');
                        isCompleted = true;
                    }
                    
                    if (isCompleted) {
                        console.log('Merge completed!', status);
                        clearInterval(checkMergeInterval);
                        
                        showMessage('Firmware assembled successfully!', 'success');
                        uploadProgressBar.style.width = '100%';
                        uploadProgressBar.className = 'progress-bar bg-success';
                        
                        const fileSizeMB = status.final_size ? 
                            (status.final_size / (1024*1024)).toFixed(1) : 
                            (status.merged_size ? (status.merged_size / (1024*1024)).toFixed(1) : 
                            (status.file_size ? (status.file_size / (1024*1024)).toFixed(1) : 'N/A'));
                        
                        uploadStatus.innerHTML = `
                            <div class="text-success"><i class="fas fa-check-circle"></i> <strong>Assembly Complete!</strong></div>
                            <div class="small">File size: ${fileSizeMB} MB</div>
                            <div class="small">Processed ${status.processed_chunks}/${status.total_chunks} chunks</div>
                        `;
                        
                        setTimeout(async () => {
                            await startUpgradeSimulation();
                            resolve();
                        }, 2000);
                        
                    } else if (status && status.status === 'error') {
                        console.error('Merge error:', status.error);
                        clearInterval(checkMergeInterval);
                        
                        showMessage(`Assembly error: ${status.error || status.message}`, 'danger');
                        uploadProgressBar.className = 'progress-bar bg-danger';
                        uploadStatus.innerHTML = `
                            <div class="text-danger"><i class="fas fa-exclamation-circle"></i> Assembly failed: ${status.error || status.message}</div>
                            <div class="small">Check server logs for details</div>
                        `;
                        
                        setTimeout(() => {
                            resetUploadUI();
                        }, 5000);
                        reject(new Error(status.error || status.message));
                    }
                    
                } catch (error) {
                    console.error('Poll error:', error);
                    uploadStatus.innerHTML = `
                        <div class="text-warning"><i class="fas fa-sync-alt fa-spin"></i> Checking status... (attempt ${pollCount})</div>
                        <div class="small">Error: ${error.message}</div>
                        <div class="small">Retrying...</div>
                    `;
                }
            }, 1000);
        });
    }
    
    async function startUpgradeSimulation() {
        console.log('Starting upgrade simulation and validation...');
        
        // 首先验证 RootFS
        const isValid = await validateRootFS();
        
        if (!isValid) {
            console.log('Validation failed, stopping upgrade process');
            return;
        }
        
        console.log('Validation passed, starting upgrade simulation');
        await startActualUpgrade();
    }
    
    async function startActualUpgrade() {
        showMessage('Starting firmware upgrade...', 'warning');
        updateButtons('upgrading');
        
        uploadProgressBar.style.width = '0%';
        uploadProgressBar.className = 'progress-bar bg-info progress-bar-striped progress-bar-animated';
        uploadStatus.innerHTML = '<div><i class="fas fa-microchip"></i> Initializing firmware upgrade...</div>';
        
        try {
            // 1. 清理旧状态文件
            await fetch('_assets/admin/cleanup-upgrade.php');
            
            // 2. 开始升级
            const startResponse = await fetch('_assets/admin/exec-dd-upgrade.php');
            const startResult = await startResponse.json();
            
            if (!startResult.success) {
                throw new Error(startResult.error || 'Failed to start upgrade');
            }
            
            uploadStatus.innerHTML = `
                <div class="text-success"><i class="fas fa-check"></i> Upgrade started!</div>
                <div class="small">Started at: ${startResult.timestamp}</div>
            `;
            
            // 3. 开始轮询状态
            await pollUpgradeStatus();
            
        } catch (error) {
            showMessage(`Upgrade error: ${error.message}`, 'danger');
            uploadProgressBar.className = 'progress-bar bg-danger';
            resetUploadUI();
        }
    }
    
    async function pollUpgradeStatus() {
        const startTime = Date.now();
        const maxDuration = 10 * 60 * 1000; // 最大10分钟
        let lastProgressUpdate = 0;
        let ddCompletedTime = null; // 记录dd完成的时间
        
        const pollInterval = setInterval(async () => {
            const elapsed = Date.now() - startTime;
            const elapsedSeconds = Math.floor(elapsed / 1000);
            
            try {
                const statusResponse = await fetch('_assets/admin/check-upgrade-status.php?_=' + Date.now());
                const result = await statusResponse.json();
                
                if (!result.success) {
                    console.error('Status API error:', result);
                    return;
                }
                
                const isDDRunning = result.is_dd_running;
                const ddPid = result.dd_pid;
                const ddCount = result.dd_count || 0;
                
                // 如果dd正在运行
                if (isDDRunning && ddCount > 0) {
                    // 重置完成时间（因为dd还在运行）
                    ddCompletedTime = null;
                    
                    // 基于时间估算进度（dd大约4分钟完成）
                    let progress = Math.min(99, Math.floor((elapsed / (4 * 60 * 1000)) * 100));
                    
                    // 每5秒更新一次进度显示
                    if (Date.now() - lastProgressUpdate > 5000) {
                        uploadProgressBar.style.width = progress + '%';
                        uploadProgressBar.className = 'progress-bar bg-info progress-bar-striped progress-bar-animated';
                        lastProgressUpdate = Date.now();
                    }
                    
                    // 计算剩余时间
                    let estimatedRemaining = 240 - elapsedSeconds; // 4分钟减去已用时间
                    estimatedRemaining = Math.max(0, estimatedRemaining);
                    
                    uploadStatus.innerHTML = `
                        <div><i class="fas fa-microchip fa-spin"></i> Installing ......</div>
                        <div class="small">Elapsed: ${Math.floor(elapsedSeconds / 60)}m ${elapsedSeconds % 60}s</div>
                        <div class="small">Progress: ${progress}%</div>
                        <div class="small">Estimated remaining: ${Math.floor(estimatedRemaining / 60)}m ${estimatedRemaining % 60}s</div>
                    `;
                } else {
                    // dd不在运行
                    if (!ddCompletedTime) {
                        // 第一次检测到dd停止，记录时间
                        ddCompletedTime = Date.now();
                        
                        uploadStatus.innerHTML = `
                            <div><i class="fas fa-check text-success"></i> Installation completed</div>
                            <div class="small">Starting post-upgrade tasks...</div>
                        `;
                    }
                    
                    // dd停止后，等待30秒确认（防止误判）
                    const timeSinceDDStopped = Date.now() - ddCompletedTime;
                    
                    if (timeSinceDDStopped > 10000) { // 等待10秒后确认完成
                        clearInterval(pollInterval);
                        
                        // 设置最终进度
                        uploadProgressBar.style.width = '100%';
                        uploadProgressBar.className = 'progress-bar bg-success';
                        
                        // 调用完成处理
                        handleUpgradeCompletion({
                            success: true,
                            completed: true,
                            dd_completed: true,
                            elapsed_time: elapsedSeconds,
                            message: 'DD upgrade completed successfully'
                        });
                        return;
                    } else {
                        // 等待确认期间
                        const remainingWait = Math.ceil((10000 - timeSinceDDStopped) / 1000);
                        
                        uploadStatus.innerHTML = `
                            <div><i class="fas fa-clock text-warning"></i> Confirming completion</div>
                            <div class="small">Installation stopped. Waiting ${remainingWait}s to confirm...</div>
                            <div class="small">Please do not interrupt</div>
                        `;
                    }
                }
                
                // 检查超时
                if (elapsed > maxDuration) {
                    clearInterval(pollInterval);
                    handleUpgradeTimeout();
                    return;
                }
                
            } catch (error) {
                console.error('Status check error:', error);
                
                // 网络错误时显示警告但继续轮询
                if (Date.now() - lastProgressUpdate > 10000) {
                    uploadStatus.innerHTML = `
                        <div><i class="fas fa-exclamation-triangle text-warning"></i> Network error</div>
                        <div class="small">Status check failed, retrying...</div>
                        <div class="small">Elapsed: ${Math.floor(elapsedSeconds / 60)}m ${elapsedSeconds % 60}s</div>
                    `;
                    lastProgressUpdate = Date.now();
                }
            }
        }, 3000); // 每3秒检查一次
    }
    
    function handleUpgradeCompletion(status) {
        uploadProgressBar.style.width = '100%';
        uploadProgressBar.className = 'progress-bar bg-success';
        
        let successHtml = `
            <div class="text-success">
                <i class="fas fa-check-circle fa-2x"></i>
                <h5 class="mt-2">Firmware Upgrade Complete!</h5>
            </div>
            <div class="small">Total time: ${Math.floor(status.elapsed_time / 60)}m ${status.elapsed_time % 60}s</div>
            <div class="small">${status.message || 'Upgrade completed successfully'}</div>
            <div class="mt-3">
                <div class="spinner-border spinner-border-sm text-warning" role="status">
                    <span class="sr-only">Loading...</span>
                </div>
                <span class="ms-2 text-warning">Preparing to reboot device...</span>
            </div>
        `;
        
        uploadStatus.innerHTML = successHtml;
        
        // 等待3秒后触发重启
        setTimeout(async () => {
            await triggerReboot();
        }, 3000);
    }
    
    function handleUpgradeTimeout() {
        uploadProgressBar.className = 'progress-bar bg-warning';
        uploadStatus.innerHTML = `
            <div class="text-warning">
                <i class="fas fa-exclamation-triangle fa-2x"></i>
                <h5 class="mt-2">Upgrade Timeout</h5>
            </div>
            <div class="small">Maximum time exceeded (10 minutes)</div>
            <div class="small">Check if dd process is still running</div>
        `;
        
        setTimeout(() => {
            resetUploadUI();
        }, 5000);
    }
    
    async function triggerReboot() {
    try {
        // 1. 显示配置和重启状态
        uploadStatus.innerHTML = `
            <div><i class="fas fa-exchange-alt fa-spin"></i> <strong>Configuring bootloader...</strong></div>
            <div class="small">Switching to new firmware partition and restarting device</div>
        `;
        
        showMessage('Configuring boot partition and initiating restart...', 'info');
        
        // 2. 发送合并的请求：切换启动分区并重启
        const rebootResponse = await fetch('_assets/admin/reboot-device.php');
        
        // 检查响应状态
        if (!rebootResponse.ok) {
            throw new Error(`HTTP ${rebootResponse.status}: ${rebootResponse.statusText}`);
        }
        
        const rebootResult = await rebootResponse.json();
        
        // 检查操作是否成功
        if (!rebootResult.success) {
            // 如果切换分区失败，显示错误信息
            showMessage(`Failed to switch boot partition: ${rebootResult.error || 'Unknown error'}`, 'error');
            
            uploadStatus.innerHTML = `
                <div class="alert alert-danger">
                    <h5><i class="fas fa-exclamation-triangle"></i> Boot Configuration Failed</h5>
                    <p>${rebootResult.error || 'Failed to switch to new boot partition'}</p>
                    ${rebootResult.output ? `
                        <div class="small mt-2">
                            <strong>Output:</strong><br>
                            <pre class="bg-dark text-light p-2 small rounded mt-1">${rebootResult.output}</pre>
                        </div>
                    ` : ''}
                    ${rebootResult.returnCode ? `
                        <div class="small">Return code: ${rebootResult.returnCode}</div>
                    ` : ''}
                    <div class="mt-3">
                        <button class="btn btn-sm btn-warning" onclick="triggerReboot()">
                            <i class="fas fa-redo"></i> Retry
                        </button>
                        <button class="btn btn-sm btn-outline-secondary ml-2" onclick="location.reload()">
                            <i class="fas fa-times"></i> Cancel
                        </button>
                    </div>
                </div>
            `;
            return;
        }
        
        // 3. 显示重启进行中的状态
        uploadStatus.innerHTML = `
            <div class="text-success">
                <i class="fas fa-check-circle"></i> <strong>Boot Configuration Successful</strong>
            </div>
            <div class="small">${rebootResult.message || 'Switched to new firmware partition'}</div>
            ${rebootResult.output ? `
                <div class="small mt-1 text-muted">
                    <details>
                        <summary class="small">Show details</summary>
                        <pre class="bg-light p-2 small rounded mt-1">${rebootResult.output}</pre>
                    </details>
                </div>
            ` : ''}
            <div class="mt-3">
                <div><i class="fas fa-power-off fa-spin"></i> <strong>Restarting device...</strong></div>
                <div class="small">Device will boot from the newly upgraded firmware</div>
            </div>
        `;
        
        showMessage('Device restart initiated...', 'warning');
        
        // 4. 开始倒计时，等待设备重启
        let countdown = 150;
        const countdownInterval = setInterval(() => {
            countdown--;
            
            const progressPercent = ((150 - countdown) / 150 * 100).toFixed(1);
            
            uploadStatus.innerHTML = `
                <div class="text-success">
                    <i class="fas fa-check-circle"></i> <strong>Boot Configuration Successful</strong>
                </div>
                <div class="small">${rebootResult.message || 'Switched to new firmware partition'}</div>
                <div class="mt-3">
                    <div><i class="fas fa-power-off fa-spin"></i> <strong>Restarting device...</strong></div>
                    <div class="small">Device will boot from the newly upgraded firmware</div>
                </div>
                <div class="small mt-3 text-info">
                    <i class="fas fa-clock"></i> Reconnecting in ${countdown} seconds
                    <span class="float-right">${progressPercent}%</span>
                </div>
                <div class="progress mt-2" style="height: 6px;">
                    <div class="progress-bar progress-bar-striped progress-bar-animated bg-info" 
                         style="width: ${progressPercent}%">
                    </div>
                </div>
                <div class="mt-2 small text-muted">
                    <i class="fas fa-info-circle"></i> Please wait for the device to fully restart
                </div>
            `;
            
            if (countdown <= 0) {
                clearInterval(countdownInterval);
                // 尝试重新加载页面
                location.reload();
            }
        }, 1000);
        
        // 5. 备用重试机制：如果150秒后还没重启，显示手动刷新按钮
        setTimeout(() => {
            clearInterval(countdownInterval);
            
            uploadStatus.innerHTML = `
                <div class="alert alert-info">
                    <h5><i class="fas fa-info-circle"></i> Device May Be Restarting</h5>
                    <p>If the device is not automatically reconnecting, you may need to:</p>
                    <ol class="small">
                        <li>Wait a few minutes for the device to fully restart</li>
                        <li>Refresh this page manually</li>
                        <li>If still not working, check the device connection</li>
                    </ol>
                    <div class="mt-3">
                        <button class="btn btn-primary btn-sm" onclick="location.reload()">
                            <i class="fas fa-sync-alt"></i> Refresh Page Now
                        </button>
                        <button class="btn btn-outline-secondary btn-sm ml-2" onclick="triggerReboot()">
                            <i class="fas fa-redo"></i> Retry Restart
                        </button>
                    </div>
                </div>
            `;
            
            showMessage('Device may still be restarting. Try refreshing the page.', 'info');
        }, 150000); // 150秒后显示备用信息
        
    } catch (error) {
        console.error('Error during reboot process:', error);
        
        // 显示错误信息
        let errorDetails = '';
        
        if (error.name === 'SyntaxError') {
            errorDetails = 'Invalid JSON response from server. The device may have rebooted before sending complete response.';
        } else if (error.message.includes('NetworkError') || error.message.includes('Failed to fetch')) {
            errorDetails = 'Network error. The device may have started rebooting.';
        } else {
            errorDetails = error.message;
        }
        
        uploadStatus.innerHTML = `
            <div class="alert alert-warning">
                <h5><i class="fas fa-exclamation-triangle"></i> Restart Process Interrupted</h5>
                <p>${errorDetails}</p>
                <div class="small text-muted">This may be normal if the device started rebooting quickly.</p>
                <div class="mt-3">
                    <button class="btn btn-warning btn-sm" onclick="triggerReboot()">
                        <i class="fas fa-redo"></i> Retry Restart
                    </button>
                    <button class="btn btn-outline-secondary btn-sm ml-2" onclick="location.reload()">
                        <i class="fas fa-sync-alt"></i> Try Refresh Now
                    </button>
                </div>
            </div>
        `;
        
        showMessage(`Restart process: ${errorDetails}`, 'warning');
        
        // 如果是因为设备重启导致的网络错误，自动开始倒计时
        if (error.message.includes('NetworkError') || error.message.includes('Failed to fetch')) {
            setTimeout(() => {
                uploadStatus.innerHTML = `
                    <div class="alert alert-info">
                        <h5><i class="fas fa-sync-alt fa-spin"></i> Device is Restarting</h5>
                        <p>The device appears to have started rebooting. This page will automatically refresh in 30 seconds.</p>
                        <div class="mt-3">
                            <button class="btn btn-primary btn-sm" onclick="location.reload()">
                                <i class="fas fa-sync-alt"></i> Refresh Now
                            </button>
                        </div>
                    </div>
                `;
                
                // 30秒后自动刷新
                setTimeout(() => {
                    location.reload();
                }, 30000);
            }, 2000);
        }
    }
}
    
    async function validateRootFS() {
        try {
            // 更新按钮为验证状态
            updateButtons('validating');
            
            // 显示验证进度
            showMessage('Validating firmware file...', 'info');
            uploadProgressBar.style.width = '30%';
            uploadProgressBar.className = 'progress-bar bg-info progress-bar-striped progress-bar-animated';
            
            uploadStatus.innerHTML = `
                <div><i class="fas fa-search"></i> Verifying firmware integrity...</div>
                <div class="small">This may take a moment</div>
            `;
            
            const response = await fetch("_assets/admin/validate-rootfs.php", {
                method: "POST"
            });
    
            const result = await response.json();
            
            // 显示验证结果的详细信息
            displayValidationResult(result);
            
            if (!result.success) {
                // 验证失败
                showMessage(`Invalid rootfs: ${result.error || result.message}`, 'danger');
                uploadProgressBar.style.width = '100%';
                uploadProgressBar.className = 'progress-bar bg-danger';
                
                setTimeout(() => {
                    resetUploadUI();
                    showMessage('Firmware validation failed. Please upload a valid .ext4 file.', 'danger');
                }, 120000);
                return false;
            }
            
            // 验证成功
            uploadProgressBar.style.width = '100%';
            uploadProgressBar.className = 'progress-bar bg-success';
            
            uploadStatus.innerHTML = `
                <div class="text-success"><i class="fas fa-check-circle"></i> <strong>Validation Passed!</strong></div>
                <div class="small">Firmware is ready for upgrade</div>
            `;
            
            setTimeout(() => {
                showMessage('Firmware validated successfully! Starting upgrade...', 'success');
            }, 2000);
            return true;
            
        } catch (error) {
            showMessage(`Validation error: ${error.message}`, 'danger');
            uploadProgressBar.className = 'progress-bar bg-danger';
            
            setTimeout(() => {
                resetUploadUI();
            }, 15000);
            return false;
        }
    }
    
    function displayValidationResult(result) {
        // 创建或更新结果容器
        let container = document.getElementById('validationResult');
        if (!container) {
            container = document.createElement('div');
            container.id = 'validationResult';
            container.className = 'mt-4';
            container.style.transition = 'opacity 0.5s ease, height 0.5s ease';
            uploadStatus.parentNode.insertBefore(container, uploadStatus.nextSibling);
        }
        
        // 根据结果生成内容
        if (result.success) {
            container.innerHTML = `
                <div class="alert alert-success">
                    <h5><i class="fas fa-check-circle"></i> Validation Successful</h5>
                    <p><strong>Status:</strong> Ready for upgrade</p>
                    <div class="mt-2 small text-muted">
                        <i class="fas fa-clock"></i> This message will disappear in 10 seconds
                    </div>
                </div>
            `;
            
            // 10秒后自动隐藏（使用淡出动画）
            setTimeout(() => {
                if (container && container.parentNode) {
                    container.style.opacity = '0';
                    container.style.height = '0';
                    container.style.overflow = 'hidden';
                    container.style.margin = '0';
                    container.style.padding = '0';
                    
                    // 完全移除元素（等待动画完成）
                    setTimeout(() => {
                        if (container && container.parentNode) {
                            container.remove();
                        }
                    }, 500);
                }
            }, 10000); // 10秒后开始隐藏
            
        } else {
            container.innerHTML = `
                <div class="alert alert-danger">
                    <h5><i class="fas fa-times-circle"></i> Validation Failed</h5>
                    <p><strong>Error:</strong> ${result.error || 'Unknown error'}</p>
                    <hr>
                    <p class="mb-0"><strong>Possible issues:</strong> Invalid ext4 format, missing files, or corrupted firmware.</p>
                    <button type="button" class="close" onclick="this.parentNode.parentNode.remove()">
                        <span aria-hidden="true">×</span>
                    </button>
                </div>
            `;
            
            // 验证失败时显示更长时间（30秒）
            setTimeout(() => {
                if (container && container.parentNode) {
                    container.style.opacity = '0';
                    container.style.height = '0';
                    container.style.overflow = 'hidden';
                    container.style.margin = '0';
                    container.style.padding = '0';
                    
                    setTimeout(() => {
                        if (container && container.parentNode) {
                            container.remove();
                        }
                    }, 500);
                }
            }, 30000); // 30秒后隐藏错误信息
        }
        
        // 滚动到结果
        container.scrollIntoView({ behavior: 'smooth' });
    }
    
    function showMessage(text, type = 'info') {
        messageDisplay.textContent = text;
        messageDisplay.className = `alert alert-${type} mt-3`;
        messageDisplay.style.display = 'block';
        
        // 为警告和错误添加关闭按钮
        if (type === 'warning' || type === 'danger') {
            if (!messageDisplay.querySelector('.close')) {
                const closeBtn = document.createElement('button');
                closeBtn.type = 'button';
                closeBtn.className = 'close';
                closeBtn.innerHTML = '<span aria-hidden="true">×</span>';
                closeBtn.addEventListener('click', () => {
                    messageDisplay.style.display = 'none';
                });
                messageDisplay.appendChild(closeBtn);
            }
        }
        
        // 信息消息8秒后自动隐藏
        if (type === 'info') {
            setTimeout(() => {
                if (messageDisplay.style.display === 'block') {
                    messageDisplay.style.display = 'none';
                }
            }, 8000);
        }
        
        // 成功消息显示更长时间
        if (type === 'success') {
            setTimeout(() => {
                if (messageDisplay.style.display === 'block') {
                    messageDisplay.style.display = 'none';
                }
            }, 10000);
        }
    }
    
    function showMessageNoAutoHide(text, type = 'info') {
        messageDisplay.textContent = text;
        messageDisplay.className = `alert alert-${type} mt-3`;
        messageDisplay.style.display = 'block';
        
        // 移除旧的关闭按钮（如果有）
        const oldCloseBtn = messageDisplay.querySelector('.close');
        if (oldCloseBtn) {
            oldCloseBtn.remove();
        }
        
        // 总是添加关闭按钮
        const closeBtn = document.createElement('button');
        closeBtn.type = 'button';
        closeBtn.className = 'close';
        closeBtn.innerHTML = '<span aria-hidden="true">×</span>';
        closeBtn.addEventListener('click', () => {
            messageDisplay.style.display = 'none';
        });
        messageDisplay.appendChild(closeBtn);
    }
    
    function resetUploadUI() {
        // 重置状态
        currentPhase = 'idle';
        uploadAbort = false;
        currentFilename = '';
        
        // 清理间隔
        if (checkMergeInterval) {
            clearInterval(checkMergeInterval);
            checkMergeInterval = null;
        }
        
        // 重置按钮
        updateButtons('idle');
        
        // 重置UI元素
        uploadProgressContainer.style.display = 'none';
        uploadProgressBar.style.width = '0%';
        uploadProgressBar.className = 'progress-bar';
        uploadStatus.textContent = "";
        
        // 清除验证结果
        const validationResult = document.getElementById('validationResult');
        if (validationResult) {
            validationResult.remove();
        }
        
        // 重置文件输入
        document.getElementById('firmware_file').value = '';
    }
    
    function triggerRealUpgrade() {
        // 这里添加真正的升级逻辑
        console.log('触发真正的固件升级...');
        // 例如：fetch("_assets/admin/start-upgrade.php?filename=" + encodeURIComponent(currentFilename));
    }
});
</script>