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
    // QoS (Commented out - not used)
    // =========================
    //$reliability = $_POST['reliability'] ?? 'RELIABLE';
    //$valid_reliability = ['BEST_EFFORT', 'RELIABLE'];
    //if (!in_array($reliability, $valid_reliability)) {
    //    $reliability = 'RELIABLE';
    //    $default_used = 1;
    //}

    // $durability = $_POST['durability'] ?? 'TRANSIENT_LOCAL';
    // $valid_durability = ['VOLATILE', 'TRANSIENT_LOCAL'];
    // if (!in_array($durability, $valid_durability)) {
    //     $durability = 'TRANSIENT_LOCAL';
    //     $default_used = 1;
    // }

    // $deadline = intval($_POST['deadline'] ?? 100);
    // if ($deadline <= 0) { $deadline = 100; $default_used = 1; }

    // =========================
    // Participants
    // =========================
    $pub_participant = mysqli_real_escape_string($con, $_POST['pub_participant'] ?? 'Publisher1');
    if (empty($pub_participant)) { $pub_participant = 'Publisher1'; $default_used = 1; }

    $sub_participant = mysqli_real_escape_string($con, $_POST['sub_participant'] ?? 'Subscriber1');
    if (empty($sub_participant)) { $sub_participant = 'Subscriber1'; $default_used = 1; }

    // =========================
    // Publish Rate
    // =========================
    $pub_publish_rate = intval($_POST['pub_publish_rate'] ?? 1);
    if ($pub_publish_rate <= 0) { $pub_publish_rate = 1; $default_used = 1; }

    // =========================
    // Transport - Updated options
    // =========================
    // Transport - Single option
    $transport = 'RTPS_UDP';  // Always use RTPS_UDP
    $transport = mysqli_real_escape_string($con, $transport);
    //$transport = $_POST['transport'] ?? 'RTPS_UDP';
    //$valid_transport = ['RTPS_UDP', 'RTPS_UDP_DISCOVERY'];  // Removed RTPS_SECURE, added RTPS_UDP_DISCOVERY
    //if (!in_array($transport, $valid_transport)) {
    //    $transport = 'RTPS_UDP';
    //    $default_used = 1;
    //}
    //
    //$transport = mysqli_real_escape_string($con, $transport);
    
    // Note: Certificate files are now managed in the Certificate Management page
    // The DDS configuration only stores basic settings
    // Actual certificate files are uploaded and managed separately in certs-management.php
    // RTPS_SECURE has been disabled due to OpenSSL/OpenDDS 3.30 compatibility issues

    // =========================
    // UPDATE database
    // =========================
    $sql = "UPDATE dds_config SET
            enable = $dds_enable,
            domain_id = $domain_id,
            topic = '$topic',
            pub_participant = '$pub_participant',
            sub_participant = '$sub_participant',
            pub_publish_rate = $pub_publish_rate,
            transport = '$transport'
            WHERE id = 1";        

    // =========================
    // Execute
    // =========================
    if (!mysqli_query($con, $sql)) {
        $_SESSION['error_message_dds'] = "ERROR: " . mysqli_error($con);
    } else {
        mysqli_query($con, "UPDATE updated SET dds = 1");
        
        // Updated success messages for new transport options
        if ($transport === 'RTPS_UDP_DISCOVERY') {
            $_SESSION['success_message_dds'] = "DDS config updated with RTPS_UDP + RTPS Discovery transport.";
        } else {
            $_SESSION['success_message_dds'] = $default_used
                ? "DDS config updated (defaults applied)."
                : "DDS config updated successfully.";
        }
        
        $_SESSION['error_message_dds'] = '';
    }

    // =========================
    // Log
    // =========================
    $log = "System: DDS configuration changed - topic=$topic, domainid=$domain_id, transport=$transport";
    mysqli_query($con, "INSERT INTO event_log (log_text) VALUES ('$log')");

    // Clean old logs (keep last 150)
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

header('Location: ../../dds-config.php');
exit();
?>