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
$sql = "SELECT * FROM output WHERE id = 1 ;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

$status_pre = $row['status'];
$selected_input = $row['selected_input'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) { // *** name of input or input group
    
    // variables
    $relay_name = addcslashes($_POST['relay_name'], "'"); // *** this is the custom value input
    $relay_description = addcslashes($_POST['relay_description'], "'"); // *** this is the custom value input
    $control_radio = $_POST['control_radio']; // *** this is the radio
    
    if (isset($_POST['selected_input']))
        $selected_input = $_POST['selected_input']; 
    
    if ($control_radio != 1 ) {
    	$result = exec('echo 0 > /sys/class/gpio/PD15/value');
        $result = exec('echo 0 > /sys/class/gpio/PI7/value');
        $status_log = 'off';
        $status = 0;
    }
    else if ($control_radio == 1 ) {
    	$result = exec('echo 1 > /sys/class/gpio/PD15/value');
        $result = exec('echo 1 > /sys/class/gpio/PI7/value');
        $status_log = 'on';
        $status = 1;
    }
    
    if ( isset($_POST['relay_email']) )
       $relay_email = 1;
    else  
       $relay_email = 0; 

    if ( isset($_POST['relay_trap']) )
       $relay_trap = 1;
    else  
       $relay_trap = 0;

    if ( isset($_POST['relay_retain']) )
       $relay_retain = 1;
    else  
       $relay_retain = 0;  

    $sql = "UPDATE output SET 
            email = $relay_email,
            trap =  $relay_trap,
            retain = $relay_retain,            
            name = '$relay_name', 
            note = '$relay_description', 
            control = $control_radio, 
            status = $status,
            selected_input = $selected_input
            WHERE id = 1"; // *** table, column to update
    
    
    if ($status_pre != $status) {
        $sql2 = "UPDATE updated SET 
                       status = 1, 
                       dnpstatus=1, 
                       output=1;"; // *** table, column to update
    }
    else {
        $sql2 = "UPDATE updated SET output=1;"; // *** table, column to update
    }        
        
    
    $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Relay 2 configuration page')";
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3)) {
           $_SESSION['success_message_relay'] = 'You successfully updated Relay 2.'; // *** success message
           $_SESSION['error_message_relay'] = ''; // *** clear the error message because it was successful
    }
    else {
           echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
    }
   	
    mysqli_close($con);
    header('Location: ../../output-2.php'); // *** redirect back to page and show success message
    exit();
}

mysqli_close($con);
?>