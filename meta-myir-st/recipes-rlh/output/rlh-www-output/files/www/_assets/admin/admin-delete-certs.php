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
    $http2   = isset($_POST['https_server2']) ? 1 : 0;
    $input2  = isset($_POST['input_tls_client2']) ? 1 : 0;
    $dnp2    = isset($_POST['dnp_tls_server2']) ? 1 : 0;
    $radius2 = isset($_POST['radius_auth_client2']) ? 1 : 0;
    $wpa2    = isset($_POST['wpa_supplicant2']) ? 1 : 0;
    $mqtt2   = isset($_POST['mqtt2']) ? 1 : 0;
    $broker2   = isset($_POST['broker2']) ? 1 : 0;
    
    // DDS options
    $dds_pub2 = isset($_POST['dds_pub2']) ? 1 : 0;
    $dds_sub2 = isset($_POST['dds_sub2']) ? 1 : 0;
    
    $opcua2   = isset($_POST['opcua_client2']) ? 1 : 0;
    
    if ($http2==0 && $input2==0 && $dnp2 ==0 && $radius2==0 && $wpa2==0 && $mqtt2==0 && $broker2==0 && $dds_pub2 == 0 && $dds_sub2 == 0 && opcua2 == 0) {
         echo json_encode(["message" => "No selection made; no certificates will be deleted!"]);
    }
    else {
         $sql  = "UPDATE certificate SET 
                                        http2     = $http2, 
                                        input2    = $input2, 
                                        dnp2      = $dnp2, 
                                        radius2   = $radius2, 
                                        wpa2      = $wpa2, 
                                        mqtt2     = $mqtt2, 
                                        broker2   = $broker2, 
                                        dds_pub2  = $dds_pub2, 
                                        dds_sub2  = $dds_sub2,
                                        opcua2    = $opcua2;"; 
         $sql2 = "UPDATE updated SET cert_delete=1;";
         if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
             // nothing
         }
         else {
             echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
         }
         echo json_encode(["message" => "Selected certificates will be deleted!"]);
         $_SESSION['success_message_delete'] = 'Selected certificates delete request was successful. Please wait a moment, then refresh the page to view the certificates.'; // add an error message to the success message
    }
} 
else {
    echo json_encode(["message" => "Invalid request method."]);
}

mysqli_close($con);
//header('Location: ../../certificates.php'); // *** redirect back to page and show success message
?>
