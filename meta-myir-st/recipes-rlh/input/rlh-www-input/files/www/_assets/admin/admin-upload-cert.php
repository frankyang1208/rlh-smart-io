<?php require '../includes/db-connection-include.php'; ?>

<?php
session_start();
// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}
?>


<?php
//header('Content-Type: application/json');

// Function to delete a specific file
function deleteFileIfExists($filePath) {
    if (is_file($filePath)) {
        unlink($filePath);
    }
}

// Function to ensure directory exists
function ensureDirectoryExists($directory) {
    if (!is_dir($directory)) {
        mkdir($directory, 0755, true);
    }
}

// Allowed filenames for existing services (including DDS files)
$allowedFilenames = [
    // Existing services
    'ca.key', 'ca.crt', 'ca.pem', 
    'server.key', 'server.crt', 'server.pem', 
    'client.crt', 'client.key', 'client.pem',
    'ca_cert.der','server_cert.der', 'server_key.der',

    // ===============================
    // DDS (OpenDDS Security)
    // ===============================
    'identity_ca_cert.pem',
    'permissions_ca_cert.pem',
    'publisher_part_cert.pem',
    'publisher_part_private_key.pem',
    'subscriber_part_cert.pem',
    'subscriber_part_private_key.pem',
    'governance_signed.p7s',
    'permissions_publisher_signed.p7s',
    'permissions_subscriber_signed.p7s'
];


if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    $http1   = isset($_POST['https_server1']) ? 1 : 0;
    $input1  = isset($_POST['input_tls_client1']) ? 1 : 0;
    $dnp1    = isset($_POST['dnp_tls_server1']) ? 1 : 0;
    $radius1 = isset($_POST['radius_auth_client1']) ? 1 : 0;
    $wpa1    = isset($_POST['wpa_supplicant1']) ? 1 : 0;
    $mqtt1   = isset($_POST['mqtt1']) ? 1 : 0;
    $broker1 = isset($_POST['broker1']) ? 1 : 0;
    
    // DDS options
    $dds_pub1 = isset($_POST['dds_pub1']) ? 1 : 0;
    $opcua1 = isset($_POST['opcua_server1']) ? 1 : 0;
    // $dds_sub1 = isset($_POST['dds_sub1']) ? 1 : 0;
    
    if ($http1==0 && $input1==0 && $dnp1==0 && $radius1==0 && $wpa1==0 && $mqtt1==0 && $broker1==0 && $dds_pub1==0 && $opcua1==0) {
        echo json_encode(["message" => "No selection made; no certificates will be uploaded!"]);
        exit;
    }
    
    if (isset($_FILES['cert_file'])) {
        $uploadDirectory = '/var/www/upload/';
        
        // Ensure the upload directory exists
        ensureDirectoryExists($uploadDirectory);
        
        // Iterate over each uploaded file
        $response = [];
        
        foreach ($_FILES['cert_file']['name'] as $index => $filename) {
            $filename_size = $_FILES['cert_file']['size'][$index] / 1024; // File size in KB
            $fileExtension = pathinfo($filename, PATHINFO_EXTENSION);
            
            $uploadOk = 0;
            $targetPath = '';
            
            // Check if the file is in the allowed filenames
            if (in_array($filename, $allowedFilenames)) {
                // Set size limits based on file type
                
                $maxSize = 5; // All files limited to 5KB
                if ($filename_size < $maxSize) {
                    $uploadOk = 1;
                    $targetPath = $uploadDirectory . $filename;
                } else {
                    $response[] = ["filename" => $filename, "message" => "File size exceeds " . $maxSize . "KB limit."];
                    continue;
                }
            } else {
                $response[] = ["filename" => $filename, "message" => "Invalid file name. Allowed: " . implode(', ', $allowedFilenames)];
                continue;
            }
            
            if ($uploadOk == 1) {
                // Delete the existing file if it exists
                deleteFileIfExists($targetPath);
                
                // Move the uploaded file
                if (move_uploaded_file($_FILES['cert_file']['tmp_name'][$index], $targetPath)) {
                    $response[] = ["filename" => $filename, "message" => "File successfully uploaded!"];
                } else {
                    $response[] = ["filename" => $filename, "message" => "Failed to move the uploaded file."];
                }
            }
        }
        
        // Return the response in JSON format
        echo json_encode($response);
    } else {
        echo json_encode(["message" => "No file uploaded or there was an error uploading the files."]);
    }
    
    // Update the database with the selections
    $sql = "UPDATE certificate SET 
            http1 = $http1, 
            input1 = $input1, 
            dnp1 = $dnp1, 
            radius1 = $radius1, 
            wpa1 = $wpa1, 
            mqtt1 = $mqtt1, 
            broker1 = $broker1,
            dds_pub1 = $dds_pub1,
            opcua1 = $opcua1;"; 
    
    $sql2 = "UPDATE updated SET cert_upload=1;";
    
    if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
        // Success - database updated
    } else {
        error_log("ERROR: Was not able to execute SQL. " . mysqli_error($con));
    }
    
    $_SESSION['success_message_upload'] = 'Your uploaded certificate(s) was successful. Please wait a moment, then refresh the page to view the certificates.';
    
} else {
    echo json_encode(["message" => "Invalid request method."]);
}

mysqli_close($con);
?>