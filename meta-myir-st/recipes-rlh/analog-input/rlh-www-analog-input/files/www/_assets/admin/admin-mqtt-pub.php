<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ---- Helper: escape string and wrap in quotes, or return NULL ----
function quote_or_null($value) {
    global $con;
    if ($value === NULL || $value === '') {
        return 'NULL';
    }
    return "'" . mysqli_real_escape_string($con, $value) . "'";
}

// ---- Helper: process file upload ----
function handle_aws_file_upload($file_key, $target_dir, $target_filename) {
    // Check if file was uploaded
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true; // no file uploaded, that's fine - we don't require it
    }
    
    $file = $_FILES[$file_key];
    if ($file['error'] !== UPLOAD_ERR_OK) {
        $_SESSION['error_message'] = "Upload error for $file_key: " . $file['error'];
        return false;
    }
    
    // Validate file is not empty
    if ($file['size'] == 0) {
        $_SESSION['error_message'] = "Uploaded file for $file_key is empty.";
        return false;
    }
    
    // Validate extension
    $allowed = ['crt', 'key', 'pem'];
    $ext = strtolower(pathinfo($file['name'], PATHINFO_EXTENSION));
    if (!in_array($ext, $allowed)) {
        $_SESSION['error_message'] = "Invalid file type for $file_key. Only .crt, .key, .pem allowed. Got: $ext";
        return false;
    }
    
    // Ensure target directory exists
    if (!is_dir($target_dir)) {
        if (!mkdir($target_dir, 0755, true)) {
            $_SESSION['error_message'] = "Failed to create directory $target_dir";
            return false;
        }
    }
    
    $target_path = $target_dir . $target_filename;
    
    // Move uploaded file
    if (!move_uploaded_file($file['tmp_name'], $target_path)) {
        $_SESSION['error_message'] = "Failed to move uploaded file to $target_path";
        return false;
    }
    
    // Set permissions: private key = 600, others = 644
    if (strpos($target_filename, '.key') !== false) {
        chmod($target_path, 0600);
    } else {
        chmod($target_path, 0644);
    }
    
    return true;
}

// ---- Helper: Check if AWS certificates exist ----
function aws_certificates_exist($target_dir) {
    $client_cert = $target_dir . 'client.crt';
    $private_key = $target_dir . 'client.key';
    // Root CA is optional
    return (file_exists($client_cert) && file_exists($private_key));
}

