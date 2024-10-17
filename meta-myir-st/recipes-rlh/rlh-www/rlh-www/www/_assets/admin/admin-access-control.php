<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}



// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    // first checkbox is checked
    $enable_local_8021x = $_POST['enable_local_8021x']; 
    
    if ($enable_local_8021x == 0) { //enable local enabled
        $sql  = "UPDATE updated SET auth = 0";
        $sql2 = "UPDATE updated SET wap = 1"; 
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    if ($enable_local_8021x == 1){
        $sql  = "UPDATE updated SET auth = 1";
        $sql2 = "UPDATE updated SET wap = 1"; 
        if ( mysqli_query($con, $sql)&& mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    $_SESSION['success_message'] = 'You successfully updated the access control configuration.'; // *** success message
    $_SESSION['error_message'] = ''; // *** clear the error message because it was successful

}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface access-control page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../access-control.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>