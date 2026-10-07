<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();
// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}
?>

<?php
header('Content-Type: application/json');
if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    $http         = isset($_POST['https_server'])        ? 1 : 0;
    $input        = isset($_POST['input_tls_client'])    ? 1 : 0;
    $dnp          = isset($_POST['dnp_tls_server'])      ? 1 : 0;
    $radius       = isset($_POST['radius_auth_client'])  ? 1 : 0;
    $wpa          = isset($_POST['wpa_supplicant'])      ? 1 : 0;

    $mqtt_pub     = isset($_POST['mqtt_pub'])            ? 1 : 0;
    $mqtt_sub     = isset($_POST['mqtt_sub'])            ? 1 : 0;
    $broker       = isset($_POST['broker'])              ? 1 : 0;

    $dds_pub      = isset($_POST['dds_pub'])             ? 1 : 0;
    $dds_sub      = isset($_POST['dds_sub'])             ? 1 : 0;

    $opcua_client = isset($_POST['opcua_client'])        ? 1 : 0;
    $opcua_server = isset($_POST['opcua_server'])        ? 1 : 0;

    $anySelected = ($http || $input || $dnp || $radius || $wpa ||
                    $mqtt_pub || $mqtt_sub || $broker ||
                    $dds_pub || $dds_sub ||
                    $opcua_client || $opcua_server);

    if (!$anySelected) {
        echo json_encode(["message" => "No selection made; no certificates will be created!"]);
        exit;
    }

    $sql = "UPDATE certificate SET
                http         = ?,
                input        = ?,
                dnp          = ?,
                radius       = ?,
                wpa          = ?,
                mqtt_pub     = ?,
                mqtt_sub     = ?,
                broker       = ?,
                dds_pub      = ?,
                dds_sub      = ?,
                opcua_client = ?,
                opcua_server = ?
            ";

    // Single-row flag table -> no WHERE clause
    $sql2 = "UPDATE updated SET cert_self = 1;";

    $stmt = $con->prepare($sql);
    if (!$stmt) {
        error_log("Prepare failed: " . $con->error);
        echo json_encode(["message" => "Database error (prepare)."]);
        exit;
    }

    $stmt->bind_param(
        "iiiiiiiiiiii",
        $http, $input, $dnp, $radius, $wpa,
        $mqtt_pub, $mqtt_sub, $broker,
        $dds_pub, $dds_sub, $opcua_client, $opcua_server
    );

    if (!$stmt->execute()) {
        error_log("Execute failed: " . $stmt->error);
        $stmt->close();
        echo json_encode(["message" => "Database error (execute)."]);
        exit;
    }
    $stmt->close();

    if (!mysqli_query($con, $sql2)) {
        error_log("Query failed: $sql2 - " . mysqli_error($con));
        echo json_encode(["message" => "Database error (execute #2)."]);
        exit;
    }

    $_SESSION['success_message_self'] =
        'Your self-generated certificate request was successful. '
      . 'Please wait a moment, then refresh the page to view the certificates.';

    echo json_encode([
        "message" => "Request to create self-signed certificates successfully! "
                   . "Please wait a moment and check it."
    ]);
}
else {
    echo json_encode(["message" => "Invalid request method."]);
}

mysqli_close($con);
?>