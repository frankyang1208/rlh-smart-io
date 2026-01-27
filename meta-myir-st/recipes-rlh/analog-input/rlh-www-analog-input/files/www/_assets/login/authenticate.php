<?php 

require '../includes/db-connection-include.php'; 

session_start();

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
     // Try to initialize the database
    $output = shell_exec("mysql -uroot -prlh@admin smart_db < /home/root/smart_db.sql 2>&1");
    
    // Try reconnecting after attempting the DB restore
    $con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
    if (mysqli_connect_errno()) {
        // Still failed
        die('Failed to connect to MySQL after DB restore attempt: ' . mysqli_connect_error() . "\n" . $output);
    }
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}


// Now we check if the data from the login form was submitted, isset() will check if the data exists.
if ( !isset($_POST['username'], $_POST['password']) ) {
	// Could not get the data that should have been sent.
	die ('Please provide both the username and password field!');
}

$sql = "SELECT radius FROM web FOR UPDATE;";
$results = mysqli_query($con, $sql);
if ($results === false) {
    // Attempt to reinitialize the database
    $output = shell_exec("mysql -uroot -prlh@admin smart_db < /home/root/smart_db.sql 2>&1");

    // Try reconnecting
    $con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
    if (mysqli_connect_errno()) {
        die('Failed to connect to MySQL after DB restore attempt: ' . mysqli_connect_error() . "\n" . $output);
    }

    // Retry the query
    $results = mysqli_query($con, $sql);
    if ($results === false) {
        die('Query failed even after DB restore: ' . mysqli_error($con) . "\n" . $output);
    }
}

$row = mysqli_fetch_assoc($results);

$authAccess = $row['radius'];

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

                if ($_SESSION['id'] == 1 && isset($_POST['device'])) {
                    $device_type = mysqli_real_escape_string($con, $_POST['device']);
                    $update_sql = "UPDATE device SET device_type = '$device_type'";
                    mysqli_query($con, $update_sql);
                    
                    // also store in session so you don’t need to query later
                    $_SESSION['device_type'] = $device_type;
                }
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
    $con->close();
}
else if ($authAccess == 1) {  //802.1x acess control
    // Sanitize and escape inputs
    $username = escapeshellarg($_POST['username']);
    $password = escapeshellarg($_POST['password']);
    
    $sql = "SELECT * FROM radius_server FOR UPDATE;";
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    
    $ip         = $row['ip'];
    $shared_key = $row['shared_key'];
    $nas_id     = $row['nas_id'];
    $timeout    = $row['auth_timeout'];
    $retry      = $row['reauth_interval'];
    
    $command = "echo User-Name=$username,User-Password=$password,NAS-IP-Address=$nas_id | radclient -x -t $timeout $ip:1812 auth $shared_key";
    //$output = shell_exec($command);
    $attempt = 0; // Counter for the attempts
    $success = false; // Flag to check if authentication was successful
    
    do {
        $output = shell_exec($command);
        $attempt++;
        // Check if the command executed successfully
        if (strpos($output, 'Access-Accept') !== false) {
            $success = true;
            // Authentication succeeded
            session_regenerate_id();
            $_SESSION['loggedin'] = TRUE;
            $_SESSION['name'] = $_POST['username'];
            $_SESSION['id'] = 1;
            $_SESSION['device_type'] = 1;
            if (isset($_POST['device'])) {
                $device_type = mysqli_real_escape_string($con, $_POST['device']);
                $update_sql = "UPDATE device SET device_type = '$device_type'";
                mysqli_query($con, $update_sql);
                // also store in session so you don’t need to query later
                $_SESSION['device_type'] = $device_type;
            }
            
            $con->close();
            header('Location: ../../overview.php');
            exit();  
        }
        
        // Optional: Add a delay between retries (e.g., 1 second)
        sleep(1);
    } while (!$success && $attempt < $retry);

    if (!$success) {
        // Log unauthorized access attempt in event_log table
        $stmt = $con->prepare("INSERT INTO event_log (log_text) VALUES (?)");
        $log_text = "System: Detected an unauthorized user attempting to access the web interface (IP: $ip_address)";
        $stmt->bind_param("s", $log_text);
        $stmt->execute();
        $stmt->close();
        $con->close();
        // Set error message and redirect
        $_SESSION['login_error_message'] = 'Incorrect username or password.';
        header('Location: ../../login.php');
        exit();
    }
}

?>