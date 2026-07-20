<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ---- Helper for general CA certificate upload ----
function handle_general_ca_upload($file_key, $target_path) {
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true; // no file uploaded, that's fine
    }
    $file = $_FILES[$file_key];
    if ($file['error'] !== UPLOAD_ERR_OK) {
        $_SESSION['error_message'] = "Upload error for $file_key: " . $file['error'];
        return false;
    }
    $ext = strtolower(pathinfo($file['name'], PATHINFO_EXTENSION));
    if (!in_array($ext, ['crt', 'pem'])) {
        $_SESSION['error_message'] = "Invalid file type for CA certificate. Only .crt, .pem allowed.";
        return false;
    }
    $target_dir = dirname($target_path);
    if (!is_dir($target_dir)) {
        if (!mkdir($target_dir, 0755, true)) {
            $_SESSION['error_message'] = "Failed to create directory $target_dir";
            return false;
        }
    }
    if (!move_uploaded_file($file['tmp_name'], $target_path)) {
        $_SESSION['error_message'] = "Failed to move uploaded file to $target_path";
        return false;
    }
    chmod($target_path, 0644);
    return true;
}

// ---- Helper function to handle file uploads (returns true on success, false on error) ----
function handle_aws_file_upload($file_key, $target_dir, $target_filename) {
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true; // no file uploaded, that's fine
    }
    $file = $_FILES[$file_key];
    if ($file['error'] !== UPLOAD_ERR_OK) {
        $_SESSION['error_message'] = "Upload error for $file_key: " . $file['error'];
        return false;
    }
    $ext = strtolower(pathinfo($file['name'], PATHINFO_EXTENSION));
    if (!in_array($ext, ['crt', 'key', 'pem'])) {
        $_SESSION['error_message'] = "Invalid file type for $file_key. Only .crt, .key, .pem allowed.";
        return false;
    }
    if (!is_dir($target_dir)) {
        if (!mkdir($target_dir, 0755, true)) {
            $_SESSION['error_message'] = "Failed to create directory $target_dir";
            return false;
        }
    }
    $target_path = $target_dir . $target_filename;
    if (!move_uploaded_file($file['tmp_name'], $target_path)) {
        $_SESSION['error_message'] = "Failed to move uploaded file to $target_path";
        return false;
    }
    chmod($target_path, (strpos($target_filename, '.key') !== false) ? 0600 : 0644);
    return true;
}

// ---- Process form submission ----
if (isset($_POST['submit'])) {
	// ---- Handle general CA certificate upload ----
    $general_ca_path = '/etc/ssl/mqtt/certs/ca.crt';
    if (!handle_general_ca_upload('general_ca_cert_file', $general_ca_path)) {
        $upload_ok = false;
    }
	
    // ---- 1. Handle file uploads (only if files were sent) ----
    $aws_dir = '/etc/ssl/mqtt/certs/aws/';
    $upload_ok = true;
    if (!handle_aws_file_upload('aws_client_cert_file', $aws_dir, 'client.crt')) $upload_ok = false;
    if (!handle_aws_file_upload('aws_private_key_file', $aws_dir, 'client.key')) $upload_ok = false;
    if (!handle_aws_file_upload('aws_ca_cert_file', $aws_dir, 'root-CA.crt')) $upload_ok = false;

    if (!$upload_ok) {
        // Error already set in session, redirect back to form
        header('Location: ../../mqtt-sub.php');
        mysqli_close($con);
        exit();
    }

    // ---- 2. Proceed with database update ----
    if (isset($_POST['mqtt_sub_enable'])) {
        // ----- General fields (as before) -----
        $broker = empty($_POST['broker_address']) ? NULL : $_POST['broker_address'];
        $client = empty($_POST['client_id']) ? NULL : $_POST['client_id'];
        $login = isset($_POST['mqtt_login']) ? 1 : 0;
        $mqtt_sub_port = isset($_POST['mqtt_sub_port']) && $_POST['mqtt_sub_port'] !== "" ? (int)$_POST['mqtt_sub_port'] : 1883;
        $login_username = empty($_POST['login_username']) ? NULL : $_POST['login_username'];
        $login_password = empty($_POST['login_password']) ? NULL : $_POST['login_password'];
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? 1 : 0;
        $qos_level = (int)$_POST['qos_level'];
        $mqtt_topic = empty($_POST['mqtt_topic']) ? NULL : $_POST['mqtt_topic'];

        // ----- New AWS fields -----
        $broker_type = empty($_POST['broker_type']) ? 'general' : $_POST['broker_type'];
        $aws_endpoint = empty($_POST['aws_endpoint']) ? NULL : $_POST['aws_endpoint'];
        $aws_region = empty($_POST['aws_region']) ? NULL : $_POST['aws_region'];
        $aws_thing_name = empty($_POST['aws_thing_name']) ? NULL : $_POST['aws_thing_name'];
        // The hidden inputs always send the fixed paths; we'll store them as-is
        $aws_client_cert = empty($_POST['aws_client_cert']) ? NULL : $_POST['aws_client_cert'];
        $aws_private_key = empty($_POST['aws_private_key']) ? NULL : $_POST['aws_private_key'];
        $aws_ca_cert = empty($_POST['aws_ca_cert']) ? NULL : $_POST['aws_ca_cert'];

        // ----- Build SQL (using same style as original) -----
        $sql = "UPDATE mqtt_sub_conf SET 
                    enable = 1,
                    broker_type = " . (is_null($broker_type) ? 'NULL' : "'$broker_type'") . ",
                    broker = " . (is_null($broker) ? 'NULL' : "'$broker'") . ",
                    port = $mqtt_sub_port,
                    client_id = " . (is_null($client) ? 'NULL' : "'$client'") . ",
                    login = $login,
                    username = " . (is_null($login_username) ? 'NULL' : "'$login_username'") . ",
                    password = " . (is_null($login_password) ? 'NULL' : "'$login_password'") . ",
                    tls = $mqtt_tls_enable,
                    qos = $qos_level,
                    topic = " . (is_null($mqtt_topic) ? 'NULL' : "'$mqtt_topic'") . ",
                    aws_endpoint = " . (is_null($aws_endpoint) ? 'NULL' : "'$aws_endpoint'") . ",
                    aws_region = " . (is_null($aws_region) ? 'NULL' : "'$aws_region'") . ",
                    aws_thing_name = " . (is_null($aws_thing_name) ? 'NULL' : "'$aws_thing_name'") . ",
                    aws_client_cert = " . (is_null($aws_client_cert) ? 'NULL' : "'$aws_client_cert'") . ",
                    aws_private_key = " . (is_null($aws_private_key) ? 'NULL' : "'$aws_private_key'") . ",
                    aws_ca_cert = " . (is_null($aws_ca_cert) ? 'NULL' : "'$aws_ca_cert'");

        $sql2 = "UPDATE updated SET mqtt_sub = 1";

        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            // success
        } else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    } else {
        // Checkbox not checked – only disable
        $sql = "UPDATE mqtt_sub_conf SET enable = 0";
        $sql2 = "UPDATE updated SET mqtt_sub = 1";
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            // success
        } else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }

    $_SESSION['success_message'] = 'You successfully updated the MQTT Subscriber configuration.';
    $_SESSION['error_message'] = '';
}

// ---- Trim event log and log change (unchanged) ----
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Subscriber page')";
if (mysqli_query($con, $sql)) {
    // nothing
} else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

header('Location: ../../mqtt-sub.php');
mysqli_close($con);
?>