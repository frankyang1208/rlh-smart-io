<?php
// MySQL connection parameters
$host = "localhost";
$username = "root";
$password = "rlh@admin";
$database = "smart_db";

// Connect to MySQL database
$mysqli = new mysqli($host, $username, $password, $database);

// Check connection
if ($mysqli->connect_error) {
    die("Connection failed: " . $mysqli->connect_error);
}

echo "Connected successfully to MySQL database.";
?>
