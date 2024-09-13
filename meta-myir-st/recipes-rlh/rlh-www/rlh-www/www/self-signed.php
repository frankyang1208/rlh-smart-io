<?php
header('Content-Type: application/json');
if ($_SERVER['REQUEST_METHOD'] == 'POST') {
	// Execute the command and capture the output and return status
    $command0 = "sudo -n /usr/bin/openssl genpkey -algorithm RSA -out /etc/ssl/certs/ca.key";
    exec($command0, $output, $return_var0);
    
    $command1 = "sudo -n /usr/bin/openssl req -x509 -new -nodes -key /etc/ssl/certs/ca.key -out /etc/ssl/certs/ca.crt -days 3650 -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=Department/CN=ca.example.com\"";
    exec($command1, $output, $return_var1);
    
    $command2 = "sudo -n /usr/bin/openssl req -x509 -nodes -days 3650 -newkey rsa:2048 -keyout /etc/ssl/certs/server.key -out /etc/ssl/certs/server.crt -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=Department/CN=example.com\"";
	
    exec($command2, $output, $return_var2);
    
    $command3 = "sudo -n /usr/bin/openssl req -x509 -nodes -days 3650 -newkey rsa:2048 -keyout /etc/ssl/certs/client.key -out /etc/ssl/certs/client.crt -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=ClientDepartment/CN=client.example.com\"";
    
    exec($command3, $output, $return_var3);
	//$return_var = 0;
	// Check the return status
    if ($return_var1 === 0 || $return_var1 === 0 || $return_var2 === 0 || $return_var3 === 0) {
		echo json_encode(["message" => "Self-signed certificate was created successfully!"]);
    } else {
        echo json_encode(["message" => "Failed to generate a Self-signed certificate!"]);
	}
} else {
    echo json_encode(["message" => "Invalid request method."]);
}
?>
