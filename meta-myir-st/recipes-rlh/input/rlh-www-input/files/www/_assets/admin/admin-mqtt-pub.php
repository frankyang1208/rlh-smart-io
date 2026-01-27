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
        $broker = empty($_POST['broker_address']) ? NULL : $_POST['broker_address']; 
        $client = empty($_POST['client_id']) ? NULL : $_POST['client_id'];
        $login = isset($_POST['mqtt_login']) ? 1 : 0;
        $mqtt_pub_port = isset($_POST['mqtt_pub_port']) && $_POST['mqtt_pub_port'] !== "" ? $_POST['mqtt_pub_port'] : 1883; // Default MQTT port
        $login_username = empty($_POST['login_username']) ? NULL : $_POST['login_username']; 
        $login_password = empty($_POST['login_password']) ? NULL : $_POST['login_password'];
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? 1 : 0;
        
        $qos_level = $_POST['qos_level'];
        $mqtt_topic = empty($_POST['mqtt_topic']) ? NULL : $_POST['mqtt_topic'];

        $message_format = $_POST['message_format'];    
    
        $sql = "UPDATE mqtt_pub_conf SET 
                    enable = 1, 
                    broker = " . (is_null($broker) ? 'NULL' : "'$broker'") . ",
                    port = $mqtt_pub_port, 
                    client_id = " . (is_null($client) ? 'NULL' : "'$client'") . ",
                    login = $login,
                    username = " . (is_null($login_username) ? 'NULL' : "'$login_username'") . ", 
                    password = " . (is_null($login_password) ? 'NULL' : "'$login_password'") . ",
                    tls = $mqtt_tls_enable, 
                    qos = $qos_level, 
                    topic = " . (is_null($mqtt_topic) ? 'NULL' : "'$mqtt_topic'") . ",
                    msg = $message_format 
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
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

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