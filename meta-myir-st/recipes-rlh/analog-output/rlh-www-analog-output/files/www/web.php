<?php 
require '_assets/includes/db-connection-include.php'; 

// --- Session Configuration ---
$cookie_lifetime = 600; 
session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path'     => '/',
    'secure'   => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);
session_start();

// Refresh session cookie
setcookie(session_name(), session_id(), [
    'expires'  => time() + $cookie_lifetime,
    'path'     => '/',
    'secure'   => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// Auth Guard
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}
if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

// --- Database Operations ---
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Database connection failed: ' . mysqli_connect_error());
}

// Using Prepared Statement for security
$stmt = $con->prepare("SELECT http, http_port, https, https_port, rest_api, key_token, webserver_name FROM web LIMIT 1");
$stmt->execute();
$result = $stmt->get_result();
$data = $result->fetch_assoc();
$stmt->close();

// Variables for cleaner template usage
$enable_http      = $data['http'] ?? 0;
$http_port        = $data['http_port'] ?? 80;
$enable_https     = $data['https'] ?? 0;
$https_port       = $data['https_port'] ?? 443;
$enable_rest_api  = $data['rest_api'] ?? 0;
$key_token        = $data['key_token'] ?? '';
$webserver_name   = $data['webserver_name'] ?? '';
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Web Configuration</title>
<style>
    .success-fade { animation: fadeOut 5s forwards; }
    @keyframes fadeOut { 0% {opacity: 1;} 80% {opacity: 1;} 100% {opacity: 0; display: none;} }
</style>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>

<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    
    <main class="content p-4 w-100">
        <h2 class="mb-4">Web Configuration
        <!-- Help link to manual -->
            <a href="manual.php?page=getting-started.html" class="btn btn-sm btn-outline-info ml-2">
                <i class="fas fa-question-circle"></i> Help
            </a>
        </h2>

        <?php if (isset($_SESSION['success_message_web'])): ?>
            <div id="success_message_web" class="alert alert-success success-fade">
                <?= htmlspecialchars($_SESSION['success_message_web']); ?>
                <?php unset($_SESSION['success_message_web']); ?>
            </div>
        <?php endif; ?>

        <div class="card shadow-sm">
            <div class="card-body">
                <form action="_assets/admin/admin-web.php" method="post">
                    
                    <div class="row mb-4">
                        <label class="col-sm-3 col-form-label fw-bold">HTTP Protocol</label>
                        <div class="col-sm-9">
                            <div class="form-check form-switch mb-2">
                                <input class="form-check-input" type="checkbox" id="enable_http" name="enable_http" <?= $enable_http ? 'checked' : '' ?> onchange="toggleInputs()">
                                <label class="form-check-label" for="enable_http">Enable HTTP Access</label>
                            </div>
                            <div class="input-group" style="max-width: 250px;">
                                <span class="input-group-text">Port</span>
                                <input type="number" class="form-control" id="http_port" name="http_port" value="<?= $http_port ?>" min="1" max="65535">
                            </div>
                        </div>
                    </div>

                    <hr>

                    <div class="row mb-4">
                        <label class="col-sm-3 col-form-label fw-bold">HTTPS Protocol</label>
                        <div class="col-sm-9">
                            <div class="form-check form-switch mb-2">
                                <input class="form-check-input" type="checkbox" id="enable_https" name="enable_https" <?= $enable_https ? 'checked' : '' ?> onchange="toggleInputs()">
                                <label class="form-check-label" for="enable_https">Enable Secure HTTPS</label>
                            </div>
                            <div class="input-group" style="max-width: 250px;">
                                <span class="input-group-text">Port</span>
                                <input type="number" class="form-control" id="https_port" name="https_port" value="<?= $https_port ?>" min="1" max="65535">
                            </div>
                        </div>
                    </div>

                    <hr>

                    <div class="row mb-4">
                        <label class="col-sm-3 col-form-label fw-bold">Web Server Name</label>
                        <div class="col-sm-9">
                            <input type="text" class="form-control" name="webname" value="<?= htmlspecialchars($webserver_name) ?>" placeholder="e.g. MyProductionServer" required>
                        </div>
                    </div>

                    <hr>

                    <div class="row mb-4">
                        <label class="col-sm-3 col-form-label fw-bold">REST Web API
                            <!-- Help link to manual -->
                            <a href="manual.php?page=rest-api.html" class="btn btn-sm btn-outline-info ml-2">
                                <i class="fas fa-question-circle"></i> Help
                            </a>
                        </label>
                        <div class="col-sm-9">
                            <div class="form-check form-switch mb-2">
                                <input class="form-check-input" type="checkbox" id="enable_rest_api" name="enable_rest_api" value="1" <?= $enable_rest_api ? 'checked' : '' ?> onchange="toggleInputs()">
                                <label class="form-check-label" for="enable_rest_api">Enable External API Access</label>
                            </div>
                            <div class="input-group">
                                <span class="input-group-text">Key Token</span>
                                <input type="text" class="form-control" id="key_token" name="key_token" value="<?= htmlspecialchars($key_token) ?>" readonly>
                                <button type="button" class="btn btn-outline-secondary" id="generate_key_btn" onclick="generateKeyToken()">
                                    Generate New Key
                                </button>
                            </div>
                            <small class="text-muted">Keep this token secure. It provides programmatic access to your data.</small>
                        </div>
                    </div>

                    <div class="mt-4 pt-3 border-top">
                        <button type="submit" class="btn btn-primary px-5" name="submit">Save Configurations</button>
                    </div>

                </form>
            </div>
        </div>
    </main>
</div>

<script>
/**
 * Master function to handle UI state based on checkboxes
 */
function toggleInputs() {
    const httpCheck = document.getElementById('enable_http');
    const httpsCheck = document.getElementById('enable_https');
    const restCheck = document.getElementById('enable_rest_api');

    document.getElementById('http_port').disabled = !httpCheck.checked;
    document.getElementById('https_port').disabled = !httpsCheck.checked;
    
    // API Token logic
    const tokenInput = document.getElementById('key_token');
    const generateBtn = document.getElementById('generate_key_btn');
    generateBtn.disabled = !restCheck.checked;
    
    // We keep it readonly but style it to look disabled if unchecked
    tokenInput.classList.toggle('bg-light', !restCheck.checked);
}

function generateKeyToken() {
    if(confirm("Generating a new key will invalidate the old one immediately. Continue?")) {
        const chars = 'abcdef0123456789';
        let token = Array.from({length: 32}, () => chars.charAt(Math.floor(Math.random() * chars.length))).join('');
        document.getElementById('key_token').value = token;
    }
}

// Initialize on load
document.addEventListener('DOMContentLoaded', toggleInputs);
</script>

<?php 
$con->close(); 
require '_assets/includes/foot-include.php'; 
?>