<?php require '_assets/includes/db-connection-include.php'; ?>

<?php
header('Content-Type: application/json');

function deleteCertFiles($directory, $pattern) {
    $files = glob($directory . $pattern);
    foreach ($files as $file) {
        if (is_file($file)) {
            unlink($file);
		}
    }
}

if ($_SERVER['REQUEST_METHOD'] == 'POST') {
    if (isset($_FILES['csv_file']) && $_FILES['csv_file']['error'] == UPLOAD_ERR_OK) {
        $uploadDirectory = 'upload/';
        $uploadedFile = $uploadDirectory . basename($_FILES['csv_file']['name']);
        $pattern = '*.csv';
		
		$filename = $_FILES['csv_file']['name'];
		$temp = explode(".", $filename);
		$filename_size = $_FILES['csv_file']['size']/1024;
		$name = $temp[0];
		$extension = end($temp);
		$uploadOk = 1;
		if (strcmp($name, 'smart_db') == 0 && strcmp($extension, 'csv') == 0 && $filename_size < 35) {
			$uploadOk = 1;
		}
		else {
		    $uploadOk = 0;	
		}
		
		if ($uploadOk == 1) {
            // Ensure the upload directory exists
            if (!is_dir($uploadDirectory)) {
                mkdir($uploadDirectory, 0755, true);
            }
		    
		    // Delete existing .key files
            deleteCertFiles($uploadDirectory, $pattern);
            
            // Move the uploaded file to the specified directory
            if (move_uploaded_file($_FILES['csv_file']['tmp_name'], $uploadedFile)) {
                echo json_encode(["message" => "File successfully uploaded!"]);
            } else {
                echo json_encode(["message" => "Failed to move the uploaded file."]);
            }
		}
		else {
		    echo json_encode(["message" => "File uploaded failed!"]);	
		}
    } else {
        echo json_encode(["message" => "No file uploaded or there was an error uploading the file."]);
    }
} else {
    echo json_encode(["message" => "Invalid request method."]);
}
?>
