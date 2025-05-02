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

// Allowed filenames
$allowedFilenames = ['ca.key', 'ca.crt', 'server.key', 'server.crt', 'client.crt', 'client.key'];

if ($_SERVER['REQUEST_METHOD'] == 'POST') {
//if (isset($_POST['uploadgenerate'])) { // the form was actually submitted
    $http1   = isset($_POST['https_server1']) ? 1 : 0;
    $input1  = isset($_POST['input_tls_client1']) ? 1 : 0;
    $dnp1    = isset($_POST['dnp_tls_server1']) ? 1 : 0;
    $radius1 = isset($_POST['radius_auth_client1']) ? 1 : 0;
    $wpa1    = isset($_POST['wpa_supplicant1']) ? 1 : 0;
    $mqtt1   = isset($_POST['mqtt1']) ? 1 : 0;
    if ($http1==0 && $input1==0 && $dnp1 ==0 && $radius1==0 && $wpa1==0 && $mqtt1==0) {
        echo json_encode(["message" => "No selection made; no certificates will be uploaded!"]);
        exit;
    }
    
    if (isset($_FILES['cert_file'])) {
        $uploadDirectory = '/var/www/upload/';
        $pattern = '*.{key,crt}'; // Adjust pattern to match both key and crt files

        // Ensure the upload directory exists
        if (!is_dir($uploadDirectory)) {
            mkdir($uploadDirectory, 0777, true);
        }

        // Iterate over each uploaded file
        $response = [];
        foreach ($_FILES['cert_file']['name'] as $index => $filename) {
            $filename_size = $_FILES['cert_file']['size'][$index] / 1024; // File size in KB

            // Check if the file is in the allowed filenames and its size is below the threshold (3KB)
            if (in_array($filename, $allowedFilenames) && $filename_size < 3) {
                $uploadOk = 1;
            } else {
                $uploadOk = 0;
                $response[] = ["filename" => $filename, "message" => "Invalid file type or size exceeds 3KB."];
                continue;
            }

            if ($uploadOk == 1) {
                $uploadedFile = $uploadDirectory . $filename; // Save the file with the original name
                
                // Delete the existing file if it exists
                deleteFileIfExists($uploadedFile);
                
                // Replace the existing file if it exists
                if (move_uploaded_file($_FILES['cert_file']['tmp_name'][$index], $uploadedFile)) {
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
    
    //$http1   = isset($_POST['https_server1']) ? 1 : 0;
    //$input1  = isset($_POST['input_tls_client1']) ? 1 : 0;
    //$dnp1    = isset($_POST['dnp_tls_server1']) ? 1 : 0;
    //$radius1 = isset($_POST['radius_auth_client1']) ? 1 : 0;
    //$wpa1    = isset($_POST['wpa_supplicant1']) ? 1 : 0;
    $sql = "UPDATE certificate SET http1 = $http1, input1 = $input1, dnp1 = $dnp1, radius1 = $radius1, wpa1 = $wpa1, mqtt1 = $mqtt1;"; 
    $sql2 = "UPDATE updated SET cert_upload=1;";
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    $_SESSION['success_message_upload'] = 'Your uploaded certificate(s) was successful. Please wait a moment, then refresh the page to view the certificates.'; // add an error message to the success message
    
} else {
    echo json_encode(["message" => "Invalid request method."]);
}

//header('Location: ../../certificates.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>

