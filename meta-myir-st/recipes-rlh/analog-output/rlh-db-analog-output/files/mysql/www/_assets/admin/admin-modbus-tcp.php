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
    
    $modbus_f1_addr = $_POST['modbus_f1_addr'];   // Function 1 address
    $modbus_f1_quantity = $_POST['modbus_f1_quantity']; // Function 1 quantity

    $modbus_f2_addr = $_POST['modbus_f2_addr'];   // Function 2 address
    $modbus_f2_quantity = $_POST['modbus_f2_quantity']; // Function 2 quantity

    $modbus_f3_addr = $_POST['modbus_f3_addr'];   // Function 3 address
    $modbus_f3_quantity = $_POST['modbus_f3_quantity']; // Function 3 quantity

    $modbus_f4_addr = $_POST['modbus_f4_addr'];   // Function 4 address
    $modbus_f4_quantity = $_POST['modbus_f4_quantity']; // Function 4 quantity
    
    
    
    // checkbox is checked and first input field is set
    if ( isset($_POST['modbus_tcp_enable']) ) { // *** name of the checkbox
        $sql = "UPDATE modbus_conf SET modbus = 1, modbus_port = '$modbus_tcp_port'"; // *** table, column to update (the check box is checked)
        $sql2 = "UPDATE updated SET modbus = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    // checkbox is not checked
    else {
        $sql = "UPDATE modbus_conf SET modbus = 0"; // // *** table, column to update (the check box is not checked)
        $sql2 = "UPDATE updated SET modbus = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    
    $sql =  "UPDATE modbus_func_conf SET f1_addr = '$modbus_f1_addr', f1_quantity = '$modbus_f1_quantity', f3_addr = '$modbus_f3_addr', f3_quantity = '$modbus_f3_quantity', f4_addr = '$modbus_f4_addr', f4_quantity = '$modbus_f4_quantity', f2_addr = '$modbus_f2_addr', f2_quantity = '$modbus_f2_quantity'"; 
    
	if (mysqli_query($con, $sql)) {	
        // nothing
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }

}

// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Modbus TCP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../modbus-tcp.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>
