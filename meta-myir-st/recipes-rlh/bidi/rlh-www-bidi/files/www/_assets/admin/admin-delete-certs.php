<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();
// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    // If there is an error with the connection, stop the script and display the error.
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}
?>

<?php
header('Content-Type: application/json');
if ($_SERVER['REQUEST_METHOD'] == 'POST') {

    $http2         = isset($_POST['https_server2'])       ? 1 : 0;
    $input2        = isset($_POST['input_tls_client2'])   ? 1 : 0;
    $dnp2          = isset($_POST['dnp_tls_server2'])     ? 1 : 0;
    $radius2       = isset($_POST['radius_auth_client2']) ? 1 : 0;
    $wpa2          = isset($_POST['wpa_supplicant2'])     ? 1 : 0;

    // ---- MQTT split into pub / sub ----
    $mqtt_pub2     = isset($_POST['mqtt_pub2'])           ? 1 : 0;
    $mqtt_sub2     = isset($_POST['mqtt_sub2'])           ? 1 : 0;
    $broker2       = isset($_POST['broker2'])             ? 1 : 0;

    // ---- DDS ----
    $dds_pub2      = isset($_POST['dds_pub2'])            ? 1 : 0;
    $dds_sub2      = isset($_POST['dds_sub2'])            ? 1 : 0;

    // ---- OPC UA ----
    $opcua_client2 = isset($_POST['opcua_client2'])       ? 1 : 0;
    $opcua_server2 = isset($_POST['opcua_server2'])       ? 1 : 0;

    $anySelected = ($http2 || $input2 || $dnp2 || $radius2 || $wpa2 ||
                    $mqtt_pub2 || $mqtt_sub2 || $broker2 ||
                    $dds_pub2 || $dds_sub2 ||
                    $opcua_client2 || $opcua_server2);

    if (!$anySelected) {
        echo json_encode(["message" => "No selection made; no certificates will be deleted!"]);
        exit;
    }

    $sql = "UPDATE certificate SET
                http2         = ?,
                input2        = ?,
                dnp2          = ?,
                radius2       = ?,
                wpa2          = ?,
                mqtt_pub2     = ?,
                mqtt_sub2     = ?,
                broker2       = ?,
                dds_pub2      = ?,
                dds_sub2      = ?,
                opcua_client2 = ?,
                opcua_server2 = ?
            ";

    // Single-row flag table -> no WHERE clause
    $sql2 = "UPDATE updated SET cert_delete = 1;";

    $stmt = $con->prepare($sql);
    if (!$stmt) {
        error_log("Prepare failed: " . $con->error);
        echo json_encode(["message" => "Database error (prepare)."]);
        exit;
    }

    // 12 integer markers
    $stmt->bind_param(
        "iiiiiiiiiiii",
        $http2, $input2, $dnp2, $radius2, $wpa2,
        $mqtt_pub2, $mqtt_sub2, $broker2,
        $dds_pub2, $dds_sub2, $opcua_client2, $opcua_server2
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

    $_SESSION['success_message_delete'] =
        'Selected certificates delete request was successful. '
      . 'Please wait a moment, then refresh the page to view the certificates.';

    echo json_encode(["message" => "Selected certificates will be deleted!"]);
}
else {
    echo json_encode(["message" => "Invalid request method."]);
}

mysqli_close($con);
//header('Location: ../../certificates.php'); // *** redirect back to page and show success message
?>