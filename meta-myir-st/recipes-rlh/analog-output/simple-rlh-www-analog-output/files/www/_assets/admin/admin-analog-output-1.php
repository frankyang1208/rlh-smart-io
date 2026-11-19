<?php 
require '../includes/db-connection-include.php'; 

// start session
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) { 

    // Basic fields
    $name = addcslashes($_POST['name'], "'");
    $description = addcslashes($_POST['description'], "'");
    $source = $_POST['source_radio'];
    $email = isset($_POST['email']) ? 1 : 0;
    $trap = isset($_POST['trap']) ? 1 : 0;
    $retain = isset($_POST['retain']) ? 1 : 0;
    $calibration = isset($_POST['calibration']) ? 1 : 0;
    $cali_set = isset($_POST['cali_set']) ? 1 : 0;

    // Start dynamic SQL building
    $fields = "name = ?, note = ?, source = ?, email = ?, trap = ?, retain = ?, calibration = ?, cali_set = ?";
    $types = "ssiiiiii";
    $params = [$name, $description, $source, $email, $trap, $retain, $calibration, $cali_set];

    // Conditionally include these fields if submitted
    if (isset($_POST['threshold_low']) && $_POST['threshold_low'] !== '') {
        $fields .= ", threshold_low = ?";
        $types .= "d";
        $params[] = floatval($_POST['threshold_low']);
    }

    if (isset($_POST['threshold_high']) && $_POST['threshold_high'] !== '') {
        $fields .= ", threshold_high = ?";
        $types .= "d";
        $params[] = floatval($_POST['threshold_high']);
    }

    if (isset($_POST['threshold_start']) && $_POST['threshold_start'] !== '') {
        $fields .= ", threshold_start = ?";
        $types .= "s";
        $params[] = $_POST['threshold_start'];
    }

    if (isset($_POST['threshold_end']) && $_POST['threshold_end'] !== '') {
        $fields .= ", threshold_end = ?";
        $types .= "s";
        $params[] = $_POST['threshold_end'];
    }

    if (isset($_POST['map_input']) && $_POST['map_input'] !== '') {
        $fields .= ", map_input = ?";
        $types .= "i";
        $params[] = intval($_POST['map_input']);
    }

    if (isset($_POST['constant_output']) && $_POST['constant_output'] !== '') {
        $fields .= ", constant_output = ?";
        $types .= "d";
        $params[] = floatval($_POST['constant_output']);
    }

    if (isset($_POST['offset_check'])) {
        $fields .= ", offset_check = ?, offset_adj = ?";
        $types .= "id";
        $params[] = 1;
        $params[] = isset($_POST['adjust_offset']) ? floatval($_POST['adjust_offset']) : 0;
    } else {
        $fields .= ", offset_check = ?, offset_adj = ?";
        $types  .= "id";
        $params[] = 0;
        $params[] = 0.0;
    }

    if (isset($_POST['gain_check'])) {
        $fields .= ", gain_check = ?, gain_adj = ?";
        $types .= "id";
        $params[] = 1;
        $params[] = isset($_POST['adjust_gain']) ? floatval($_POST['adjust_gain']) : 1;
    } else {
        $fields .= ", gain_check = ?, gain_adj = ?";
        $types  .= "id";
        $params[] = 0;
        $params[] = 1.0;
    }

    // Finalize SQL
    $sql = "UPDATE analog_output SET $fields WHERE id = 1";

    // Execute analog_output update
    $analog_update_success = false;
    if ($stmt = mysqli_prepare($con, $sql)) {
        mysqli_stmt_bind_param($stmt, $types, ...$params);
        $analog_update_success = mysqli_stmt_execute($stmt);
        mysqli_stmt_close($stmt);
    }
    
    if ( isset($_POST['trap_receiver']) ) {
       $snmp_version_select = $_POST['snmp_version_select'];
       $source_ip    = addcslashes($_POST['source_ip'], "'");
	   $generic_trap_t    = $_POST['trap_type_select'];
       
       $trap_oid          = $_POST['trap_oid'];
       if ($snmp_version_select == 0) {//snmpv1
           $agent_address     = $_POST['agent_address'];
           $specific          = $_POST['specific'];
           $enterprise_oid    = $_POST['enterprise_oid_v1'];
           $sql3 = "UPDATE trap_analog_output SET
                     enable            = 1,
                     version           = 0,
                     source_ip         = '$source_ip',
                     enterprise_oid    = '$enterprise_oid',
                     agent_address     = '$agent_address',            
                     generic_trap_t    = $generic_trap_t,
                     specific_trap_num = '$specific',                     
                     trap_oid          = '$trap_oid'                      
                     WHERE id = 1"; 
       }
       else  {//snmpv2c/snmpv3
           $enterprise_oid    = $_POST['enterprise_oid_v2'];
           $sql3 = "UPDATE trap_analog_output SET
                     enable            = 1,
                     version           = $snmp_version_select,
                     source_ip         = '$source_ip',
					 generic_trap_t    = $generic_trap_t,
                     enterprise_oid    = '$enterprise_oid',
                     trap_oid          = '$trap_oid'            
                     WHERE id = 1"; 
       }
    }
    else  {
       $sql3 = "UPDATE trap_analog_output SET enable = 0 WHERE id = 1"; // *** table, column to update
    } 
    
    // Execute trap_analog_output update
    $trap_update_success = mysqli_query($con, $sql3);
    
    // Set session messages only if both updates succeeded
    if ($analog_update_success && $trap_update_success) {
        $_SESSION['success_message'] = 'You successfully updated Analog Output 1.';
        $_SESSION['error_message'] = '';
    } else {
        $_SESSION['success_message'] = '';
        $_SESSION['error_message'] = 'Failed to update Analog Output 1.';
    }
    
    // Log event
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
    $log_text = "System: Configuration change submitted from web interface Analog Output 1 configuration page";
    $sql = "INSERT INTO event_log (log_text) VALUES ('$log_text')";
	mysqli_query($con, $sql);
    
    mysqli_close($con);
    header('Location: ../../analog-output-1.php'); // *** redirect back to page and show success message
    exit();
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message'] = ''; // *** success message is reset since this was a failure
    header('Location: ../../analog-output-1.php'); // *** redirect back to page and show error message
	exit();
}

mysqli_close($con);
?>