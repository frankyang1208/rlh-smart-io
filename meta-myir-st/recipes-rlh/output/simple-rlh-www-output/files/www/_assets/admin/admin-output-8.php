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
$sql = "SELECT * FROM output WHERE id = 7;";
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
    	$result = exec('sudo /usr/bin/gpio_write.sh PE11 0');
        $result = exec('sudo /usr/bin/gpio_write.sh PG12 0');
        $status_log = 'off';
        $status = 0;
    }
    else if ($control_radio == 1 ) {
    	$result = exec('sudo /usr/bin/gpio_write.sh PE11 1');
        $result = exec('sudo /usr/bin/gpio_write.sh PG12 1');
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
            WHERE id = 7"; // *** table, column to update
    
    if ($status_pre != $status) {
        $sql2 = "UPDATE updated SET status = 1, dnpstatus=1, output=1;"; // *** table, column to update
    }
    else {
        $sql2 = "UPDATE updated SET output=1;"; // *** table, column to update
    }

    if ( isset($_POST['enable_trap_trigge_on']) ) {
       $snmp_version_select_on = $_POST['snmp_version_select_on'];
       $source_ip_on    = addcslashes($_POST['source_ip_on'], "'");
	   $generic_trap_t_on    = $_POST['trap_type_select_on'];
       $trap_oid_on          = $_POST['trap_oid_on'];
       $trap_value_on        = $_POST['trap_value_on'];
       if ($snmp_version_select_on == 0) {//snmpv1
           $specific_on          = $_POST['specific_on'];
           $agent_address_on     = $_POST['agent_address_on'];
           $enterprise_oid_on    = $_POST['enterprise_oid_v1_on'];
           $sql3 = "UPDATE trap_alarm_on SET
                     enable            = 1,
                     version           = 0,
                     source_ip         = '$source_ip_on',
                     enterprise_oid    = '$enterprise_oid_on',
                     agent_address     = '$agent_address_on',            
                     generic_trap_t    = $generic_trap_t_on,
                     specific_trap_num = '$specific_on',                     
                     trap_oid          = '$trap_oid_on',
                     trapvalue         = '$trap_value_on'                      
                     WHERE id = 8"; 
       }
       else  {//snmpv2c/snmpv3
           $enterprise_oid_on    = $_POST['enterprise_oid_v2_on'];
           $sql3 = "UPDATE trap_alarm_on SET
                     enable            = 1,
                     version           = $snmp_version_select_on,
                     source_ip         = '$source_ip_on',
					 generic_trap_t    = $generic_trap_t_on,
                     enterprise_oid    = '$enterprise_oid_on',
                     trap_oid          = '$trap_oid_on',
                     trapvalue         = '$trap_value_on'            
                     WHERE id = 8"; 
       }
    }
    else  {
       $sql3 = "UPDATE trap_alarm_on SET enable = 0 WHERE id = 8"; // *** table, column to update
    } 

    if ( isset($_POST['enable_trap_trigge_off']) ) {
       $snmp_version_select_off = $_POST['snmp_version_select_off'];
	   $generic_trap_t_off    = $_POST['trap_type_select_off'];
       
       $source_ip_off    = addcslashes($_POST['source_ip_off'], "'");
       $trap_oid_off          = $_POST['trap_oid_off'];
       $trap_value_off        = $_POST['trap_value_off'];
       if ($snmp_version_select_off == 0) {//snmpv1
           $specific_off          = $_POST['specific_off'];
           $agent_address_off     = $_POST['agent_address_off'];
           $enterprise_oid_off    = $_POST['enterprise_oid_v1_off'];
           $sql4 = "UPDATE trap_alarm_off SET
                     enable            = 1,
                     version           = 0,
                     source_ip         = '$source_ip_off',
                     enterprise_oid    = '$enterprise_oid_off',
                     agent_address     = '$agent_address_off',            
                     generic_trap_t    = $generic_trap_t_off,
                     specific_trap_num = '$specific_off',
                     trap_oid          = '$trap_oid_off',
                     trapvalue         = '$trap_value_off'                     
                     WHERE id = 8"; 
       }
       else {//snmpv2c snmpv3
           $enterprise_oid_off    = $_POST['enterprise_oid_v2_off'];
           $sql4 = "UPDATE trap_alarm_off SET
                     enable            = 1,
                     version           = $snmp_version_select_off,
                     source_ip         = '$source_ip_off',
					 generic_trap_t    = $generic_trap_t_off, 
                     enterprise_oid    = '$enterprise_oid_off',
                     trap_oid          = '$trap_oid_off',
                     trapvalue         = '$trap_value_off'            
                     WHERE id = 8"; 
           
       }
    }
    else  {
       $sql4 = "UPDATE trap_alarm_off SET enable = 0 WHERE id = 8"; // *** table, column to update
    }    
    mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
    
    $sql5 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Relay 8 configuration page')";
    
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) && mysqli_query($con, $sql4) && mysqli_query($con, $sql5)) {
           $_SESSION['success_message_relay'] = 'You successfully updated Relay 8.'; // *** success message
           $_SESSION['error_message_relay'] = ''; // *** clear the error message because it was successful
    }
    else {
           echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
    }
   	
    mysqli_close($con);
    header('Location: ../../output-8.php'); // *** redirect back to page and show success message
    exit();
}

mysqli_close($con);
?>