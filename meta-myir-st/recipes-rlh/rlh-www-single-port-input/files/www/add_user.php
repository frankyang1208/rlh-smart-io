<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Count the number of existing users
$sql = "SELECT COUNT(*) AS total FROM snmpv3_user";
$result = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($result);

if ($row['total'] >= 10) {
    mysqli_close($con);
    die("Error: Maximum of 5 user allowed.");
}

// Retrieve and sanitize POST data
$name = isset($_POST['name']) ? trim($_POST['name']) : "";
$acl = isset($_POST['acl']) ? trim($_POST['acl']) : "";
$level = isset($_POST['level']) ? trim($_POST['level']) : "";
$views = isset($_POST['views']) ? trim($_POST['views']) : "";
$auth = isset($_POST['auth']) ? trim($_POST['auth']) : 0;
$auth_pass = isset($_POST['auth_pass']) ? trim($_POST['auth_pass']) : "";
$priv = isset($_POST['priv']) ? trim($_POST['priv']) : 0;
$priv_pass = isset($_POST['priv_pass']) ? trim($_POST['priv_pass']) : "";


// Validate input lengths
if (strlen($name) > 48) {
    mysqli_close($con);
    die("Error: Name exceeds the maximum length of 48 characters.");
}
if (strlen($views) > 100) {
    mysqli_close($con);
    die("Error: Views exceed the maximum length of 90 characters.");
}
if (strlen($auth_pass) > 240 || strlen($priv_pass) > 240) {
    mysqli_close($con);
    die("Error: Passwords exceed the maximum length of 240 characters.");
}

// Check if the user name already exists
$sql_check = "SELECT COUNT(*) AS count FROM snmpv3_user WHERE user_name = '$name'";
$result_check = mysqli_query($con, $sql_check);
$row_check = mysqli_fetch_assoc($result_check);

if ($row_check['count'] > 0) {
    mysqli_close($con);
    die("Error: Username '$name' already exists.");
}

$query = "INSERT INTO snmpv3_user (
              user_name, 
              acl, 
              auth, 
              auth_pass, 
              priv, 
              priv_pass,
              level, 
              views) 
      VALUES (
              '$name', 
              '$acl', 
              '$auth',
              '$auth_pass',
              '$priv',
              '$priv_pass',
              '$level',
              '$views'
              )";
              
$query2 = "UPDATE updated SET snmp=1;";              
if (mysqli_query($con, $query) && mysqli_query($con, $query2)) {
    echo "User added successfully.";
} else {
    echo "Error: " . mysqli_error($con);
}

mysqli_close($con);
?>
