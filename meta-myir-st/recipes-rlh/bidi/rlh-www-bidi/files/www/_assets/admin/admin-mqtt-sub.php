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

// ---- Helper for general CA certificate upload ----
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

// ---- Helper for AWS file uploads ----
function handle_aws_file_upload($file_key, $target_dir, $target_filename) {
    if (!isset($_FILES[$file_key]) || $_FILES[$file_key]['error'] === UPLOAD_ERR_NO_FILE) {
        return true;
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
    $broker_type = $_POST['broker_type'] ?? 'general';
    $upload_ok = true;

    // --- Conditional file upload handling ---
    if ($broker_type === 'general') {
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? (int)$_POST['mqtt_tls_enable'] : 0;
        if ($mqtt_tls_enable) {
            $general_ca_path = '/etc/ssl/mqtt/certs/pub/ca.crt';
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
            if (!handle_aws_file_upload($file_key, $aws_dir, $filename)) {
                $upload_ok = false;
                break;
            }
        }
    }

    if (!$upload_ok) {
        header('Location: ../../mqtt-sub.php');
        mysqli_close($con);
        exit();
    }

    // --- Prepare data for database ---
    $enable = isset($_POST['mqtt_sub_enable']) ? 1 : 0;
    $broker = empty($_POST['broker_address']) ? NULL : $_POST['broker_address'];
    $client = empty($_POST['client_id']) ? NULL : $_POST['client_id'];
    $login = isset($_POST['mqtt_login']) ? 1 : 0;
    $mqtt_sub_port = isset($_POST['mqtt_sub_port']) && $_POST['mqtt_sub_port'] !== "" ? (int)$_POST['mqtt_sub_port'] : 1883;
    $login_username = empty($_POST['login_username']) ? NULL : $_POST['login_username'];
    $login_password = empty($_POST['login_password']) ? NULL : $_POST['login_password'];
    $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? (int)$_POST['mqtt_tls_enable'] : 0;
    $qos_level = (int)$_POST['qos_level'];
    $mqtt_topic = empty($_POST['mqtt_topic']) ? NULL : $_POST['mqtt_topic'];

    $aws_endpoint = empty($_POST['aws_endpoint']) ? NULL : $_POST['aws_endpoint'];
    $aws_region = empty($_POST['aws_region']) ? NULL : $_POST['aws_region'];
    $aws_thing_name = empty($_POST['aws_thing_name']) ? NULL : $_POST['aws_thing_name'];
    $aws_client_cert = empty($_POST['aws_client_cert']) ? NULL : $_POST['aws_client_cert'];
    $aws_private_key = empty($_POST['aws_private_key']) ? NULL : $_POST['aws_private_key'];
    $aws_ca_cert = empty($_POST['aws_ca_cert']) ? NULL : $_POST['aws_ca_cert'];

    // ---- UPDATE without WHERE (updates the single row) ----
    $sql = "UPDATE mqtt_sub_conf SET 
                enable = ?,
                broker_type = ?,
                broker = ?,
                port = ?,
                client_id = ?,
                login = ?,
                username = ?,
                password = ?,
                tls = ?,
                qos = ?,
                topic = ?,
                aws_endpoint = ?,
                aws_region = ?,
                aws_thing_name = ?,
                aws_client_cert = ?,
                aws_private_key = ?,
                aws_ca_cert = ?";

    $stmt = $con->prepare($sql);
    if (!$stmt) {
        die("Prepare failed: (" . $con->errno . ") " . $con->error);
    }

    $stmt->bind_param(
        "issisissiisssssss",
        $enable,
        $broker_type,
        $broker,
        $mqtt_sub_port,
        $client,
        $login,
        $login_username,
        $login_password,
        $mqtt_tls_enable,
        $qos_level,
        $mqtt_topic,
        $aws_endpoint,
        $aws_region,
        $aws_thing_name,
        $aws_client_cert,
        $aws_private_key,
        $aws_ca_cert
    );

    $success = $stmt->execute();
    $affected = $stmt->affected_rows;
    $stmt->close();

    // If no row was updated (table is empty), insert a new row
    // if ($affected == 0) {
    //     $insert_sql = "INSERT INTO mqtt_sub_conf (
    //         enable, broker_type, broker, port, client_id, login, username, password,
    //         tls, qos, topic, aws_endpoint, aws_region, aws_thing_name,
    //         aws_client_cert, aws_private_key, aws_ca_cert
    //     ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    //     $insert_stmt = $con->prepare($insert_sql);
    //     if (!$insert_stmt) {
    //         die("Insert prepare failed: (" . $con->errno . ") " . $con->error);
    //     }
    //     $insert_stmt->bind_param(
    //         "issiisssiisssssss",
    //         $enable,
    //         $broker_type,
    //         $broker,
    //         $mqtt_sub_port,
    //         $client,
    //         $login,
    //         $login_username,
    //         $login_password,
    //         $mqtt_tls_enable,
    //         $qos_level,
    //         $mqtt_topic,
    //         $aws_endpoint,
    //         $aws_region,
    //         $aws_thing_name,
    //         $aws_client_cert,
    //         $aws_private_key,
    //         $aws_ca_cert
    //     );
    //     $success = $insert_stmt->execute();
    //     $insert_stmt->close();
    //     if (!$success) {
    //         $_SESSION['error_message'] = "Insert failed: " . $con->error;
    //     }
    // } elseif (!$success) {
    //     $_SESSION['error_message'] = "Update failed: " . $con->error;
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
}

// ---- Trim event log and log change ----
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Subscriber page')";
mysqli_query($con, $sql);

header('Location: ../../mqtt-sub.php');
mysqli_close($con);
exit();
?>