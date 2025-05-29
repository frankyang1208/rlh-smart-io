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
    if (isset($_POST['modbus_tcp_enable'])) {
        $default_used = 0; // Flag to track if defaults were used
        if (!empty($_POST['modbus_tcp_port'])) {
            $modbus_tcp_port = intval($_POST['modbus_tcp_port']);
        } else {
            $modbus_tcp_port = 502;
            $default_used = 1;
        }
        if (!empty($_POST['modbus_f1_addr'])) {
            $modbus_f1_addr = intval($_POST['modbus_f1_addr']);
        } else {
            $modbus_f1_addr = 100;
            $default_used = 1;
        }
        if (!empty($_POST['modbus_f2_addr'])) {
            $modbus_f2_addr = intval($_POST['modbus_f2_addr']);
        } else {
            $modbus_f2_addr = 200;
            $default_used = 1;
        }
        if (!empty($_POST['modbus_f3_addr'])) {
            $modbus_f3_addr = intval($_POST['modbus_f3_addr']);
        } else {
            $modbus_f3_addr = 300;
            $default_used = 1;
        }
        if (!empty($_POST['modbus_f4_addr'])) {
            $modbus_f4_addr = intval($_POST['modbus_f4_addr']);
        } else {
            $modbus_f4_addr = 400;
            $default_used = 1;
        }
        $sql =  "UPDATE modbus_func_conf SET 
                  f1_addr = $modbus_f1_addr, 
                  f2_addr = $modbus_f2_addr,
                  f3_addr = $modbus_f3_addr, 
                  f4_addr = $modbus_f4_addr"; 
        $sql2 = "UPDATE modbus_conf SET modbus = 1,modbus_port = $modbus_tcp_port";
        $sql3 = "UPDATE updated SET modbus = 1";
        
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {
            if ($default_used == 1) {
                $default_fields = [];
            
                if (empty($_POST['modbus_tcp_port'])) {
                    $default_fields[] = "Modbus Port (default: 502)";
                }
                if (empty($_POST['modbus_f1_addr'])) {
                    $default_fields[] = "Coils Address (default: 100)";
                }
                if (empty($_POST['modbus_f2_addr'])) {
                    $default_fields[] = "Discrete Address (default: 200)";
                }
                if (empty($_POST['modbus_f3_addr'])) {
                    $default_fields[] = "Holding Registers Address (default: 300)";
                }
                if (empty($_POST['modbus_f4_addr'])) {
                    $default_fields[] = "Input Registers Address (default: 400)";
                }
            
                $default_message = "You successfully updated the Modbus configuration. The following fields were set to default: " . implode(", ", $default_fields) . ".";
            
                $_SESSION['success_message_modbus'] = $default_message; // *** success message with default fields info
                $_SESSION['error_message_modbus'] = ''; // *** clear the error message because it was successful
            } else {
                $_SESSION['success_message_modbus'] = 'You successfully updated the Modbus configuration.';
                $_SESSION['error_message_modbus'] = '';
            }
        } else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    } 
    else {
        $sql = "UPDATE modbus_conf SET modbus = 0";
        $sql2 = "UPDATE updated SET modbus = 1";
        if (mysqli_query($con, $sql) && mysqli_query($con, $sql2)) {
            $_SESSION['success_message_modbus'] = 'You successfully updated the Modbus configuration.';
            $_SESSION['error_message_modbus'] = ''; 
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);    
        }
    }        
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
 
// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Modbus TCP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
}
mysqli_close($con);
header('Location: ../../modbus-tcp.php'); // *** redirect back to page and show success message

?>
