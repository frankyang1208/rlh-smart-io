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
$sql = "SELECT * FROM output WHERE id = 4 ;";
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
    	$result = exec('echo 0 > /sys/class/gpio/PE10/value');
        $result = exec('echo 0 > /sys/class/gpio/PD12/value');
        $status_log = 'off';
        $status = 0;
    }
    else if ($control_radio == 1 ) {
    	$result = exec('echo 1 > /sys/class/gpio/PE10/value');
        $result = exec('echo 1 > /sys/class/gpio/PD12/value');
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
            WHERE id = 4"; // *** table, column to update
    
    if ($status_pre != $status) {
        $sql2 = "UPDATE updated SET status = 1, dnpstatus=1, output=1;"; // *** table, column to update
    }
    else {
        $sql2 = "UPDATE updated SET output=1;"; // *** table, column to update
    }

    if ( isset($_POST['enable_trap_trigge_on']) ) {
       $snmp_version_select_on = $_POST['snmp_version_select_on'];
       if ($snmp_version_select_on == 0) {//snmpv1
           $enterprise_oid_on    = $_POST['enterprise_oid_on'];
           $agent_address_on     = $_POST['agent_address_on'];
           $generic_trap_t_on    = $_POST['trap_type_select_on'];
           if (!empty($_POST['specific_trap_number_on'])) {
               $specific_trap_num_on = $_POST['specific_trap_number_on'];
           } else {
               // Handle the case when 'specific_trap_number' is empty, e.g., set a default value
               $specific_trap_num_on = 0; // or some other default value
           }
           $source_ip_on         = $_POST['source_ip_on'];
           $community_on         = $_POST['community_on'];
           $sql3 = "UPDATE trap_alarm_on SET
                     enable            = 1,
                     version           = 0,
                     enterprise_oid    = '$enterprise_oid_on',
                     agent_address     = '$agent_address_on',            
                     generic_trap_t    = $generic_trap_t_on, 
                     specific_trap_num = $specific_trap_num_on, 
                     source_ip         = '$source_ip_on', 
                     community         = '$community_on'
                     WHERE id = 5"; 
       }
       else if ($snmp_version_select_on == 1) {//snmpv2c
           $trap_oid_on          = $_POST['trap_oid_v2_on'];
           $trap_value_on        = $_POST['trap_value_on'];
           $source_ip_on         = $_POST['source_ip_v2_on'];
           $community_on         = $_POST['community_v2_on'];
           
           $sql3 = "UPDATE trap_alarm_on SET
                     enable            = 1,
                     version           = 1,
                     trap_oid          = '$trap_oid_on',
                     trapvalue         = '$trap_value_on',            
                     source_ip         = '$source_ip_on', 
                     community         = '$community_on'
                     WHERE id = 5"; 
           
       }
       else if ($snmp_version_select_on == 2) {//snmpv3
           $trap_oid_on          = $_POST['trap_oid_v3_on'];
           $user_name_on         = $_POST['user_name_on'];
           $security_level_on    = $_POST['security_level_select_on'];
           $auth_on              = $_POST['auth_level_select_on'];
           $auth_psw_on          = $_POST['auth_psw_on'];
           $priv_on              = $_POST['encryp_level_select_on'];
           $priv_psw_on          = $_POST['priv_psw_on'];
           $source_ip_on         = $_POST['source_ip_v3_on'];
           $sql3 = "UPDATE trap_alarm_on SET
                     enable            = 1,
                     version           = 2,
                     trap_oid          = '$trap_oid_on',
                     user_name         = '$user_name_on',
                     security_level    = $security_level_on,
                     auth              = $auth_on, 
                     auth_psw          = '$auth_psw_on',
                     priv              = $priv_on, 
                     priv_psw          = '$priv_psw_on',
                     source_ip         = '$source_ip_on' 
                     WHERE id = 5"; 
       }
    }
    else  {
       $sql3 = "UPDATE trap_alarm_on SET enable = 0 WHERE id = 5"; // *** table, column to update
    } 

    if ( isset($_POST['enable_trap_trigge_off']) ) {
       $snmp_version_select_off = $_POST['snmp_version_select_off'];
       if ($snmp_version_select_off == 0) {//snmpv1
           $enterprise_oid_off    = $_POST['enterprise_oid_off'];
           $agent_address_off     = $_POST['agent_address_off'];
           $generic_trap_t_off    = $_POST['trap_type_select_off'];
           if (!empty($_POST['specific_trap_number_off'])) {
               $specific_trap_num_off = $_POST['specific_trap_number_off'];
           } else {
               // Handle the case when 'specific_trap_number' is empty, e.g., set a default value
               $specific_trap_num_off = 0; // or some other default value
           }
           $source_ip_off         = $_POST['source_ip_off'];
           $community_off         = $_POST['community_off'];
           $sql4 = "UPDATE trap_alarm_off SET
                     enable            = 1,
                     version           = 0,
                     enterprise_oid    = '$enterprise_oid_off',
                     agent_address     = '$agent_address_off',            
                     generic_trap_t    = $generic_trap_t_off, 
                     specific_trap_num = $specific_trap_num_off, 
                     source_ip         = '$source_ip_off', 
                     community         = '$community_off'
                     WHERE id = 5"; 
       }
       else if ($snmp_version_select_off == 1) {//snmpv2c
           $trap_oid_off          = $_POST['trap_oid_v2_off'];
           $trap_value_off        = $_POST['trap_value_off'];
           $source_ip_off         = $_POST['source_ip_v2_off'];
           $community_off         = $_POST['community_v2_off'];
           
           $sql4 = "UPDATE trap_alarm_off SET
                     enable            = 1,
                     version           = 1,
                     trap_oid          = '$trap_oid_off',
                     trapvalue         = '$trap_value_of',            
                     source_ip         = '$source_ip_of', 
                     community         = '$community_off'
                     WHERE id = 5"; 
           
       }
       else if ($snmp_version_select_off == 2) {//snmpv3
           $trap_oid_off          = $_POST['trap_oid_v3_off'];
           $user_name_off         = $_POST['user_name_off'];
           $security_level_off    = $_POST['security_level_select_off'];
           $auth_off              = $_POST['auth_level_select_off'];
           $auth_psw_off          = $_POST['auth_psw_off'];
           $priv_off              = $_POST['encryp_level_select_off'];
           $priv_psw_off          = $_POST['priv_psw_off'];
           $source_ip_off         = $_POST['source_ip_v3_off'];
           $sql4 = "UPDATE trap_alarm_off SET
                     enable            = 1,
                     version           = 2,
                     trap_oid          = '$trap_oid_off',
                     user_name         = '$user_name_off',
                     security_level    = $security_level_off,
                     auth              = $auth_off, 
                     auth_psw          = '$auth_psw_off',
                     priv              = $priv_off, 
                     priv_psw          = '$priv_psw_off',
                     source_ip         = '$source_ip_off' 
                     WHERE id = 5"; 
       }
    }
    else  {
       $sql4 = "UPDATE trap_alarm_off SET enable = 0 WHERE id = 5"; // *** table, column to update
    }    
      
    $sql5 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Relay 5 configuration page')";
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) && mysqli_query($con, $sql3) && mysqli_query($con, $sql4) && mysqli_query($con, $sql5)) {
           $_SESSION['success_message_relay'] = 'You successfully updated Relay 5.'; // *** success message
           $_SESSION['error_message_relay'] = ''; // *** clear the error message because it was successful
    }
    else {
           echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
    }
   	
    mysqli_close($con);
    header('Location: ../../output-5.php'); // *** redirect back to page and show success message
    exit();
}

mysqli_close($con);
?>