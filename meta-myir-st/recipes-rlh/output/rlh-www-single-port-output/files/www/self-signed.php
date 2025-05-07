<?php require '_assets/includes/db-connection-include.php'; ?>

<?php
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
	// Execute the command and capture the output and return status
    $command0 = "sudo -n /usr/bin/openssl genpkey -algorithm RSA -out /etc/ssl/certs/ca.key";
    exec($command0, $output, $return_var0);
    
    $command1 = "sudo -n /usr/bin/openssl req -x509 -new -nodes -key /etc/ssl/certs/ca.key -out /etc/ssl/certs/ca.crt -days 3650 -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=Department/CN=ca.example.com\"";
    exec($command1, $output, $return_var1);
    
    $command2 = "sudo -n /usr/bin/openssl req -x509 -nodes -days 3650 -newkey rsa:2048 -keyout /etc/ssl/certs/server.key -out /etc/ssl/certs/server.crt -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=Department/CN=example.com\"";
    exec($command2, $output, $return_var2);
    
    $command3 = "sudo -n /usr/bin/openssl req -x509 -nodes -days 3650 -newkey rsa:2048 -keyout /etc/ssl/certs/client.key -out /etc/ssl/certs/client.crt -subj \"/C=US/ST=CA/L=Orange/O=RLH/OU=ClientDepartment/CN=client.example.com\"";
    exec($command3, $output, $return_var3);
    
    if ( isset($_POST['https_server']) ) {
        $command4 = "sudo /bin/cp -n /etc/ssl/certs/server.* /etc/ssl/certs/ca.* /etc/apache2/certs/";
        exec($command4, $output, $return_var4);  
        $http = 1;        
    }
    else {
        $return_var4  = 0; 
        $http = 0;         
    }
    
    if ( isset($_POST['input_tls_client']) ) {
        $command5 = "sudo /bin/cp -n /etc/ssl/certs/client.* /etc/ssl/certs/ca.* /etc/ssl/input/certs/";
        exec($command5, $output, $return_var5); 
        $input = 1;        
    }
    else {
        $return_var5  = 0;
        $input = 0;        
    }
    
    if ( isset($_POST['dnp_tls_server']) ) {
        $command6 = "sudo -n /bin/cp /etc/ssl/certs/server.* /etc/ssl/certs/ca.* /etc/ssl/dnp/certs/";
        exec($command6, $output, $return_var6); 
        $dnp = 1;        
    }
    else {
        $return_var6  = 0; 
        $dnp = 0;         
    }
    
    if ( isset($_POST['radius_auth_client']) ) {
        $command7 = "sudo /bin/cp -n /etc/ssl/certs/client.* /etc/ssl/certs/ca.* /etc/ssl/radius/certs/";
        exec($command7, $output, $return_var7);
        $radius = 1;         
    }
    else {
        $return_var7  = 0; 
        $radius = 0;        
    }
    
	//$return_var = 0;
	// Check the return status
    if ($return_var1 === 0 || $return_var1 === 0 || $return_var2 === 0 || $return_var3 === 0 || 
        $return_var4 === 0 || $return_var5 === 0 || $return_var6 === 0 || $return_var7 === 0 ) {
		echo json_encode(["message" => "Request to create self-signed certificate successfully! Please wait a while and check it."]);
    } else {
        echo json_encode(["message" => "Failed to generate a Self-signed certificate!"]);
	}
    
    $sql = "UPDATE certificate SET http = $http, input = $input, dnp = $dnp, radius = $radius;"; 
    if ( mysqli_query($con, $sql) ) {
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
} else {
    echo json_encode(["message" => "Invalid request method."]);
}
mysqli_close($con);
?>
