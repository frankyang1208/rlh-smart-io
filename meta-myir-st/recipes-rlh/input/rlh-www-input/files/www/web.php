<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

session_start();

// Refresh session cookie
setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// Redirect guest user
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}
if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

// Connect to DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values
$sql = "SELECT * FROM web FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// HTTP / HTTPS / REST
$enable_http       = $row['http'];
$http_port         = $row['http_port'];
$enable_https      = $row['https'];
$https_port        = $row['https_port'];
$enable_rest_api   = $row['rest_api'];
$key_token         = $row['key_token'];
$webserver_name    = $row['webserver_name'];

// Checked states
$check_http        = $enable_http ? 'checked="checked"' : '';
$check_https       = $enable_https ? 'checked="checked"' : '';
$check_rest_enable = $enable_rest_api ? 'checked="checked"' : '';

?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Web Configuration</title>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    <div class="content p-4">
        <h2 class="mb-4">Web Configuration</h2>

        <div id="success_message_web" class="success_message">
            <p>
                <?php 
                    echo $_SESSION['success_message_web'] ?? '';
                    unset($_SESSION['success_message_web']);
                ?>
            </p>
        </div>

        <div class="card mb-4">
            <div class="card-body">
                <!-- Form -->
                <form action="_assets/admin/admin-web.php" method="post">
                    
                    <!-- HTTP -->
                    <div class="form-group row mb-3">
                        <label class="col-sm-2 col-form-label">HTTP:</label>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_http" name="enable_http" <?php echo $check_http; ?> onchange="toggleHttpPort()">
                                Enable HTTP
                            </div>
                            <div class="mt-1">
                                Port: <input type="number" class="form-control d-inline-block" style="width:150px;" id="http_port" name="http_port" value="<?php echo $http_port; ?>" min="0" max="65535" <?php echo $enable_http ? '' : 'readonly'; ?>>
                            </div>
                        </div>
                    </div>
                    
                    <!-- HTTPS -->
                    <div class="form-group row mb-3">
                        <label class="col-sm-2 col-form-label">HTTPS:</label>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_https" name="enable_https" <?php echo $check_https; ?> onchange="toggleHttpsPort()">
                                Enable HTTPS
                            </div>
                            <div class="mt-1">
                                Port: <input type="number" class="form-control d-inline-block" style="width:150px;" id="https_port" name="https_port" value="<?php echo $https_port; ?>" min="0" max="65535" <?php echo $enable_https ? '' : 'readonly'; ?>>
                            </div>
                        </div>
                    </div>

                    <!-- Web Server Name -->
                    <div class="form-group row mb-3">
                        <label class="col-sm-2 col-form-label">Web Server Name:</label>
                        <div class="col-sm-10">
                            <input type="text" class="form-control" name="webname" value="<?php echo htmlspecialchars($webserver_name); ?>" maxlength="100" required>
                        </div>
                    </div>

                    <!-- REST Web API -->
                    <div class="form-group row mb-3">
                        <label class="col-sm-2 col-form-label">REST Web API:</label>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" id="enable_rest_api" name="enable_rest_api" value="1" <?php echo $check_rest_enable; ?> onchange="toggleRestToken()">
                                Enable REST Web API
                            </div>
                            <div class="mt-1">
                                Key Token:
                                <div class="input-group">
                                    <input type="text" class="form-control" id="key_token" name="key_token" value="<?php echo htmlspecialchars($key_token); ?>" maxlength="255" required>
                                    <button type="button" class="btn btn-warning" id="generate_key_btn" onclick="generateKeyToken()">Generate New Key</button>
                                </div>
                            </div>
                        </div>
                    </div>

                    <div class="card-footer bg-white mt-3">
                        <button type="submit" class="btn btn-primary btn-lg" name="submit">Save</button>
                    </div>

                </form>
            </div>
        </div>
        <!-- End Form -->

    </div>
</div>

<script>
function toggleRestToken() {
    const checkbox = document.getElementById('enable_rest_api');
    const tokenInput = document.getElementById('key_token');
    const generateBtn = document.getElementById('generate_key_btn');

    tokenInput.readOnly = !checkbox.checked;
    generateBtn.disabled = !checkbox.checked;
}

function generateKeyToken() {
    let token = '';
    const chars = 'abcdef0123456789';
    for (let i = 0; i < 32; i++) {
        token += chars.charAt(Math.floor(Math.random() * chars.length));
    }
    document.getElementById('key_token').value = token;
}

function toggleHttpPort() {
    const checkbox = document.getElementById('enable_http');
    const portInput = document.getElementById('http_port');
    portInput.readOnly = !checkbox.checked;
}

function toggleHttpsPort() {
    const checkbox = document.getElementById('enable_https');
    const portInput = document.getElementById('https_port');
    portInput.readOnly = !checkbox.checked;
}

// Initialize states on page load
window.addEventListener('DOMContentLoaded', (event) => {
    toggleRestToken();
    toggleHttpPort();
    toggleHttpsPort();
});
</script>

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>
