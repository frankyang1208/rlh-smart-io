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

if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

// Get channel number from URL parameter (1-24 for display)
$channel_display = isset($_GET['ch']) ? (int)$_GET['ch'] : 1;
if ($channel_display < 1 || $channel_display > 24) {
    $channel_display = 1; // Default to channel 1 if invalid
}

// Convert display channel (1-24) to database ID (0-23 for input table)
$input_id = $channel_display - 1;

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values from input table using input_id (0-23)
$stmt = $con->prepare("SELECT * FROM input WHERE id = ?");
$stmt->bind_param("i", $input_id);
$stmt->execute();
$result = $stmt->get_result();
$row = $result->fetch_assoc();

// put sql info in variables
$name = $row['name'] ?? '';
$note = $row['note'] ?? '';
$pair = $row['pair'] ?? 0;
$email = $row['email'] ?? 0;
$trap = $row['trap'] ?? 0;
$invert = $row['invert'] ?? 0;

$checked1 = ($pair == 1) ? 'checked="checked"' : '';
$checked2 = ($email == 1) ? 'checked="checked"' : '';
$checked3 = ($trap == 1) ? 'checked="checked"' : '';
$checked4 = ($invert == 1) ? 'checked="checked"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>Input <?= $channel_display ?> Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            
            <h2 class="mb-4">Input <?= $channel_display ?> Configuration
            <!-- Help link to manual -->
                <a href="manual.php?page=configuration.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_input" class="error_message">
                <p>
                    <?php 
                        $error_message_input = $_SESSION['error_message_input'] ?? '';
                        echo $error_message_input;
                        unset($_SESSION['error_message_input']);
                    ?>
                </p>
            </div>
            <div id="success_message_input" class="success_message">
                <p>
                    <?php 
                        $success_message_input = $_SESSION['success_message_input'] ?? '';
                        echo $success_message_input;
                        unset($_SESSION['success_message_input']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-input.php" method="post">
                        
                        <!-- Hidden fields to pass channel info -->
                        <input type="hidden" name="channel_display" value="<?= $channel_display ?>">
                        <input type="hidden" name="input_id" value="<?= $input_id ?>">
                        
                        <div class="form-group row">
                            <label for="input_name" class="col-sm-2 col-form-label">Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="input_name" name="input_name" maxlength="50" value="<?= htmlspecialchars($name) ?>">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label for="input_description" class="col-sm-2 col-form-label">Description:</label>
                            <div class="col-sm-10">
                                <textarea maxlength="280" class="form-control" id="input_description" name="input_description" rows="6"><?= htmlspecialchars($note) ?></textarea>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="input_pair" name="input_pair" <?= $checked1 ?>>
                                    <label class="form-check-label" for="input_pair">
                                        Enable Mapping to Output
                                    </label>
                                </div>
                            </div>
                        </div>
                        <div id="msg_protocol" style="display: none;">
                            <div class="form-group row" >
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10" style="max-width: 600px;">
                                    <!-- Protocol-specific messages -->
                                    <div><a href="tunnel-system-pairing.php" target="_blank"> Click here for TCP/TLS Configuration →</a></div>
                                    <div><a href="mqtt-pub.php" target="_blank"> Click here for MQTT Publisher Configuration →</a></div>
                                    <div><a href="dds-config.php" target="_blank"> Click here for DDS Publisher Configuration →</a> </div>
                                    <div><a href="opcua-configuration.php" target="_blank"> Click here for OPCUA Server Configuration →</a> </div>
                                </div>
                            </div> 
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="input_email" name="input_email" <?= $checked2 ?>>
                                    <label class="form-check-label" for="input_email">
                                        Send Email Alerts on State Change
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="input_trap" name="input_trap" <?= $checked3 ?>>
                                    <label class="form-check-label" for="input_trap">
                                        Send Traps on State Change
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="input_invert" name="input_invert" <?= $checked4 ?>>
                                    <label class="form-check-label" for="input_invert">
                                        Invert Input State
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                        
                    </form>
                </div>
            </div>
            <!-- end form -->
        </div>
    </div>
<script>
// JavaScript to show/hide msg_protocol based on input_pair checkbox
document.addEventListener('DOMContentLoaded', function() {
    var pairCheckbox = document.getElementById('input_pair');
    var msgProtocolDiv = document.getElementById('msg_protocol');
    
    // Function to toggle visibility
    function toggleMsgProtocol() {
        if (pairCheckbox.checked) {
            msgProtocolDiv.style.display = 'block';
        } else {
            msgProtocolDiv.style.display = 'none';
        }
    }
    
    // Initial check on page load
    toggleMsgProtocol();
    
    // Add event listener for checkbox changes
    pairCheckbox.addEventListener('change', toggleMsgProtocol);
});
</script>    

<?php 
$stmt->close();
$con->close(); 
?>

<?php require '_assets/includes/foot-include.php'; ?>