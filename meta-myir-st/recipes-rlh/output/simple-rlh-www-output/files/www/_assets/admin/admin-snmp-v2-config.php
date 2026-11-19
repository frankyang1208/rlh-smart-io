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
$sql = "SELECT * FROM snmpv2 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$pre_read_community = $row['readcomm'];
//$read_community2 = $row['rocom2'];
$pre_write_community = $row['writecomm'];

// Step 1: Fetch snmpv3_view data into an associative array
$view_query = "SELECT id, name FROM snmpv3_view";
$result_view = $con->query($view_query);

$view_names = [];
while ($row_view = $result_view->fetch_assoc()) {
    $view_names[$row_view['id']] = $row_view['name'];
}

// Replace IDs in views column with names
$views = explode(',', $row['views']);
$view_names_list = array_map(function($id) use ($view_names) {
    return $view_names[$id] ?? $id;
}, $views);
$pre_views_string = implode(', ', $view_names_list);



// Now we check if the data was submitted, isset() function will check if the data exists.
if (isset($_POST['submit'])) { // the form was actually submitted
    
    // variables
    $snmp_read_community1 = addcslashes($_POST['snmp_read_community1'], "'"); // *** this is second custom info field
    //$snmp_read_community2 = addcslashes($_POST['snmp_read_community2'], "'"); // *** this is third custom info field
    $snmp_write_community1 = addcslashes($_POST['snmp_write_community1'], "'"); // *** this is fourth custom info field
    //$snmp_write_community2 = addcslashes($_POST['snmp_write_community2'], "'"); // *** this is fifth custom info field
    
    // variable for the checkbox group (views)
    if (isset($_POST['items'])) {
        // Capture the selected checkboxes (which are the ids)
        $selectedItems = $_POST['items']; // This is an array

        // Convert the array to a comma-separated string
        $viewsString = implode(",", $selectedItems);
    } else {
        // No checkboxes selected, set empty string
        $viewsString = '';
    }
    
    if ($snmp_read_community1 == $pre_read_community && $snmp_write_community1 == $pre_write_community && $viewsString == $pre_views_string) 
    {
        $_SESSION['error_message_snmp_v2'] = 'No changes were made because the submitted data is the same as the existing configuration!'; 
        $_SESSION['success_message_snmp_v2'] = ''; // *** success message
    }
    else 
    {
        $x = 0; // initially set as no error
        
        // check if input fields are set
        if ( $snmp_read_community1 == '' || $snmp_write_community1 == '' ) {
                $x = 1; // there are errors
            }
        else {
            $sql = "UPDATE snmpv2 SET readcomm = '$snmp_read_community1', writecomm = '$snmp_write_community1', views = '$viewsString';"; // *** table, column to update
            $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
            if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
                // nothing
            }
            else {
                echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
            }
        }
        // messaging
        if ($x > 0) {
            $_SESSION['error_message_snmp_v2'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
            $_SESSION['success_message_snmp_v2'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
        }
        else {
            $_SESSION['success_message_snmp_v2'] = 'You successfully updated the SNMP configuration.'; // *** success message
            $_SESSION['error_message_snmp_v2'] = ''; // *** clear the error message because it was successful
        }
    }
}
mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

 
// a configuration change was logged
$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface SNMP page')";
if (mysqli_query($con, $sql)) {
    // nothing
}
else {
    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
}

header('Location: ../../snmp-v2-config.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>