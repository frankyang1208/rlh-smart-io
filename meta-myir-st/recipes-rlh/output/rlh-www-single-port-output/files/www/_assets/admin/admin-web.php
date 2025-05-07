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

// get current values for page
$sql = "SELECT * FROM web FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$pre_enable_http = $row['http'];
$pre_http_port = $row['http_port'];
$pre_enable_https = $row['https'];
$pre_https_port = $row['https_port'];
$pre_webserver_name = $row['webserver_name'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit']) ) { // the form was actually submitted

    if ( isset($_POST['enable_http']))
        $http_enable = 1;
    else    
        $http_enable = 0;

    if ( isset($_POST['enable_https']))
        $https_enable = 1;
    else    
        $https_enable = 0;
    
    $http_port = $_POST['http_port'];
    $https_port = $_POST['https_port'];
   
    $x = 0;
    $server_name = trim($_POST['webname']);
 

    if ($pre_enable_http ==  $http_enable && $pre_http_port == $http_port && $pre_enable_https == $https_enable && $pre_https_port == $https_port && $pre_webserver_name == $server_name) 
    { 
        $_SESSION['error_message_web'] = 'No changes were made because the submitted data is the same as the existing configuration'; // *** clear the error message because it was successful    
    }
    else {
        
        if (filter_var($server_name, FILTER_VALIDATE_DOMAIN, FILTER_FLAG_HOSTNAME) !== false && preg_match('/\.[a-z]{2,}$/i', $server_name))
        {
            //;
        } else {
            $x = 1;
        } 
        
        if (( $http_enable==1 && $http_port == '') || ( $https_enable==1 && $https_port == ''))
            $x = 1;
        
        if ($x == 0) {
            $sql  = "UPDATE web SET http = $http_enable, https = $https_enable, http_port = $http_port, https_port = $https_port, webserver_name = '$server_name';"; 
            
            if ( mysqli_query($con, $sql) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        
            $sql  = "UPDATE updated SET web = 1;";  
            
            $sql2 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Web page');";
            mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
 
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                $_SESSION['success_message_web'] = 'You successfully updated the web configuration.'; // *** success message
                $_SESSION['error_message_web'] = '';  
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
        else {
            $_SESSION['error_message_web'] = 'You failed to update the web configuration, please check it.'; // add an error message to the success message
            $_SESSION['success_message_web'] = ''; // *** success message
        }
    }
}

header('Location: ../../web.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>