<?php
header('Content-Type: application/json');
if ($_SERVER['REQUEST_METHOD'] == 'POST') {
	$command = "sudo -n /usr/bin/openssl req -x509 -nodes -days 3650 -newkey rsa:2048 -keyout /var/www/upload/server.key -out /var/www/upload/server.crt -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=Department/CN=example.com\"";
	
	// Execute the command and capture the output and return status
    exec($command, $output, $return_var);
	//$return_var = 0;
	// Check the return status
    if ($return_var === 0) {
		echo json_encode(["message" => "Self-signed certificate was created successfully!"]);
    } else {
        echo json_encode(["message" => "Failed to generate a Self-signed certificate!"]);
	}
} else {
    echo json_encode(["message" => "Invalid request method."]);
}
?>
