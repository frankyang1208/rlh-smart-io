<?php require '../includes/db-connection-include.php'; ?>

<?php
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Check if required POST fields exist
if (!isset($_POST['username'], $_POST['password'], $_POST['confirm'])) {
	$_SESSION['error_message'] = 'All form fields must be completed.';
	$con->close();
	header('Location: ../../user.php');
	exit();
}

// Check if fields are not empty
if (empty($_POST['username']) || empty($_POST['password']) || empty($_POST['confirm'])) {
	$_SESSION['error_message'] = 'All form fields must be completed.';
	$con->close();
	header('Location: ../../user.php');
	exit();
}

// Validate username and password length
if (strlen($_POST['username']) > 20 || strlen($_POST['username']) < 5) {
	$_SESSION['error_message'] = 'Username must be between 5 and 20 characters long.';
	$con->close();
	header('Location: ../../user.php');
	exit();
}

if (strlen($_POST['password']) > 20 || strlen($_POST['password']) < 5) {
	$_SESSION['error_message'] = 'Password must be between 5 and 20 characters long.';
	$con->close();
	header('Location: ../../user.php');
	exit();
}

// Check password confirmation
$pass1 = $_POST['password'];
$pass2 = $_POST['confirm'];
if ($pass1 != $pass2) {
	$_SESSION['error_message'] = 'Your password didn\'t match the confirmed password.';
	$con->close();
	header('Location: ../../user.php');
	exit();
}

// Check if the username already exists (excluding current user with id = 1)
$sql = "SELECT id FROM accounts WHERE username = ? AND id != ?";
$stmt = $con->prepare($sql);
$id_to_exclude = 1;
$stmt->bind_param("si", $_POST['username'], $id_to_exclude);
$stmt->execute();
$stmt->store_result();

if ($stmt->num_rows > 0) {
	$_SESSION['error_message'] = 'Username exists, please choose another.';
	$stmt->close();
	$con->close();
	header('Location: ../../user.php');
	exit();
}
$stmt->close();

// Update existing account with id = 1
$id = 1;
$sql = "UPDATE accounts SET enable=?, username=?, password=?, role=? WHERE id=?";
if ($stmt = $con->prepare($sql)) {
	$enable = 1;
	$password = password_hash($_POST['password'], PASSWORD_DEFAULT);
	$role = 'Admin';
	$stmt->bind_param('isssi', $enable, $_POST['username'], $password, $role, $id);
	$stmt->execute();

	// Insert into event log
	$log_sql = "INSERT INTO event_log (log_text) VALUES ('System: Configuration change submitted from web interface')";
	if (!mysqli_query($con, $log_sql)) {
		echo "ERROR: Was not able to execute $log_sql. " . mysqli_error($con);
	}

	// Set success message and redirect
	$_SESSION['success_message'] = 'You have successfully updated your login info. You can now login.';
	$_SESSION['error_message'] = '';
	$stmt->close();
	$con->close();
	header('Location: ../../login.php');
	exit();
} else {
	echo 'Could not prepare statement!';
}

$con->close();
?>
