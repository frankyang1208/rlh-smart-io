<?php 
require '../includes/db-connection-include.php';

session_start();

// Connect DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

if (isset($_POST['submit'])) {

    $default_used = 0;

    // =========================
    // Enable
    // =========================
    $dds_enable = isset($_POST['dds_enable']) ? 1 : 0;

    // =========================
    // Core DDS
    // =========================
    $domain_id = intval($_POST['domain_id'] ?? 42);
    if ($domain_id <= 0) { $domain_id = 42; $default_used = 1; }

    $topic = mysqli_real_escape_string($con, $_POST['topic'] ?? 'device/relay/1/state');
    if (empty($topic)) { $topic = 'device/relay/1/state'; $default_used = 1; }

    // =========================
    // QoS (UNIFIED)
    // =========================
    $reliability = $_POST['reliability'] ?? 'RELIABLE';
    $valid_reliability = ['BEST_EFFORT', 'RELIABLE'];
    if (!in_array($reliability, $valid_reliability)) {
        $reliability = 'RELIABLE';
        $default_used = 1;
    }

    $durability = $_POST['durability'] ?? 'TRANSIENT_LOCAL';
    $valid_durability = ['VOLATILE', 'TRANSIENT_LOCAL'];
    if (!in_array($durability, $valid_durability)) {
        $durability = 'TRANSIENT_LOCAL';
        $default_used = 1;
    }

    $deadline = intval($_POST['deadline'] ?? 100);
    if ($deadline <= 0) { $deadline = 100; $default_used = 1; }

    // =========================
    // Participants
    // =========================
    $pub_participant = mysqli_real_escape_string($con, $_POST['pub_participant'] ?? 'Publisher1');
    if (empty($pub_participant)) { $pub_participant = 'Publisher1'; $default_used = 1; }

    $sub_participant = mysqli_real_escape_string($con, $_POST['sub_participant'] ?? 'Subscriber1');
    if (empty($sub_participant)) { $sub_participant = 'Subscriber1'; $default_used = 1; }

    // =========================
    // Data Type + Payload
    // =========================
    /***
    $data_type = $_POST['data_type'] ?? 'boolean';
    $valid_types = ['boolean', 'int', 'string'];
    if (!in_array($data_type, $valid_types)) {
        $data_type = 'boolean';
        $default_used = 1;
    }

    $payload = trim($_POST['pub_default_payload'] ?? '');

    switch($data_type) {
        case 'boolean':
            $val = strtolower($payload);
            if (in_array($val, ['true','1','on','yes'])) {
                $payload = 'true';
            } elseif (in_array($val, ['false','0','off','no'])) {
                $payload = 'false';
            } else {
                $payload = 'false';
                $default_used = 1;
            }
            break;

        case 'int':
            if (is_numeric($payload)) {
                $payload = (int)$payload;
            } else {
                $payload = 0;
                $default_used = 1;
            }
            break;

        case 'string':
            $payload = trim($payload, '"\'');
            if (empty($payload)) {
                $payload = 'OFF';
                $default_used = 1;
            }
            if (strlen($payload) > 255) {
                $payload = substr($payload, 0, 255);
                $default_used = 1;
            }
            break;
    }
 
    $payload = mysqli_real_escape_string($con, $payload);
    ***/
    // =========================
    // Publish Rate
    // =========================
    $pub_publish_rate = intval($_POST['pub_publish_rate'] ?? 1);
    if ($pub_publish_rate <= 0) { $pub_publish_rate = 1; $default_used = 1; }

    // =========================
    // Transport
    // =========================
    $transport = $_POST['transport'] ?? 'RTPS_UDP';
    $valid_transport = ['RTPS_UDP','RTPS_SECURE','TCP','TCP_TLS'];
    if (!in_array($transport, $valid_transport)) {
        $transport = 'RTPS_UDP';
        $default_used = 1;
    }

    $transport = mysqli_real_escape_string($con, $transport);

    // =========================
    // UPSERT
    // =========================
    $check = mysqli_query($con, "SELECT id FROM dds_config WHERE id=1");

    if (mysqli_num_rows($check) > 0) {

        $sql = "UPDATE dds_config SET
                enable = $dds_enable,
                domain_id = $domain_id,
                topic = '$topic',
                reliability = '$reliability',
                durability = '$durability',
                deadline = $deadline,
                pub_participant = '$pub_participant',
                sub_participant = '$sub_participant',
                pub_publish_rate = $pub_publish_rate,
                transport = '$transport'
                WHERE id = 1";

    } else {

        $sql = "INSERT INTO dds_config (
                id, enable, domain_id,
                topic, 
                reliability, durability, deadline,
                pub_participant, sub_participant,
                pub_publish_rate,
                transport
                ) VALUES (
                1, $dds_enable, $domain_id,
                '$topic',
                '$reliability', '$durability', $deadline,
                '$pub_participant', '$sub_participant',
                $pub_publish_rate,
                '$transport'
                )";
    }

    // =========================
    // Execute
    // =========================
    if (!mysqli_query($con, $sql)) {
        $_SESSION['error_message_dds'] = "ERROR: " . mysqli_error($con);
    } else {

        mysqli_query($con, "UPDATE updated SET dds = 1");

        $_SESSION['success_message_dds'] = $default_used
            ? "DDS config updated (defaults applied)."
            : "DDS config updated successfully.";

        $_SESSION['error_message_dds'] = '';
    }

    // =========================
    // Log
    // =========================
    $log = "System: DDS configuration changed - topic=$topic, qos=$reliability/$durability, deadline={$deadline}ms";
    mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('$log')");

    mysqli_query($con, "
        DELETE FROM event_log WHERE id NOT IN (
            SELECT id FROM (
                SELECT id FROM event_log ORDER BY id DESC LIMIT 150
            ) t
        )
    ");

    header('Location: ../../dds-config.php');
    mysqli_close($con);
    exit();
}
?>