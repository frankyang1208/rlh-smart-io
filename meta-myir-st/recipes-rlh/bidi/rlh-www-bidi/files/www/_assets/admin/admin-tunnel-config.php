<?php
session_start();
require '../includes/db-connection-include.php';

if (!isset($_SESSION['loggedin']) || $_SESSION['id'] == 2) {
    header('Location: ../../login.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) die('DB error: ' . mysqli_connect_error());

$topMode = $_POST['top_mode'] ?? 'perchannel';

mysqli_begin_transaction($con);
try {

    if ($topMode === 'legacy') {
        // =====================================================
        // LEGACY SHARED MODE  ->  write to pair_io only
        // type = 2 (Legacy)
        // =====================================================
        $link   = isset($_POST['legacy_enable'])     ? 1 : 0;
        $type   = (int)($_POST['io_mode'] ?? 0);
        $ip     = trim($_POST['legacy_remote_ip']    ?? '');
        $port   = (int)($_POST['legacy_remote_port'] ?? 0);
        $crypto = isset($_POST['legacy_enable_tls']) ? 1 : 0;

        if ($link && !filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4)) {
            throw new Exception('Please enter a valid IPv4 remote address.');
        }
        if ($link && ($port < 1 || $port > 65535)) {
            throw new Exception('Port must be between 1 and 65535.');
        }

        // pair_io is a single-row config table — UPDATE row 1.
        $stmt = mysqli_prepare($con,
            "UPDATE pair_io SET link=?, mode=1, type=?, pairip=?, port=?, crypto=?");
        mysqli_stmt_bind_param($stmt, 'iisii', $link, $type, $ip, $port, $crypto);
        if (!mysqli_stmt_execute($stmt)) {
            throw new Exception('Failed to save legacy pairing: ' . mysqli_stmt_error($stmt));
        }
        mysqli_stmt_close($stmt);
        
        
        if (!mysqli_query($con, "UPDATE pair_i SET link=0")) {
            throw new Exception('Failed to reset pair_i link: ' . mysqli_error($con));
        }
        
        if (!mysqli_query($con, "UPDATE pair_o SET link=0")) {
            throw new Exception('Failed to reset pair_o link: ' . mysqli_error($con));
        }

        // NOTE: We deliberately do NOT touch pair_i / pair_o here.
        // Their previous per-channel settings are preserved so that if the
        // user later switches back to Per-channel mode, their last setup
        // is still available.

    } else {
        // =====================================================
        // PER-CHANNEL MODE  ->  write to pair_i and pair_o
        // type = 0 (Client) or 1 (Server)
        // =====================================================

        // -----------------------------------------------------
        // 1) Demote pair_io so the page no longer renders as
        //    Legacy on the next load. We set type=0 (Client)
        //    and link=0. pairip is NOT NULL so store ''.
        // -----------------------------------------------------
        if (!mysqli_query($con, "UPDATE pair_io SET link=0, mode=0")) {
            throw new Exception('Failed to reset pair_i link: ' . mysqli_error($con));
        }
        
        // -----------------------------------------------------
        // 2) Write the per-channel settings.
        // -----------------------------------------------------
        foreach ([['input','pair_i'], ['output','pair_o']] as [$prefix, $table]) {

            $link   = isset($_POST[$prefix . '_enable'])     ? 1 : 0;
            $mode   = (int)($_POST[$prefix . '_mode']        ?? 0); // 0 = Client, 1 = Server
            $ip     = trim($_POST[$prefix . '_remote_ip']    ?? '');
            $port   = (int)($_POST[$prefix . '_remote_port'] ?? 0);
            $crypto = isset($_POST[$prefix . '_enable_tls']) ? 1 : 0;

            // In Server mode the "remote IP" field is not used — store empty
            // string so the NOT NULL constraint on pairip is satisfied.
            if ($mode === 1) {
                $ip = '';
            }

            if ($link && $mode === 0 &&
                !filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4)) {
                throw new Exception("$prefix: please enter a valid IPv4 remote address.");
            }
            if ($link && ($port < 1 || $port > 65535)) {
                throw new Exception("$prefix: port must be between 1 and 65535.");
            }

            $stmt = mysqli_prepare($con,
                "UPDATE $table SET link=?, type=?, pairip=?, port=?, crypto=?");
            mysqli_stmt_bind_param($stmt, 'iisii', $link, $mode, $ip, $port, $crypto);
            if (!mysqli_stmt_execute($stmt)) {
                throw new Exception("Failed to save $prefix pairing: " . mysqli_stmt_error($stmt));
            }
            mysqli_stmt_close($stmt);

            if ($mode === 1) {
                // Accept IP list is managed via add/delete-*-listen-ip.php,
                // so there is nothing to bulk-persist here.
            }
        }
    }

    mysqli_commit($con);
    
    // if (!mysqli_query($con, "UPDATE updated SET pair_io=1")) {
    //     throw new Exception('Failed to reset updated pair_io: ' . mysqli_error($con));
    // }
    $_SESSION['success_message'] = 'TCP/TLS tunnel configuration saved successfully.';

} catch (Exception $e) {
    mysqli_rollback($con);
    $_SESSION['error_message'] = $e->getMessage();
}

mysqli_close($con);
header('Location: ../../tunnel-config.php');
exit();