<?php require '../includes/db-connection-include.php'; ?>

<?php
// start session
session_start();

// Get IDs from POST
$channel_display = isset($_POST['channel_display']) ? (int)$_POST['channel_display'] : 1;
$output_id = isset($_POST['output_id']) ? (int)$_POST['output_id'] : 0;

// Note: trap_id should be the same as channel_display (1-32) for trap tables
$trap_id = $channel_display; // trap tables use 1-32, same as display

// Validate display channel
if ($channel_display < 1 || $channel_display > 32) {
    $_SESSION['error_message_relay'] = "Invalid channel number.";
    header("Location: ../../relay-config.php?ch=$channel_display");
    exit();
}

// Validate output_id (should be 0-31)
if ($output_id < 0 || $output_id > 31) {
    $_SESSION['error_message_relay'] = "Invalid output ID.";
    header("Location: ../../relay-config.php?ch=$channel_display");
    exit();
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    // If there is an error with the connection, stop the script and display the error.
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values from output table using output_id (0-31)
$stmt = $con->prepare("SELECT * FROM output WHERE id = ?");
$stmt->bind_param("i", $output_id);
$stmt->execute();
$result = $stmt->get_result();
$row = $result->fetch_assoc();

$status_pre = $row['status'];
$selected_input = $row['selected_input'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if ( isset($_POST['submit']) ) {
    // variables
    $relay_name = addcslashes($_POST['relay_name'], "'");
    $relay_description = addcslashes($_POST['relay_description'], "'");
    $control_radio = $_POST['control_radio'];
    
    if (isset($_POST['selected_input']))
        $selected_input = $_POST['selected_input']; 
    
    // GPIO control based on display channel
    if ($control_radio != 1) {
        // Turn off relay
        switch($channel_display) {
            case 1:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 0');
                break;
            case 2:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 0');
                break;
            case 3:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 0');
                break;
            case 4:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 0');
                break;
            case 5:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 0');
                break;
            case 6:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 0');
                break;
            case 7:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 0');
                break;
            case 8:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 0');
                break; 
            case 9:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 0');
                break;
            case 10:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 0');
                break;
            case 11:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 0');
                break;
            case 12:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 0');
                break;
            case 13:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 0');
                break;
            case 14:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 0');
                break;
            case 15:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 0');
                break;
            case 16:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 0');
                break;
            case 17:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 0');
                break;
            case 18:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 0');
                break;
            case 19:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 0');
                break;
            case 20:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 0');
                break;
            case 21:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 0');
                break;
            case 22:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 0');
                break;
            case 23:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 0');
                break;
            case 24:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 0');
                break;
            case 25:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 0');
                break;
            case 26:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 0');
                break;
            case 27:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 0');
                break;
            case 28:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 0');
                break;
            case 29:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 0');
                break;
            case 30:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 0');
                break;
            case 31:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 0');
                break;
            case 32:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 0');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 0');
                break;                
            default:
                // Default GPIO mapping
                break;
        }
        $status_log = 'off';
        $status = 0;
    }
    else if ($control_radio == 1) {
        // Turn on relay
        switch($channel_display) {
            case 1:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 1');
                break;
            case 2:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 1');
                break;
            case 3:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 1');
                break;
            case 4:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 1');
                break;
            case 5:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 1');
                break;
            case 6:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 1');
                break;
            case 7:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 1');
                break;
            case 8:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 1');
                break;
            case 9:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 1');
                break;
            case 10:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 1');
                break;
            case 11:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 1');
                break;
            case 12:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 1');
                break;
            case 13:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 1');
                break;
            case 14:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 1');
                break;
            case 15:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 1');
                break;
            case 16:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 1');
                break;
            case 17:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 1');
                break;
            case 18:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 1');
                break;
            case 19:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 1');
                break;
            case 20:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 1');
                break;
            case 21:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 1');
                break;
            case 22:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 1');
                break;
            case 23:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 1');
                break;
            case 24:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 1');
                break;
            case 25:
                $result = exec('sudo /usr/bin/gpio_write.sh PE0 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PH4 1');
                break;
            case 26:
                $result = exec('sudo /usr/bin/gpio_write.sh PD15 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD2 1');
                break;
            case 27:
                $result = exec('sudo /usr/bin/gpio_write.sh PI2 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PD12 1');
                break;
            case 28:
                $result = exec('sudo /usr/bin/gpio_write.sh PC13 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI0 1');
                break;
            case 29:
                $result = exec('sudo /usr/bin/gpio_write.sh PE10 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PI7 1');
                break;
            case 30:
                $result = exec('sudo /usr/bin/gpio_write.sh PD14 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PC8 1');
                break;
            case 31:
                $result = exec('sudo /usr/bin/gpio_write.sh PG7 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PE8 1');
                break;
            case 32:
                $result = exec('sudo /usr/bin/gpio_write.sh PE11 1');
                $result = exec('sudo /usr/bin/gpio_write.sh PG12 1');
                break;                
            default:
                // Default GPIO mapping
                break;
        }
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
   
    // Update output table using output_id (0-31)
    $sql = "UPDATE output SET
            email = $relay_email,
            trap = $relay_trap,
            retain = $relay_retain,            
            name = '$relay_name', 
            note = '$relay_description', 
            control = $control_radio, 
            status = $status,
            selected_input = $selected_input
            WHERE id = $output_id";
    
    if ($status_pre != $status) {
        $sql2 = "UPDATE updated SET status = 1, dnpstatus=1, output=1;";
    } else {
        $sql2 = "UPDATE updated SET output=1;";
    }

    // Process Trap Alarm On using trap_id (1-32) - same as channel_display
    if ( isset($_POST['enable_trap_trigge_on']) ) {
        $snmp_version_select_on = $_POST['snmp_version_select_on'];
        $source_ip_on = addcslashes($_POST['source_ip_on'], "'");
        $generic_trap_t_on = $_POST['trap_type_select_on'];
        $trap_oid_on = $_POST['trap_oid_on'];
        $trap_value_on = $_POST['trap_value_on'];
        
        if ($snmp_version_select_on == 0) { // snmpv1
            $specific_on = $_POST['specific_on'];
            $agent_address_on = $_POST['agent_address_on'];
            $enterprise_oid_on = $_POST['enterprise_oid_v1_on'];
            
            $sql3 = "UPDATE trap_alarm_on SET
                     enable = 1,
                     version = 0,
                     source_ip = '$source_ip_on',
                     enterprise_oid = '$enterprise_oid_on',
                     agent_address = '$agent_address_on',            
                     generic_trap_t = $generic_trap_t_on,
                     specific_trap_num = '$specific_on',
                     trap_oid = '$trap_oid_on',
                     trapvalue = '$trap_value_on'                      
                     WHERE id = $trap_id";
        } else { // snmpv2c/snmpv3
            $enterprise_oid_on = $_POST['enterprise_oid_v2_on'];
            
            $sql3 = "UPDATE trap_alarm_on SET
                     enable = 1,
                     version = $snmp_version_select_on,
                     source_ip = '$source_ip_on',
                     generic_trap_t = $generic_trap_t_on,
                     enterprise_oid = '$enterprise_oid_on',
                     trap_oid = '$trap_oid_on',
                     trapvalue = '$trap_value_on'            
                     WHERE id = $trap_id";
        }
    } else {
        $sql3 = "UPDATE trap_alarm_on SET enable = 0 WHERE id = $trap_id";
    }

    // Process Trap Alarm Off using trap_id (1-32) - same as channel_display
    if ( isset($_POST['enable_trap_trigge_off']) ) {
        $snmp_version_select_off = $_POST['snmp_version_select_off'];
        $generic_trap_t_off = $_POST['trap_type_select_off'];
        $source_ip_off = addcslashes($_POST['source_ip_off'], "'");
        $trap_oid_off = $_POST['trap_oid_off'];
        $trap_value_off = $_POST['trap_value_off'];
        
        if ($snmp_version_select_off == 0) { // snmpv1
            $specific_off = $_POST['specific_off'];
            $agent_address_off = $_POST['agent_address_off'];
            $enterprise_oid_off = $_POST['enterprise_oid_v1_off'];
            
            $sql4 = "UPDATE trap_alarm_off SET
                     enable = 1,
                     version = 0,
                     source_ip = '$source_ip_off',
                     enterprise_oid = '$enterprise_oid_off',
                     agent_address = '$agent_address_off',            
                     generic_trap_t = $generic_trap_t_off,
                     specific_trap_num = '$specific_off',
                     trap_oid = '$trap_oid_off',
                     trapvalue = '$trap_value_off'                     
                     WHERE id = $trap_id";
        } else { // snmpv2c/snmpv3
            $enterprise_oid_off = $_POST['enterprise_oid_v2_off'];
            
            $sql4 = "UPDATE trap_alarm_off SET
                     enable = 1,
                     version = $snmp_version_select_off,
                     source_ip = '$source_ip_off',
                     generic_trap_t = $generic_trap_t_off,
                     enterprise_oid = '$enterprise_oid_off',
                     trap_oid = '$trap_oid_off',
                     trapvalue = '$trap_value_off'            
                     WHERE id = $trap_id";
        }
    } else {
        $sql4 = "UPDATE trap_alarm_off SET enable = 0 WHERE id = $trap_id";
    }
    
    // Insert event log using display channel for user-friendly message
    $log_text = "System: Configuration change submitted from web interface Relay " . $channel_display . " configuration page";
    $sql5 = "INSERT INTO event_log (log_text) VALUES ('$log_text')";
    
    // Delete old log entries (keep last 150)
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
    
    // Execute all queries
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) && mysqli_query($con, $sql4) && mysqli_query($con, $sql5)) {
        $_SESSION['success_message_relay'] = 'You successfully updated Relay ' . $channel_display . '.';
        $_SESSION['error_message_relay'] = '';
    } else {
        $_SESSION['error_message_relay'] = 'Error updating Relay ' . $channel_display . '.';
        echo "ERROR: Was not able to execute queries. " . mysqli_error($con);
    }
    
    mysqli_close($con);
    
    // Redirect back using display channel
    header('Location: ../../relay-config.php?ch=' . $channel_display);
    exit();
}

mysqli_close($con);
?>