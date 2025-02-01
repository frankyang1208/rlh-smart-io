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
$sql = "SELECT * FROM trap_alarm;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$version      = $row['version'];
//$port         = $row['port'];
$source_ip    = $row['source_ip'];
$source_ip_v3 = $row['source_ip_v3'];
$community    = $row['community'];

$username = $row['username'];
$auth     = $row['auth'];
$auth_psw = $row['auth_psw'];
$priv_psw = $row['priv_psw'];
$priv     = $row['priv'];
$security_level = $row['security_level'];   

// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    if (isset($_POST['snmp_traps_enable'])) {
        //$port    = $_POST['snmp_traps_port'];
        $version = $_POST['snmp_traps_version'];
        
        if ($version != 2) { 
            $source_ip = addcslashes($_POST['source_ip'], "'");
            $community = addcslashes($_POST['community'], "'");
        }
        else {
            $username       = addcslashes($_POST['snmp_traps_usm_users'], "'"); 
            $security_level = $_POST['snmp_traps_security_level']; 
            $source_ip_v3   = addcslashes($_POST['source_ip_v3'], "'"); 
            
            if ($security_level != 0) {
                $auth = $_POST['snmp_traps_auth_algorithm']; 
                $auth_psw = addcslashes($_POST['snmp_traps_auth_password'], "'");
            }
            
            if ($security_level == 2) {
                $priv = $_POST['snmp_traps_privacy_algorithm']; 
                $priv_psw = addcslashes($_POST['snmp_traps_privacy_password'], "'");             
            }
        }
        $sql = "UPDATE trap_alarm SET
            version      = $version,
            enable       = 1,
            source_ip    = '$source_ip',            
            community    = '$community', 
            source_ip_v3 = '$source_ip_v3',
            username     = '$username', 
            security_level = $security_level,
            auth         = $auth,
            auth_psw    = '$auth_psw',
            priv         = $priv,
            priv_psw    = '$priv_psw'
           "; 
    }
    else {
          $sql = "UPDATE trap_alarm SET enable = 0";
    }
    
   $sql2 = "UPDATE updated SET trap_receiver=1";
   $sql3 = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP Traps Receiver page')"; 
   if ( mysqli_query($con, $sql)&& mysqli_query($con, $sql2) && mysqli_query($con, $sql3) ) 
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