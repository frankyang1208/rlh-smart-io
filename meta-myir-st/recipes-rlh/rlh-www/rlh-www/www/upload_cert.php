<?php
header('Content-Type: application/json');

// Function to delete existing files with a specific pattern
function deleteCertFiles($directory, $pattern) {
    $files = glob($directory . $pattern);
    foreach ($files as $file) {
        if (is_file($file)) {
            unlink($file);
        }
    }
}

// Allowed filenames
$allowedFilenames = ['ca.key', 'ca.crt', 'server.key', 'server.crt', 'client.crt', 'client.key'];

if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    if (isset($_FILES['cert_file'])) {
        $uploadDirectory = '/etc/ssl/certs/';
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
} else {
    echo json_encode(["message" => "Invalid request method."]);
}
?>

