<?php
require '../includes/db-connection-include.php';
session_start();

// Connect to DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (!$con) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fetch current configuration
$sql = "SELECT * FROM web FOR UPDATE;";
$result = mysqli_query($con, $sql);
if (!$result) {
    die('Failed to fetch web configuration: ' . mysqli_error($con));
}
$row = mysqli_fetch_assoc($result);

// Previous values
$pre_enable_http    = $row['http'];
$pre_http_port      = $row['http_port'];
$pre_enable_https   = $row['https'];
$pre_https_port     = $row['https_port'];
$pre_webserver_name = $row['webserver_name'];
$pre_enable_rest    = $row['rest_api'];
$pre_key_token      = $row['key_token'];

// Check if form submitted
if (isset($_POST['submit'])) {

    // HTTP / HTTPS / REST enable flags
    $http_enable  = isset($_POST['enable_http']) ? 1 : 0;
    $https_enable = isset($_POST['enable_https']) ? 1 : 0;
    $rest_enable  = isset($_POST['enable_rest_api']) ? 1 : 0;

    // Ports (use previous value if not submitted)
    $http_port  = isset($_POST['http_port']) ? intval($_POST['http_port']) : $pre_http_port;
    $https_port = isset($_POST['https_port']) ? intval($_POST['https_port']) : $pre_https_port;

    // Web server name
    $server_name = isset($_POST['webname']) ? trim($_POST['webname']) : $pre_webserver_name;

    // REST key token (use previous if not submitted)
    $key_token = isset($_POST['key_token']) ? trim($_POST['key_token']) : $pre_key_token;

    // Check if any changes
    if (
        $pre_enable_http    === $http_enable &&
        $pre_http_port      === $http_port &&
        $pre_enable_https   === $https_enable &&
        $pre_https_port     === $https_port &&
        $pre_webserver_name === $server_name &&
        $pre_enable_rest    === $rest_enable &&
        $pre_key_token      === $key_token
    ) {
        $_SESSION['error_message_web'] = 'No changes were made because the submitted data is the same as the existing configuration';
        $_SESSION['success_message_web'] = '';
    } else {

        $valid = true;

        // Validate web server name
        if (!filter_var($server_name, FILTER_VALIDATE_DOMAIN, FILTER_FLAG_HOSTNAME) || !preg_match('/\.[a-z]{2,}$/i', $server_name)) {
            $valid = false;
        }

        // Validate ports if enabled
        if (($http_enable && ($http_port <= 0 || $http_port > 65535)) ||
            ($https_enable && ($https_port <= 0 || $https_port > 65535))) {
            $valid = false;
        }

        // Validate REST key token if enabled
        if ($rest_enable && empty($key_token)) {
            $valid = false;
        }

        if ($valid) {
            // Update web configuration using prepared statement
            $stmt = $con->prepare("
                UPDATE web SET
                    http=?,
                    https=?,
                    http_port=?,
                    https_port=?,
                    webserver_name=?,
                    rest_api=?,
                    key_token=?
            ");
            $stmt->bind_param(
                "iiiisis",
                $http_enable,
                $https_enable,
                $http_port,
                $https_port,
                $server_name,
                $rest_enable,
                $key_token
            );

            if ($stmt->execute()) {
                // Update updated table
                mysqli_query($con, "UPDATE updated SET web=1");

                // Log event
                $stmt_log = $con->prepare("INSERT INTO event_log (log_text) VALUES (?)");
                $log_text = 'System: Configuration change submitted from web interface Web page';
                $stmt_log->bind_param("s", $log_text);
                $stmt_log->execute();

                // Keep last 150 logs
                mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

                $_SESSION['success_message_web'] = 'You successfully updated the web configuration.';
                $_SESSION['error_message_web'] = '';
            } else {
                $_SESSION['error_message_web'] = 'Database update failed: ' . $stmt->error;
                $_SESSION['success_message_web'] = '';
            }

            $stmt->close();
        } else {
            $_SESSION['error_message_web'] = 'You failed to update the web configuration, please check your input.';
            $_SESSION['success_message_web'] = '';
        }
    }

    header('Location: ../../web.php');
    mysqli_close($con);
    exit();
}

mysqli_close($con);
?>
