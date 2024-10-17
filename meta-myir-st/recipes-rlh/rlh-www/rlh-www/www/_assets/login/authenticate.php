<?php require '../includes/db-connection-include.php'; ?>

<?php
session_start();

// Authenticate user with RADIUS using command-line
function authenticate_user($username, $password, $nas_id, $auth_timeout, $re_auth_interval, $config_file) {
    // Update the RADIUS config file to include the NAS identifier
    $config_content = file_get_contents($config_file);
    $config_content = preg_replace('/nas-identifier .*/', "nas-identifier $nas_id", $config_content);
    file_put_contents($config_file, $config_content);

    // Construct the command to call radiusclient with the config file
    // `radiusclient` command format: radiusclient -f /path/to/config_file username password
    $command = "radiusclient -f $config_file $username $password";
    $output = shell_exec($cmd);
    
    // Check if the command executed successfully
    if (strpos($output, 'Access-Accept') !== false) {
        // Authentication succeeded
        return true;  // Authentication successful
    } else {
        return false;  // Authentication successful
    }
}

// get user IP for event log
//whether ip is from share internet
if (!empty($_SERVER['HTTP_CLIENT_IP']))   
{
    $ip_address = $_SERVER['HTTP_CLIENT_IP'];
}
//whether ip is from proxy
elseif (!empty($_SERVER['HTTP_X_FORWARDED_FOR']))
{
    $ip_address = $_SERVER['HTTP_X_FORWARDED_FOR'];
}
//whether ip is from remote address
else
{
    $ip_address = $_SERVER['REMOTE_ADDR'];
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}


// Now we check if the data from the login form was submitted, isset() will check if the data exists.
if ( !isset($_POST['username'], $_POST['password']) ) {
	// Could not get the data that should have been sent.
	die ('Please provide both the username and password field!');
}

$sql = "SELECT * FROM access_control FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$authAccess = $row['auth_access'];

if ($authAccess == 0) {
    // Prepare our SQL, preparing the SQL statement will prevent SQL injection.
    if ($stmt_local = $con->prepare('SELECT id, enable, password FROM accounts WHERE username = ?')) {
    	// Bind parameters (s = string, i = int, b = blob, etc), in our case the username is a string so we use "s"
    	$stmt_local->bind_param('s', $_POST['username']);
    	$stmt_local->execute();
    	// Store the result so we can check if the account exists in the database.
    	$stmt_local->store_result();
        
        if ($stmt_local->num_rows > 0) {  // Found at least one username matched
            $stmt_local->bind_result($id, $enable, $password);
            $stmt_local->fetch();
            // Account exists, now we verify if it is enabled or disabled.
            // Note: remember to use password_hash in your registration file to store the hashed passwords.
            if ( $enable == 0 ) { // thus, disabled
                die('disabled');
                $_SESSION['login_error_message'] = 'This account has been disabled by the Admin.';
                header('Location: ../../login.php');
                exit();
            }
            // Account exists and is not disabled, now we verify the password.
            // Note: remember to use password_hash in your registration file to store the hashed passwords.
            if (password_verify($_POST['password'], $password)) {
            // if ($_POST['password'] === $password) { // subsitute this line for the above if no password encryption is used
                // Verification success! User has loggedin!
                // Create sessions so we know the user is logged in, they basically act like cookies but remember the data on the server.
                
                session_regenerate_id();
                $_SESSION['loggedin'] = TRUE;
                $_SESSION['name'] = $_POST['username'];
                $_SESSION['id'] = $id;
                // reset failure table
                $stmt2_local = $con->prepare('UPDATE login_failures SET failure_number = 0, failure_time = now() WHERE id = 1');
                $stmt2_local->execute();
                // log successful login
                $sql = "INSERT INTO event_log (log_text) VALUES ('System: User web interface login (IP: $ip_address)')";
    	        if (mysqli_query($con, $sql)) {
    	            // nothing
    	        }
    	        else {
    	            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    	        }
                // close connection and redirect
                $con->close();
                header('Location: ../../overview.php');
                exit();
            } else  { // wrong password
                $dt = new DateTime();
                $failure_time = $dt->format('Y-m-d H:i:s');
                $stmt3_local = $con->prepare('UPDATE login_failures SET failure_number = failure_number + 1, failure_time = ? WHERE id = 1');
                $stmt3_local->bind_param('s', $failure_time);
                $stmt3_local->execute();
                // log failure
                $sql = "INSERT INTO event_log (log_text) VALUES ('System: Detected an unauthorized user attempting to access the web interface (IP: $ip_address)')";
    		    if (mysqli_query($con, $sql)) {
    		        // nothing
    		    }
    		    else {
    		        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    		    }
                // message and redirect
                $_SESSION['login_error_message'] = 'Incorrect username or password.';
                header('Location: ../../login.php');
                exit();
            }
        } else { // wrong username
            $dt = new DateTime();
            $failure_time = $dt->format('Y-m-d H:i:s');
            $stmt4_local = $con->prepare('UPDATE login_failures SET failure_number = failure_number + 1, failure_time = ? WHERE id = 1');
            $stmt4_local->bind_param('s', $failure_time);
            $stmt4_local->execute();
            // log failure
            $sql = "INSERT INTO event_log (log_text) VALUES ('System: Detected an unauthorized user attempting to access the web interface (IP: $ip_address)')";
    	    if (mysqli_query($con, $sql)) {
    	        // nothing
    	    }
    	    else {
    	        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    	    }
            // message and redirect
            $_SESSION['login_error_message'] = 'Incorrect username or password.';
            header('Location: ../../login.php');
            exit();
        }
        $stmt_local->close();
    } 
}

if ($authAccess == 1) {  //802.1x acess control
    // Assuming $con is your valid MySQLi connection
    $sql = "SELECT ip, port, shared_key, nas_id, auth_timeout, reauth_interval FROM radius_server;";
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    
    // put sql info in variables
    $ip              = $row['ip'];
    $port            = $row['port'];
    $sharedKey       = $row['shared_key'];
    $nas_id          = $row['nas_id'];
    $auth_timeout    = $row['auth_timeout'];
    $re_auth_interval = $row['reauth_interval'];
    
    $config_file = '/etc/radiusclient/radiusclient.conf'; // Path to your RADIUS config file
    if (authenticate_user($_POST['username'], $_POST['password'], $nas_id, $auth_timeout, $re_auth_interval, $config_file)) {
    //if (radius_authenticate($_POST['username'], $_POST['password'])) {
        echo "Authentication successful!";
        //echo "Authenticated successfully!";
        session_regenerate_id();
        $_SESSION['loggedin'] = TRUE;
        $_SESSION['name'] = $_POST['username'];
        $_SESSION['id'] = 1;
        header('Location: ../../overview.php');
        exit();  
    } else {
        echo "Authentication failed!";
        //echo "Authentication failed: " . $response['message'];
        // log failure
        $sql = "INSERT INTO event_log (log_text) VALUES ('System: Detected an unauthorized user attempting to access the web interface (IP: $ip_address)')";
        if (mysqli_query($con, $sql)) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
        // message and redirect
        $_SESSION['login_error_message'] = 'Incorrect username or password.';
        header('Location: ../../login.php');
        exit(); 
    }
}
$con->close();
?>