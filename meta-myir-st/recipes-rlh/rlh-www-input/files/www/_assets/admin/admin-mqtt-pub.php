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

if (isset($_POST['submit'])) { 
    // variables
    if ( isset($_POST['mqtt_pub_enable']) ) { 
        $mqtt_pub_port = isset($_POST['mqtt_pub_port']) && $_POST['mqtt_pub_port'] !== "" ? $_POST['mqtt_pub_port'] : 1883; // Default MQTT port
        
        $login_username = isset($_POST['login_username']) && $_POST['login_username'] !== "" ? addcslashes($_POST['login_username'], "'") : ""; // Default empty string

        $login_password = isset($_POST['login_password']) && $_POST['login_password'] !== "" ? addcslashes($_POST['login_password'], "'") : ""; // Default empty string

        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? 1 : 0;
        
        $qos_level = $_POST['qos_level'];
        $mqtt_topic = isset($_POST['mqtt_topic']) && $_POST['mqtt_topic'] !== "" ? addcslashes($_POST['mqtt_topic'], "'") : ""; // Default empty topic
        $message_format = $_POST['message_format'];    
    
        $sql = "UPDATE mqtt_pub_conf SET 
                    enable = 1, 
                    port = $mqtt_pub_port, 
                    username = '$login_username', 
                    password = '$login_password',
                    tls = $mqtt_tls_enable, 
                    qos = $qos_level, 
                    topic = '$mqtt_topic',
                    message_type = $message_format 
                    "; 
      $sql2 = "UPDATE updated SET mqtt_pub = 1"; // *** table, column to update
      if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
          // nothing
      }
      else {
          echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
      }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE mqtt_pub_conf SET enable = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET mqtt_pub = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
    
    $_SESSION['success_message'] = 'You successfully updated the MQTT Publisher configuration.'; // *** success message
    $_SESSION['error_message'] = ''; // *** clear the error message because it was successful
}
echo $mqtt_pub_port;


// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Publisher page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

header('Location: ../../mqtt-pub.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>