<?php 
    
    require '_assets/includes/db-connection-include.php'; 
    
    session_start();
    
    // Try and connect using the info above.
    $con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
    if (mysqli_connect_errno()) {
    	// If there is an error with the connection, stop the script and display the error.
    	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
    }
    
    // get current values for page
    $sql = "SELECT * FROM web FOR UPDATE;";
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    
    $auto_logout = $row['autoout'];
    
    if ($auto_logout == 1) {
        // Set the inactivity time limit (in seconds)
        $timeout_duration = 600; // 10 minutes
        
        // Check if "last_activity" is set
        if (isset($_SESSION['last_activity'])) {
            // Calculate the session's "time alive"
            if (time() - $_SESSION['last_activity'] > $timeout_duration) {
                // If inactive for too long, destroy the session
                session_unset();
                session_destroy();
                header("Location: logout.php"); // Redirect to logout page or login page
                exit();
            }
        }
        // Update the "last_activity" timestamp
        $_SESSION['last_activity'] = time();
    }
    
    $con->close(); 
?>
