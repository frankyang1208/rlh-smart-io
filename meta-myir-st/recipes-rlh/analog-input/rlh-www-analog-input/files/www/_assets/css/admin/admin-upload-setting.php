<?php
require '../includes/db-connection-include.php';
session_start();
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (!$con) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Function to delete a file
function deleteFileIfExists($filePath) {
    if (is_file($filePath)) {
        unlink($filePath);
    }
}

$allowedFilenames = ['smart_db.sql']; // Updated to match the form
$uploadDirectory = '/var/www/upload/';
$response = [];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    if (isset($_FILES['sql_file'])) {
        $filename = $_FILES['sql_file']['name'];
        $filesize = $_FILES['sql_file']['size'] / 1024; // Size in KB

        if (in_array($filename, $allowedFilenames) && $filesize < 50) {
            $uploadedFile = $uploadDirectory . $filename;

            // Ensure the directory exists
            if (!is_dir($uploadDirectory)) {
                mkdir($uploadDirectory, 0777, true);
            }

            // Remove the existing file if necessary
            deleteFileIfExists($uploadedFile);

            if (move_uploaded_file($_FILES['sql_file']['tmp_name'], $uploadedFile)) {
                $response = ["filename" => $filename, "message" => "File successfully uploaded, Please wait a moment while the system is configured using the uploaded file!"];
                $stmt = $con->prepare("UPDATE updated SET set_file = 1");
                $stmt->execute();
            } else {
                $response = ["filename" => $filename, "message" => "Failed to move the uploaded file."];
            }
        } else {
            $response = ["filename" => $filename, "message" => "Invalid file type or size exceeds 50KB."];
        }
    } else {
        $response = ["message" => "No file uploaded or there was an error during upload."];
    }
} else {
    $response = ["message" => "Invalid request method."];
}

// Send JSON response
echo json_encode($response);
mysqli_close($con);
?>
