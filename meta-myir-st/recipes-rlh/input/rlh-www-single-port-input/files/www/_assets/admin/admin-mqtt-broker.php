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
    if ( isset($_POST['mqtt_broker_enable']) ) { 
        $mqtt_broker_port = isset($_POST['mqtt_broker_port']) && $_POST['mqtt_broker_port'] !== "" ? $_POST['mqtt_broker_port'] : 1883; // Default MQTT port
        $mqtt_max_connections = isset($_POST['mqtt_max_connections']) && $_POST['mqtt_max_connections'] !== "" ? $_POST['mqtt_max_connections'] : 100; // Default mqtt_max_connections

        $login = isset($_POST['mqtt_login']) ? 1 : 0;
        $login_username = empty($_POST['login_username']) ? NULL : $_POST['login_username']; 
        $login_password = empty($_POST['login_password']) ? NULL : $_POST['login_password'];
        $mqtt_tls_enable = isset($_POST['mqtt_tls_enable']) ? 1 : 0;
        
        $sql = "UPDATE mqtt_broker SET 
                    enable_broker = 1, 
                    port = $mqtt_broker_port,
                    max_connections = $mqtt_max_connections,                    
                    allow_anonymous = $login,
                    username = " . (is_null($login_username) ? 'NULL' : "'$login_username'") . ", 
                    password = " . (is_null($login_password) ? 'NULL' : "'$login_password'") . ",
                    enable_mqtt_tls = $mqtt_tls_enable 
                    "; 
      $sql2 = "UPDATE updated SET mqtt_broker = 1"; // *** table, column to update
      if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
          // nothing
      }
      else {
          echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
      }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE mqtt_broker SET enable_broker = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET mqtt_broker = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
    
    $_SESSION['success_message'] = 'You successfully updated the MQTT Broker configuration.'; // *** success message
    $_SESSION['error_message'] = ''; // *** clear the error message because it was successful
}

mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface MQTT Broker page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}

header('Location: ../../mqtt-broker.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>