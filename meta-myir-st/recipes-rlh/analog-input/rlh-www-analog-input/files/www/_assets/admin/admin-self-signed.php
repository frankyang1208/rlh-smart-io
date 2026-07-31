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
//if (isset($_POST['selfgenerate'])) { // the form was actually submitted
    $http   = isset($_POST['https_server']) ? 1 : 0;
    $input  = isset($_POST['input_tls_client']) ? 1 : 0;
    $dnp    = isset($_POST['dnp_tls_server']) ? 1 : 0;
    $radius = isset($_POST['radius_auth_client']) ? 1 : 0;
    $wpa = isset($_POST['wpa_supplicant']) ? 1 : 0;
    $mqtt = isset($_POST['mqtt']) ? 1 : 0;
    $broker = isset($_POST['broker']) ? 1 : 0;
    
    $dds_pub = isset($_POST['dds_pub']) ? 1 : 0;
    $opcua = isset($_POST['opcua_server']) ? 1 : 0;
    
    if ($http==0 && $input==0 && $dnp ==0 && $radius==0 && $wpa==0 && $mqtt==0 && $broker==0 && $dds_pub==0 && $dds_sub==0 && $opcua==0) {
        echo json_encode(["message" => "No selection made; no certificates will be created!"]);
    }
    else {
        // Update the certificate table with all selections including DDS
        $sql  = "UPDATE certificate SET 
                http = $http, 
                input = $input, 
                dnp = $dnp, 
                radius = $radius, 
                wpa = $wpa, 
                mqtt = $mqtt, 
                broker = $broker,
                dds_pub = $dds_pub,
                opcua = $opcua;"; 
        
        $sql2 = "UPDATE updated SET cert_self=1;";
        
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            // Success - database updated
            $message = "Request to create self-signed certificates successfully! ";
            
            // Build list of requested certificates
            $requested = array();
            if ($http) $requested[] = "HTTPS Server";
            if ($input) $requested[] = "Pairing TLS";
            if ($dnp) $requested[] = "DNP TLS";
            if ($radius) $requested[] = "Radius Client";
            if ($wpa) $requested[] = "802.1x Supplicant";
            if ($mqtt) $requested[] = "MQTT Publisher";
            if ($broker) $requested[] = "MQTT Broker";
            if ($dds_pub) $requested[] = "DDS Publisher & Subscriber";
            if ($opcua) $requested[] = "OPCUA Server";
            //if ($dds_sub) $requested[] = "DDS Subscriber";
            
            if (!empty($requested)) {
                $message .= "Requested: " . implode(", ", $requested) . ". ";
            }
            
            $message .= "Please wait a moment and check it.";
            
            echo json_encode(["message" => $message]);
            $_SESSION['success_message_self'] = 'Your self-generated certificate request was successful. Please wait a moment, then refresh the page to view the certificates.';
        }
        else {
            echo json_encode(["message" => "ERROR: Was not able to update the database. " . mysqli_error($con)]);
        }
    }
} 
else {
    echo json_encode(["message" => "Invalid request method."]);
}

mysqli_close($con);

?>