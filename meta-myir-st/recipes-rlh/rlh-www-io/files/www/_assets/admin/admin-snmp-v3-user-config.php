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
    $sql_max = "SELECT COUNT(*) AS row_count FROM snmpv3_user;";
    $results = mysqli_query($con, $sql_max);
    $row = mysqli_fetch_assoc($results);
    
    $row_count = $row['row_count'];
    if ($row_count > 9) {
        mysqli_close($con);
        $_SESSION['error_message_snmp_v3'] = 'You have submitted too much Users!'; 
        header('Location: ../../snmp-v3-user-config.php'); // *** redirect back to page and show success message
        exit;
    }

    // variables
    $snmp_user_name = addcslashes($_POST['snmp_user_name'], "'");
    $snmp_user_acl = $_POST['snmp_user_acl'];
    $snmp_security_level = $_POST['snmp_security_level'];
    
    $x = 0; // initially set as no error
    if ($snmp_security_level == 0) {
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
        // check if input fields are set
        if ( $snmp_user_name == '') {
            $x = 1; // there are errors
        }
        else {
            $sql = "INSERT INTO snmpv3_user (
                            user_name, 
                            acl, 
                            level, 
                            views) 
                        VALUES (
                            '$snmp_user_name', 
                            $snmp_user_acl, 
                            $snmp_security_level, 
                            '$viewsString'
                        )";
        }
    }
    else if ($snmp_security_level == 1) {
        $snmp_auth_algorithm = $_POST['snmp_auth_algorithm'];
        $snmp_auth_password = addcslashes($_POST['snmp_auth_password'], "'");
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
        // check if input fields are set
        if ( $snmp_user_name == '' || $snmp_auth_algorithm == '' || $snmp_auth_password == '') {
            $x = 1; // there are errors
        }
        else {
            $sql = "INSERT INTO snmpv3_user (
                       user_name, 
                       acl, 
                       auth, 
                       auth_pass, 
                       level, 
                       views) 
                    VALUES (
                       '$snmp_user_name', 
                        $snmp_user_acl, 
                        $snmp_auth_algorithm, 
                        '$snmp_auth_password', 
                        $snmp_security_level, 
                        '$viewsString'
                    )";
        }
    }
    else if ($snmp_security_level == 2) {
        $snmp_auth_algorithm = $_POST['snmp_auth_algorithm'];
        $snmp_auth_password = addcslashes($_POST['snmp_auth_password'], "'");
        $snmp_privacy_algorithm = $_POST['snmp_privacy_algorithm'];
        $snmp_privacy_password = addcslashes($_POST['snmp_privacy_password'], "'");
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
        // check if input fields are set
        if ( $snmp_user_name == '' || $snmp_auth_algorithm == '' || $snmp_auth_password == '' || $snmp_privacy_algorithm == '' || $snmp_privacy_password == '') {
            $x = 1; // there are errors
        }
        else {
            $sql = "INSERT INTO snmpv3_user (
                      user_name, 
                      acl, 
                      auth, 
                      auth_pass, 
                      priv, 
                      priv_pass, 
                      level, 
                      views) 
                   VALUES 
                      (
                      '$snmp_user_name', 
                      '$snmp_user_acl', 
                      '$snmp_auth_algorithm', 
                      '$snmp_auth_password', 
                      '$snmp_privacy_algorithm', 
                      '$snmp_privacy_password', 
                      $snmp_security_level, 
                      '$viewsString'
                      )";
        }
    }
    
    if ($x == 0) {
        $sql2 = "UPDATE updated SET snmp = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
        $_SESSION['success_message_snmp_v3'] = 'You successfully added a SNMPv3 User.'; // *** success message
        $_SESSION['error_message_snmp_v3'] = ''; // *** clear the error message because it was successful
    }
    else {
        $_SESSION['error_message_snmp_v3'] = 'Not all changes were made, because you did not complete all required fields.'; // add an error message to the success message
        $_SESSION['success_message_snmp_v3'] = 'Other changes to your configuration may have been successful. Please double check the current status below.'; // *** success message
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

header('Location: ../../snmp-v3-user-config.php'); // *** redirect back to page and show success message
mysqli_close($con);
?>