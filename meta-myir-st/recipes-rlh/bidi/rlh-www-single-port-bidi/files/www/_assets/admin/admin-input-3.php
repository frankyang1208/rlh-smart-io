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
if ( isset($_POST['submit']) ) { // *** name of input or input group
    
    // variables
    $input_3_name = addcslashes($_POST['input_3_name'], "'"); // *** this is the custom value input
    $input_3_description = addcslashes($_POST['input_3_description'], "'"); // *** this is the custom value input
    
    // input name and description
    $sql = "UPDATE input SET name = '$input_3_name', note = '$input_3_description' WHERE id = 2"; // *** table, column to update
    $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
    if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
        $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
        $_SESSION['error_message_input_3'] = ''; // *** clear the error message because it was successful
    }
    else {
        echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
    }
    
    // checkboxes
    // checkbox 1
    if ( isset($_POST['input_3_1']) ) { // the checkbox is checked
        $sql = "UPDATE input SET pair = 1 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else { // the checkbox is not checked
        $sql = "UPDATE input SET pair = 0 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    } // end of checkbox 1
    
    // checkbox 2
    if ( isset($_POST['input_3_2']) ) { // the checkbox is checked
        $sql = "UPDATE input SET email = 1 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else { // the checkbox is not checked
        $sql = "UPDATE input SET email = 0 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    } // end of checkbox 2
    
    // checkbox 3
    if ( isset($_POST['input_3_3']) ) { // the checkbox is checked
        $sql = "UPDATE input SET trap = 1 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else { // the checkbox is not checked
        $sql = "UPDATE input SET trap = 0 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    } // end of checkbox 3
    
    // checkbox 4
    if ( isset($_POST['input_3_4']) ) { // the checkbox is checked
        $sql = "UPDATE input SET invert = 1 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    }
    else { // the checkbox is not checked
        $sql = "UPDATE input SET invert = 0 WHERE id = 2"; // *** table, column to update
        $sql2 = "UPDATE updated SET input = 1"; // *** table, column to update
        if ( mysqli_query($con, $sql) && mysqli_query($con, $sql2) ) {
            $_SESSION['success_message_input_3'] = 'You successfully updated Input 3.'; // *** success message
            $_SESSION['error_message_input_3'] = ''; // clear error message
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
    } // end of checkbox 4
    
    // everything was successful
    // a configuration change was logged
        mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");

	$sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface Input 3 configuration page')";
	if (mysqli_query($con, $sql)) {
	    // nothing
	}
	else {
	    echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
	}
    
    mysqli_close($con);
    header('Location: ../../input-3.php'); // *** redirect back to page and show success message
    exit();
    
}
else {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message_input_3'] = 'Your update failed. Please reload the page and try again.'; // *** error message
    $_SESSION['success_message_input_3'] = ''; // *** success message is reset since this was a failure
    header('Location: ../../input-3.php'); // *** redirect back to page and show error message
	exit();
}

mysqli_close($con);
?>