if (isset($_POST['submit'])) {
    // ---- 1. Handle file uploads (if any) ----
    $aws_dir = '/etc/ssl/mqtt/certs/aws/';
    $upload_ok = true;
    $upload_errors = array();
    
    // Only process file uploads if files were actually uploaded
    $has_files = false;
    foreach (['aws_client_cert_file', 'aws_private_key_file', 'aws_ca_cert_file'] as $file_key) {
        if (isset($_FILES[$file_key]) && $_FILES[$file_key]['error'] !== UPLOAD_ERR_NO_FILE) {
            $has_files = true;
            break;
        }
    }
    
    if ($has_files) {
        // Process client certificate
        if (!handle_aws_file_upload('aws_client_cert_file', $aws_dir, 'client.crt')) {
            $upload_ok = false;
            $upload_errors[] = "Client certificate upload failed";
        }
        
        // Process private key
        if (!handle_aws_file_upload('aws_private_key_file', $aws_dir, 'client.key')) {
            $upload_ok = false;
            $upload_errors[] = "Private key upload failed";
        }
        
        // Process root CA (optional)
        if (!handle_aws_file_upload('aws_ca_cert_file', $aws_dir, 'root-CA.crt')) {
            // Root CA is optional, so we don't fail the whole operation
            // Just log the error but continue
            // $upload_ok = false; // Uncomment this line if you want to make root CA required
        }
    }

    // If upload failed, redirect with error
    if (!$upload_ok) {
        $_SESSION['error_message'] = 'File upload failed: ' . implode(', ', $upload_errors);
        header('Location: ../../mqtt-pub.php');
        mysqli_close($con);
        exit();
    }

    // ---- 2. Build UPDATE query ----
    if (isset($_POST['mqtt_pub_enable'])) {
        // General fields
        $broker = empty($_POST['broker_address']) ? NULL : $_POST['broker_address'];
        $client = empty($_POST['client_id']) ? NULL : $_POST['client_id'];
        $login = isset($_POST['mqtt_login']) ? 1 : 0;
        $mqtt_pub_port = isset($_POST['mqtt_pub_port']) && $_POST['mqtt_pub_port'] !== "" ? (int)$_POST['mqtt_pub_port'] : 1883;
        $login_username = empty($_POST['login_username']) ? NULL : $_POST['login_username'];
        $login_password = empty($_POST['login_password']) ? NULL : $_POST['login_password'];
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? 1 : 0;
        $qos_level = (int)$_POST['qos_level'];
        $mqtt_topic = empty($_POST['mqtt_topic']) ? NULL : $_POST['mqtt_topic'];

        // ----- AWS fields -----
        $broker_type = empty($_POST['broker_type']) ? 'general' : $_POST['broker_type'];
        $aws_endpoint = empty($_POST['aws_endpoint']) ? NULL : $_POST['aws_endpoint'];
        $aws_region = empty($_POST['aws_region']) ? NULL : $_POST['aws_region'];
        $aws_thing_name = empty($_POST['aws_thing_name']) ? NULL : $_POST['aws_thing_name'];
        // The hidden inputs always send the fixed paths; we'll store them as-is
        $aws_client_cert = empty($_POST['aws_client_cert']) ? NULL : $_POST['aws_client_cert'];
        $aws_private_key = empty($_POST['aws_private_key']) ? NULL : $_POST['aws_private_key'];
        $aws_ca_cert = empty($_POST['aws_ca_cert']) ? NULL : $_POST['aws_ca_cert'];

        // ----- Build SQL (using quote_or_null helper) -----
        $sql = "UPDATE mqtt_pub_conf SET 
                    enable = 1,
                    broker_type = " . quote_or_null($broker_type) . ",
                    broker = " . quote_or_null($broker) . ",
                    port = $mqtt_pub_port,
                    client_id = " . quote_or_null($client) . ",
                    login = $login,
                    username = " . quote_or_null($login_username) . ",
                    password = " . quote_or_null($login_password) . ",
                    tls = $mqtt_tls_enable,
                    qos = $qos_level,
                    topic = " . quote_or_null($mqtt_topic) . ",
                    aws_endpoint = " . quote_or_null($aws_endpoint) . ",
                    aws_region = " . quote_or_null($aws_region) . ",
                    aws_thing_name = " . quote_or_null($aws_thing_name) . ",
                    aws_client_cert = " . quote_or_null($aws_client_cert) . ",
                    aws_private_key = " . quote_or_null($aws_private_key) . ",
                    aws_ca_cert = " . quote_or_null($aws_ca_cert);
        
        $sql2 = "UPDATE updated SET mqtt_pub = 1";
        
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            // success
            $_SESSION['success_message'] = 'You successfully updated the MQTT Publisher configuration.';
            $_SESSION['error_message'] = '';
        } else {
            $_SESSION['error_message'] = 'Database update failed: ' . mysqli_error($con);
        }
    } else {
        // Checkbox not checked – only disable
        $sql = "UPDATE mqtt_pub_conf SET enable = 0";
        $sql2 = "UPDATE updated SET mqtt_pub = 1";
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            $_SESSION['success_message'] = 'MQTT Publisher disabled.';
            $_SESSION['error_message'] = '';
        } else {
            $_SESSION['error_message'] = 'Database update failed: ' . mysqli_error($con);
        }
    }
} else {
    // If no submit, clear messages
    $_SESSION['success_message'] = '';
    $_SESSION['error_message'] = '';
}

// ---- Trim event log and log change ----
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Publisher page')";
mysqli_query($con, $sql);

header('Location: ../../mqtt-pub.php');
mysqli_close($con);
exit();
?>