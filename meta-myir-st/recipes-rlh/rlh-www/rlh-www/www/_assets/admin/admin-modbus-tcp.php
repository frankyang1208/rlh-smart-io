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
    
    // variables
    $modbus_tcp_enable = $_POST['modbus_tcp_enable']; // *** this is the first checkbox
    $modbus_tcp_port = $_POST['modbus_tcp_port']; // *** this is the first custom info field
    
    $modbus_f5_addr = $_POST['modbus_f5_addr'];   // Function 5 address
    //$modbus_f5_quantity = $_POST['modbus_f5_quantity']; // Function 5 quantity

    $modbus_f6_addr = $_POST['modbus_f6_addr'];   // Function 6 address
    //$modbus_f6_quantity = $_POST['modbus_f6_quantity']; // Function 6 quantity

    //$modbus_f15_addr = $_POST['modbus_f15_addr'];   // Function 15 address
    //$modbus_f15_quantity = $_POST['modbus_f15_quantity']; // Function 15 quantity

    //$modbus_f16_addr = $_POST['modbus_f16_addr'];   // Function 16 address
    //$modbus_f16_quantity = $_POST['modbus_f16_quantity']; // Function 16 quantity
    
    
    
    // checkbox is checked and first input field is set
    if ( isset($_POST['modbus_tcp_enable']) ) { // *** name of the checkbox
        $sql = "UPDATE modbus_conf SET modbus = 1, modbus_port = '$modbus_tcp_port'"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET modbus = 0"; // *** table, column to update
        $sql3 =  "UPDATE modbus_func_conf SET 
                  f5_addr = $modbus_f5_addr, 
                  f6_addr = $modbus_f6_addr"; 
        // a configuration change was logged
        $sql4 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Modbus TCP page')";          
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) && mysqli_query($con, $sql4)) {
            // nothing
            $_SESSION['success_message_modbus_tcp'] = 'You successfully updated the Modbus configuration.'; // *** success message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE modbus_conf SET modbus = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET modbus = 0"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
        }
    }
}

header('Location: ../../modbus-tcp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>
