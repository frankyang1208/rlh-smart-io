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
if (!isset($_POST['username'], $_POST['password'])) {
	// Could not get the data that should have been sent.
	// die ('Please complete the registration form!');
    $_SESSION['error_message'] = 'All form fields must be completed.';
    $con->close();
    header('Location: ../../user.php');
	exit();
}
// Make sure the submitted registration values are not empty.
if (empty($_POST['username']) || empty($_POST['password'])) {
	// One or more values are empty.
	// die ('Please complete the registration form');
    $_SESSION['error_message'] = 'All form fields must be completed.';
    $con->close();
    header('Location: ../../user.php');
	exit();
}



// validate that both the username and password are at least 5 characters
if (strlen($_POST['username']) > 20 || strlen($_POST['username']) < 5) {
	// die ('Username must be between 5 and 20 characters long!<br><br><a href="../../user.php">Back to User Profile</a>');
    $_SESSION['error_message'] = 'Username must be between 5 and 20 characters long.';
    $con->close();
    header('Location: ../../user.php');
	exit();
}
if (strlen($_POST['password']) > 20 || strlen($_POST['password']) < 5) {
	//die ('Password must be between 5 and 20 characters long!<br><br><a href="../../user.php">Back to User Profile</a>');
    $_SESSION['error_message'] = 'Password must be between 5 and 20 characters long.';
    $con->close();
    header('Location: ../../user.php');
	exit();
}



// validate that the password and confirm password match
$pass1 = $_POST['password'];
$pass2 = $_POST['confirm'];
if ( $pass1 != $pass2 ) {
	// die ('Your password does not match the confirmed password!<br><br><a href="../../user.php">Back to User Profile</a>');
    $_SESSION['error_message'] = 'Your password did\'t match the confirmed password.';
    $con->close();
    header('Location: ../../user.php');
	exit();
}



// We need to check if the account with that username exists
$sql = "SELECT id, username FROM accounts WHERE id = 2"; // looking at other user
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    
    // put sql info in variables
    $other_user = $row['username'];
    $intended_username = $_POST['username'];

if ( $intended_username == $other_user ) {
    // Username already exists
    // echo 'Username exists, please choose another!';
    // echo '<br>';
    // echo '<a href="../../user.php">Back to User Profile</a>';
    $_SESSION['error_message'] = 'Username exists, please choose another.';
    $con->close();
    header('Location: ../../user.php');
	exit();
} else {
    // Username doesnt exists, insert new account
    // if ($stmt = $con->prepare('INSERT INTO accounts (username, password, role) VALUES (?, ?, ?)')) { // for creating new record
    $id = 1; // this is the record we want to alter
    $sql = "UPDATE accounts SET enable=?, username=?, password=?, role=? WHERE id=$id"; // for changing existing record
    if ($stmt = $con->prepare($sql)) { // for changing existing recrord
        // We do not want to expose passwords in our database, so hash the password and use password_verify when a user logs in.
        $enable = 1;
        $password = password_hash($_POST['password'], PASSWORD_DEFAULT);
        $role = 'Admin';
        $stmt->bind_param('ssss', $enable, $_POST['username'], $password, $role);
        $stmt->execute();
        // successful
        $sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface')";
        if (mysqli_query($con, $sql)) {
            // nothing
        }
        else {
            echo "ERROR: Was not able to execute $sql. " . mysqli_error($link);
        }
        // message, close connection, and redirect
        $_SESSION['success_message'] = 'You have successfully updated your login info. You can now login.';
        $_SESSION['error_message'] = ''; // clear the error message so it doesn't show by default
        $con->close();
        header('Location: ../../login.php');
        exit();
    } else {
        // Something is wrong with the sql statement, check to make sure accounts table exists with all 3 fields.
        echo 'Could not prepare statement!';
    }
}
$stmt->close();
$con->close();
?>