<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);   // Remove these after debugging

require '../includes/db-connection-include.php';

// Set session cookie parameters to match main page
$cookie_lifetime = 600; // 10 minutes
session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);
session_start();

// Connect to MySQL
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// ---- Helper: escape string and wrap in quotes, or return NULL ----
function quote_or_null($value) {
    global $con;
    if ($value === NULL || $value === '') {
        return 'NULL';
    }
    return "'" . mysqli_real_escape_string($con, $value) . "'";
}

// ---- Helper: general CA certificate upload ----
function handle_general_ca_upload($file_key, $target_path) {
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true;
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

// ---- Helper: certificate upload (for AWS and Azure Event Grid) ----
function handle_certificate_upload($file_key, $target_dir, $target_filename) {
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true;
    }
    $file = $_FILES[$file_key];
    if ($file['error'] !== UPLOAD_ERR_OK) {
        $_SESSION['error_message'] = "Upload error for $file_key: " . $file['error'];
        return false;
    }
    if ($file['size'] == 0) {
        $_SESSION['error_message'] = "Uploaded file for $file_key is empty.";
        return false;
    }
    $ext = strtolower(pathinfo($file['name'], PATHINFO_EXTENSION));
    if (!in_array($ext, ['crt', 'key', 'pem'])) {
        $_SESSION['error_message'] = "Invalid file type for $file_key. Only .crt, .key, .pem allowed. Got: $ext";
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
    $broker_type = $_POST['broker_type'] ?? 'general';
    $upload_ok = true;

    // --- Conditional file upload handling based on broker type ---
    if ($broker_type === 'general') {
        // General MQTT: only handle CA if TLS is enabled
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? (int)$_POST['mqtt_tls_enable'] : 0;
        if ($mqtt_tls_enable) {
            $general_ca_path = '/etc/ssl/mqtt/certs/ca.crt';
            if (!file_exists($general_ca_path) && 
                (!isset($_FILES['general_ca_cert_file']) || $_FILES['general_ca_cert_file']['error'] === UPLOAD_ERR_NO_FILE)) {
                $_SESSION['error_message'] = "CA certificate is required when TLS is enabled for General MQTT.";
                $upload_ok = false;
            } else {
                if (!handle_general_ca_upload('general_ca_cert_file', $general_ca_path)) {
                    $upload_ok = false;
                }
            }
        }
    } elseif ($broker_type === 'aws') {
        // AWS: require client.crt, client.key, root-CA.crt
        $aws_dir = '/etc/ssl/mqtt/certs/aws/';
        $required_files = [
            'aws_client_cert_file' => 'client.crt',
            'aws_private_key_file' => 'client.key',
            'aws_ca_cert_file'     => 'root-CA.crt'
        ];
        foreach ($required_files as $file_key => $filename) {
            $target_path = $aws_dir . $filename;
            if (!file_exists($target_path) && 
                (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE)) {
                $_SESSION['error_message'] = "Missing required AWS certificate: $filename";
                $upload_ok = false;
                break;
            }
            if (!handle_certificate_upload($file_key, $aws_dir, $filename)) {
                $upload_ok = false;
                break;
            }
        }
    } elseif ($broker_type === 'azure_iot') {
        // Azure IoT Hub: uses the same CA certificate as general (TLS always on)
        $general_ca_path = '/etc/ssl/mqtt/certs/ca.crt';
        if (!file_exists($general_ca_path) && 
            (!isset($_FILES['general_ca_cert_file']) || $_FILES['general_ca_cert_file']['error'] === UPLOAD_ERR_NO_FILE)) {
            $_SESSION['error_message'] = "CA certificate is required for Azure IoT Hub (TLS).";
            $upload_ok = false;
        } else {
            if (!handle_general_ca_upload('general_ca_cert_file', $general_ca_path)) {
                $upload_ok = false;
            }
        }
    } elseif ($broker_type === 'azure_eventgrid') {
        // Azure Event Grid: requires client certificate, private key, and optional CA
        $azure_eg_dir = '/etc/ssl/mqtt/certs/azure/';
        $required_files = [
            'azure_eventgrid_client_cert_file' => 'client.crt',
            'azure_eventgrid_private_key_file' => 'client.key',
        ];
        foreach ($required_files as $file_key => $filename) {
            $target_path = $azure_eg_dir . $filename;
            if (!file_exists($target_path) && 
                (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE)) {
                $_SESSION['error_message'] = "Missing required Azure Event Grid certificate: $filename";
                $upload_ok = false;
                break;
            }
            if (!handle_certificate_upload($file_key, $azure_eg_dir, $filename)) {
                $upload_ok = false;
                break;
            }
        }
        // Optional CA certificate
        if ($upload_ok) {
            $ca_file_key = 'azure_eventgrid_ca_cert_file';
            $ca_target_path = $azure_eg_dir . 'root-CA.crt';
            if (isset($_FILES[$ca_file_key]) && $_FILES[$ca_file_key]['error'] === UPLOAD_ERR_OK) {
                if (!handle_certificate_upload($ca_file_key, $azure_eg_dir, 'root-CA.crt')) {
                    $upload_ok = false;
                }
            }
        }
    }

    if (!$upload_ok) {
        header('Location: ../../mqtt-sub.php');
        mysqli_close($con);
        exit();
    }

    // ---- Prepare all form fields ----
    // FIX: Use empty string '' instead of NULL for all string fields
    // This prevents "0" from being saved when a string is empty
    
    // General fields (from the form)
    $enable = isset($_POST['mqtt_sub_enable']) ? 1 : 0;
    $broker_type = isset($_POST['broker_type']) ? trim($_POST['broker_type']) : 'general';
    $broker = isset($_POST['broker_address']) ? trim($_POST['broker_address']) : '';
    $mqtt_sub_port = isset($_POST['mqtt_sub_port']) && $_POST['mqtt_sub_port'] !== "" ? (int)$_POST['mqtt_sub_port'] : 1883;
    $client = isset($_POST['client_id']) ? trim($_POST['client_id']) : '';  // KEY FIX for "Analogoutput"
    $login = isset($_POST['mqtt_login']) ? 1 : 0;
    $login_username = isset($_POST['login_username']) ? trim($_POST['login_username']) : '';
    $login_password = isset($_POST['login_password']) ? trim($_POST['login_password']) : '';
    $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? (int)$_POST['mqtt_tls_enable'] : 0;
    $qos_level = isset($_POST['qos_level']) ? (int)$_POST['qos_level'] : 0;
    $mqtt_topic = isset($_POST['mqtt_topic']) ? trim($_POST['mqtt_topic']) : '';

    // AWS fields
    $aws_endpoint = isset($_POST['aws_endpoint']) ? trim($_POST['aws_endpoint']) : '';
    $aws_region = isset($_POST['aws_region']) ? trim($_POST['aws_region']) : '';
    $aws_thing_name = isset($_POST['aws_thing_name']) ? trim($_POST['aws_thing_name']) : '';
    $aws_client_cert = isset($_POST['aws_client_cert']) ? trim($_POST['aws_client_cert']) : '';
    $aws_private_key = isset($_POST['aws_private_key']) ? trim($_POST['aws_private_key']) : '';
    $aws_ca_cert = isset($_POST['aws_ca_cert']) ? trim($_POST['aws_ca_cert']) : '';

    // Azure IoT Hub fields
    $azure_iot_hostname = isset($_POST['azure_iot_hostname']) ? trim($_POST['azure_iot_hostname']) : '';
    $azure_device_id = isset($_POST['azure_device_id']) ? trim($_POST['azure_device_id']) : '';
    $azure_sas_token = isset($_POST['azure_sas_token']) ? trim($_POST['azure_sas_token']) : '';

    // Azure Event Grid fields
    $azure_eventgrid_namespace = isset($_POST['azure_eventgrid_namespace']) ? trim($_POST['azure_eventgrid_namespace']) : '';
    $azure_eventgrid_client_id = isset($_POST['azure_eventgrid_client_id']) ? trim($_POST['azure_eventgrid_client_id']) : '';
    $azure_eventgrid_client_cert = isset($_POST['azure_eventgrid_client_cert']) ? trim($_POST['azure_eventgrid_client_cert']) : '';
    $azure_eventgrid_private_key = isset($_POST['azure_eventgrid_private_key']) ? trim($_POST['azure_eventgrid_private_key']) : '';
    $azure_eventgrid_ca_cert = isset($_POST['azure_eventgrid_ca_cert']) ? trim($_POST['azure_eventgrid_ca_cert']) : '';

    // ---- Build UPDATE query with ALL fields from the table ----
    $sql = "UPDATE mqtt_sub_conf SET 
                enable = $enable,
                broker_type = " . quote_or_null($broker_type) . ",
                broker = " . quote_or_null($broker) . ",
                port = $mqtt_sub_port,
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
                aws_ca_cert = " . quote_or_null($aws_ca_cert) . ",
                azure_iot_hostname = " . quote_or_null($azure_iot_hostname) . ",
                azure_device_id = " . quote_or_null($azure_device_id) . ",
                azure_sas_token = " . quote_or_null($azure_sas_token) . ",
                azure_eventgrid_namespace = " . quote_or_null($azure_eventgrid_namespace) . ",
                azure_eventgrid_client_id = " . quote_or_null($azure_eventgrid_client_id) . ",
                azure_eventgrid_client_cert = " . quote_or_null($azure_eventgrid_client_cert) . ",
                azure_eventgrid_private_key = " . quote_or_null($azure_eventgrid_private_key) . ",
                azure_eventgrid_ca_cert = " . quote_or_null($azure_eventgrid_ca_cert) . ",
                msg = 0,
                connection = 0";

    $success = mysqli_query($con, $sql);
    $affected = mysqli_affected_rows($con);

    // If no row was updated (table is empty), insert a new row
    // if ($affected == 0) {
    //     $insert_sql = "INSERT INTO mqtt_sub_conf (
    //         enable, broker_type, broker, port, client_id, login, username, password,
    //         tls, qos, topic, aws_endpoint, aws_region, aws_thing_name,
    //         aws_client_cert, aws_private_key, aws_ca_cert,
    //         azure_iot_hostname, azure_device_id, azure_sas_token,
    //         azure_eventgrid_namespace, azure_eventgrid_client_id,
    //         azure_eventgrid_client_cert, azure_eventgrid_private_key,
    //         azure_eventgrid_ca_cert, msg, connection
    //     ) VALUES (
    //         $enable,
    //         " . quote_or_null($broker_type) . ",
    //         " . quote_or_null($broker) . ",
    //         $mqtt_sub_port,
    //         " . quote_or_null($client) . ",
    //         $login,
    //         " . quote_or_null($login_username) . ",
    //         " . quote_or_null($login_password) . ",
    //         $mqtt_tls_enable,
    //         $qos_level,
    //         " . quote_or_null($mqtt_topic) . ",
    //         " . quote_or_null($aws_endpoint) . ",
    //         " . quote_or_null($aws_region) . ",
    //         " . quote_or_null($aws_thing_name) . ",
    //         " . quote_or_null($aws_client_cert) . ",
    //         " . quote_or_null($aws_private_key) . ",
    //         " . quote_or_null($aws_ca_cert) . ",
    //         " . quote_or_null($azure_iot_hostname) . ",
    //         " . quote_or_null($azure_device_id) . ",
    //         " . quote_or_null($azure_sas_token) . ",
    //         " . quote_or_null($azure_eventgrid_namespace) . ",
    //         " . quote_or_null($azure_eventgrid_client_id) . ",
    //         " . quote_or_null($azure_eventgrid_client_cert) . ",
    //         " . quote_or_null($azure_eventgrid_private_key) . ",
    //         " . quote_or_null($azure_eventgrid_ca_cert) . ",
    //         0,
    //         0
    //     )";
    //     $success = mysqli_query($con, $insert_sql);
    //     if (!$success) {
    //         $_SESSION['error_message'] = "Insert failed: " . mysqli_error($con);
    //     }
    // } elseif (!$success) {
    //     $_SESSION['error_message'] = "Update failed: " . mysqli_error($con);
    // }

    // If success, update the 'updated' table
    if ($success) {
        $sql2 = "UPDATE updated SET mqtt_sub = 1";
        $success2 = mysqli_query($con, $sql2);
        if (!$success2) {
            $_SESSION['error_message'] = "Failed to update updated table: " . mysqli_error($con);
        } else {
            $_SESSION['success_message'] = 'You successfully updated the MQTT Subscriber configuration.';
        }
    }
} else {
    // If no submit, clear messages
    $_SESSION['success_message'] = '';
    $_SESSION['error_message'] = '';
}

// ---- Trim event log and log change ----
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Subscriber page')";
mysqli_query($con, $sql);

header('Location: ../../mqtt-sub.php');
mysqli_close($con);
exit();
?>