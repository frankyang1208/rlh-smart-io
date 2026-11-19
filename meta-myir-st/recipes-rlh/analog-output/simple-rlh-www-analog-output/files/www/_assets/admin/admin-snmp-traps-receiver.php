sh<?php require '../includes/db-connection-include.php'; ?>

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
$sql = "SELECT * FROM trap_conf_analog;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$enable_v2      = $row['enable_v2'];
$enable_v3      = $row['enable_v3'];
$port           = $row['port'];
$community      = $row['community'];

$username       = $row['username'];
$auth           = $row['auth'];
$auth_psw       = $row['auth_psw'];
$priv_psw       = $row['priv_psw'];
$priv           = $row['priv'];
$security_level = $row['security_level'];   

// get current values for page
$sql1 = "SELECT engineid FROM trap;";
$results1 = mysqli_query($con, $sql1);
$row1 = mysqli_fetch_assoc($results1);
$engine_id         = $row1['engineid'];

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
   $tcp_udp     = $_POST['snmp_traps_udp_tcp']; 
   $port        = $_POST['snmp_traps_port'];
   
   if (isset($_POST['snmp_enable_v2c'])) {
       $community = addcslashes($_POST['community'], "'");
       $enable_snmpv2 = 1;
   }
   else 
       $enable_snmpv2 = 0;
   
   if (isset($_POST['snmp_enable_v3'])) {
       $enable_snmpv3 = 1;
       $username       = addcslashes($_POST['snmp_traps_usm_users'], "'"); 
       $security_level = $_POST['snmp_traps_security_level']; 
       
       if ($security_level != 0) {
           $auth = $_POST['snmp_traps_auth_algorithm']; 
           $auth_psw = addcslashes($_POST['snmp_traps_auth_password'], "'");
       }
       
       if ($security_level == 2) {
           $priv = $_POST['snmp_traps_privacy_algorithm']; 
           $priv_psw = addcslashes($_POST['snmp_traps_privacy_password'], "'");
       }
       $engineid = addcslashes($_POST['snmp_traps_engineid'], "'");  
   }
   else 
       $enable_snmpv3 = 0;
   
   $sql = "UPDATE trap_conf_analog SET
       enable_v2    = $enable_snmpv2,
       enable_v3    = $enable_snmpv3,
       tcp_udp      = $tcp_udp,
       port         = $port,
       community    = '$community', 
       username     = '$username', 
       security_level = $security_level,
       auth         = $auth,
       auth_psw    = '$auth_psw',
       priv         = $priv,
       priv_psw    = '$priv_psw'
      "; 
    $sql4 = "UPDATE trap SET engineid='$engineid'";   
   
   mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

   $sql2 = "UPDATE updated SET trap_receiver=1";
  
   $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP Traps Receiver page')"; 
   if ( mysqli_query($con, $sql)&& mysqli_query($con, $sql2) && mysqli_query($con, $sql3) && mysqli_query($con, $sql4)) 
   {
       // nothing
   }
   else {
       echo "ERROR: Was not able to execute $sql. " . mysqli_error($con);
   }
   
   $_SESSION['success_message_snmp_traps'] = 'You successfully updated the SNMP Traps Receiver configuration.'; // *** success message
   $_SESSION['error_message_snmp_traps'] = ''; // *** clear the error message because it was successful
}

mysqli_close($con);
header('Location: ../../snmp-traps-receiver.php'); // *** redirect back to page and show success message
?>