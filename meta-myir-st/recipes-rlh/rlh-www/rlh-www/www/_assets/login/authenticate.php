<?php require '../includes/db-connection-include.php'; ?>

<?php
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
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}



// Now we check if the data from the login form was submitted, isset() will check if the data exists.
if ( !isset($_POST['username'], $_POST['password']) ) {
	// Could not get the data that should have been sent.
	die ('Please provide both the username and password field!');
}



// Prepare our SQL, preparing the SQL statement will prevent SQL injection.
if ($stmt = $con->prepare('SELECT id, enable, password FROM accounts WHERE username = ?')) {
	// Bind parameters (s = string, i = int, b = blob, etc), in our case the username is a string so we use "s"
	$stmt->bind_param('s', $_POST['username']);
	$stmt->execute();
	// Store the result so we can check if the account exists in the database.
	$stmt->store_result();
    
    
    
    if ($stmt->num_rows > 0) {
        $stmt->bind_result($id, $enable, $password);
        $stmt->fetch();
        // Account exists, now we verify if it is enabled or disabled.
        // Note: remember to use password_hash in your registration file to store the hashed passwords.
        if ( $enable == 0 ) { // thus, disabled
            // die('disabled');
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
            $stmt2 = $con->prepare('UPDATE login_failures SET failure_number = 0, failure_time = now() WHERE id = 1');
            $stmt2->execute();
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
        } else { // wrong password
            $dt = new DateTime();
            $failure_time = $dt->format('Y-m-d H:i:s');
            $stmt3 = $con->prepare('UPDATE login_failures SET failure_number = failure_number + 1, failure_time = ? WHERE id = 1');
            $stmt3->bind_param('s', $failure_time);
            $stmt3->execute();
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
        $stmt4 = $con->prepare('UPDATE login_failures SET failure_number = failure_number + 1, failure_time = ? WHERE id = 1');
        $stmt4->bind_param('s', $failure_time);
        $stmt4->execute();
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
    $stmt->close();
    
    
    
}

$con->close();
?>