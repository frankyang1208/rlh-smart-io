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

// Function to sanitize filename
function sanitizeFilename($filename) {
    // Remove any path traversal attempts
    $filename = basename($filename);
    // Allow only alphanumeric, underscore, dash, dot
    $filename = preg_replace('/[^a-zA-Z0-9_.-]/', '', $filename);
    return $filename;
}

// Function to count client certificates in trustlist of opcua Server
function countClientCertificates() {
    $trustlist_dir = '/etc/ssl/opcua/server/trustlist/';
    if (!is_dir($trustlist_dir)) {
        return 0;
    }
    
    $count = 0;
    $files = glob($trustlist_dir . 'client_*.der');
    if ($files !== false) {
        $count = count($files);
    }
    return $count;
}

// Function to count client certificates in upload directory
function countUploadedClientCertificates() {
    $upload_dir = '/var/www/upload/';
    if (!is_dir($upload_dir)) {
        return 0;
    }
    
    $count = 0;
    $files = glob($upload_dir . 'client_*.der');
    if ($files !== false) {
        $count = count($files);
    }
    return $count;
}

// Define maximum number of client certificates allowed for embedded platform
define('MAX_CLIENT_CERTS', 20); // Adjust based on your embedded platform storage

// Allowed filenames for existing services (including DDS files)
$allowedFilenames = [
    // Existing services
    'ca.key', 'ca.crt', 'ca.pem', 
    'server.key', 'server.crt', 'server.pem', 
    'client.crt', 'client.key', 'client.pem',
    'server_cert.der', 'server_key.der',
    'client_cert.der', 'client_key.der',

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
    'permissions_subscriber_signed.p7s',
    
    'permissions_publisher.xml',
    'permissions_subscriber.xml', 
    'governance.xml'
];


if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    $http1   = isset($_POST['https_server1']) ? 1 : 0;
    $input1  = isset($_POST['input_tls_client1']) ? 1 : 0;
    $dnp1    = isset($_POST['dnp_tls_server1']) ? 1 : 0;
    $radius1 = isset($_POST['radius_auth_client1']) ? 1 : 0;
    $wpa1    = isset($_POST['wpa_supplicant1']) ? 1 : 0;
    $mqtt_pub1   = isset($_POST['mqtt_pub1']) ? 1 : 0;
    $mqtt_sub1   = isset($_POST['mqtt_sub1']) ? 1 : 0;
    $broker1 = isset($_POST['broker1']) ? 1 : 0;
    
    // DDS options
    $dds_pub1 = isset($_POST['dds_pub1']) ? 1 : 0;
    $dds_sub1 = isset($_POST['dds_sub1']) ? 1 : 0;
    $opcua_server1 = isset($_POST['opcua_server1']) ? 1 : 0;
    $opcua_client1 = isset($_POST['opcua_client1']) ? 1 : 0;
    
    if ($http1==0 && $input1==0 && $dnp1==0 && $radius1==0 && $wpa1==0 && 
        $mqtt_pub1==0 && $mqtt_sub1==0 && $broker1==0 && 
        $dds_pub1==0 && $dds_sub1==0 && 
        $opcua_client1==0 && $opcua_server1==0) {
        echo json_encode(["message" => "No selection made; no certificates will be uploaded!"]);
        exit;
    }
    
    if ($dds_pub1 && $dds_sub1) {
        // Both selected — pick publisher folder by default or reject
        echo json_encode([
            "message" => "Please upload DDS publisher and subscriber files separately (select only one at a time)."
        ]);
        exit;
    } 
    
    if (isset($_FILES['cert_file'])) {
        $uploadDirectory = '/var/www/upload/';
        
        // Ensure the upload directory exists
        ensureDirectoryExists($uploadDirectory);
        
        // ========== CHECK CLIENT CERTIFICATE LIMITATIONS ==========
        $client_cert_count = 0;
        $client_cert_limit_reached = false;
        $current_trustlist_count = 0;
        $available_slots = 0;
        
        if ($opcua_server1 == 1) {
            // Count current client certificates in trustlist
            $current_trustlist_count = countClientCertificates();
            
            // Count how many client_*.der files are being uploaded
            $uploading_client_count = 0;
            foreach ($_FILES['cert_file']['name'] as $index => $filename) {
                $sanitized_filename = sanitizeFilename($filename);
                $fileExtension = pathinfo($sanitized_filename, PATHINFO_EXTENSION);
                if (strtolower($fileExtension) === 'der' && strpos($sanitized_filename, 'client_') === 0) {
                    $uploading_client_count++;
                }
            }
            
            // Check if total would exceed maximum
            $total_after_upload = $current_trustlist_count + $uploading_client_count;
            $available_slots = MAX_CLIENT_CERTS - $current_trustlist_count;
            
            if ($total_after_upload > MAX_CLIENT_CERTS) {
                $client_cert_limit_reached = true;
                $client_cert_count = $uploading_client_count;
            }
        }
        
        // Iterate over each uploaded file
        $response = [];
        $files_uploaded = 0;
        $files_rejected = 0;
        
        foreach ($_FILES['cert_file']['name'] as $index => $filename) {
            $filename_size = $_FILES['cert_file']['size'][$index] / 1024; // File size in KB
            $fileExtension = pathinfo($filename, PATHINFO_EXTENSION);
            $sanitized_filename = sanitizeFilename($filename);
            
            $uploadOk = 0;
            $targetPath = '';
            $is_client_cert = false;
            
            // Check if this is an OPCUA client certificate (client_*.der)
            if ($opcua_server1 == 1 && strtolower($fileExtension) === 'der' && strpos($sanitized_filename, 'client_') === 0) {
                $is_client_cert = true;
                
                // Check if client certificate limit would be exceeded
                if ($client_cert_limit_reached) {
                    $response[] = [
                        "filename" => $filename, 
                        "message" => "REJECTED: Maximum of " . MAX_CLIENT_CERTS . " client certificates allowed. Current: " . $current_trustlist_count . ", Available: " . $available_slots . ". Please remove some existing certificates first."
                    ];
                    $files_rejected++;
                    continue;
                }
                
                // This is a client_*.der file for OPCUA trustlist
                $maxSize = 5; // KB
                if ($filename_size < $maxSize) {
                    $uploadOk = 1;
                    $targetPath = $uploadDirectory . $sanitized_filename;
                } else {
                    $response[] = ["filename" => $filename, "message" => "File size exceeds " . $maxSize . "KB limit for OPCUA client certificate."];
                    $files_rejected++;
                    continue;
                }
            }
            // Check if it's a standard OPCUA server certificate
            else if ($opcua_server1 == 1 && in_array($sanitized_filename, ['server_cert.der', 'server_key.der'])) {
                $maxSize = 5; // KB
                if ($filename_size < $maxSize) {
                    $uploadOk = 1;
                    $targetPath = $uploadDirectory . $sanitized_filename;
                } else {
                    $response[] = ["filename" => $filename, "message" => "File size exceeds " . $maxSize . "KB limit for OPCUA server certificate."];
                    $files_rejected++;
                    continue;
                }
            }
            // Check if the file is in the allowed filenames for other services
            else if (in_array($sanitized_filename, $allowedFilenames)) {
                // Set size limits based on file type
                $maxSize = 5; // All files limited to 5KB
                if ($filename_size < $maxSize) {
                    $uploadOk = 1;
                    $targetPath = $uploadDirectory . $sanitized_filename;
                } else {
                    $response[] = ["filename" => $filename, "message" => "File size exceeds " . $maxSize . "KB limit."];
                    $files_rejected++;
                    continue;
                }
            } else {
                $response[] = ["filename" => $filename, "message" => "Invalid file name. Allowed: " . implode(', ', $allowedFilenames) . " or client_*.der for OPCUA"];
                $files_rejected++;
                continue;
            }
            
            if ($uploadOk == 1) {
                // Delete the existing file if it exists
                deleteFileIfExists($targetPath);
                
                // Move the uploaded file
                if (move_uploaded_file($_FILES['cert_file']['tmp_name'][$index], $targetPath)) {
                    $response[] = ["filename" => $filename, "message" => "File successfully uploaded!"];
                    $files_uploaded++;
                } else {
                    $response[] = ["filename" => $filename, "message" => "Failed to move the uploaded file."];
                    $files_rejected++;
                }
            }
        }
        
        // If client certificate limit was reached, add a summary message
        if ($client_cert_limit_reached && $files_rejected > 0) {
            $response[] = [
                "filename" => "SUMMARY", 
                "message" => "⚠️ Client certificate limit reached: " . MAX_CLIENT_CERTS . " maximum allowed. " . 
                             "Current: " . $current_trustlist_count . ", " .
                             "Uploaded: " . $files_uploaded . ", " .
                             "Rejected: " . $files_rejected . ". " .
                             "Available slots: " . $available_slots
            ];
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
            mqtt_pub1 = $mqtt_pub1, 
            mqtt_sub1 = $mqtt_sub1,
            broker1 = $broker1,
            dds_pub1 = $dds_pub1,
            dds_sub1 = $dds_sub1,
            opcua_server1 = $opcua_server1,
            opcua_client1 = $opcua_client1;"; 
    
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