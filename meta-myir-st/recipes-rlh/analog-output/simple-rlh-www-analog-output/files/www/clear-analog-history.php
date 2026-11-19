<?php
require '_assets/includes/db-connection-include.php';
session_start();

if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

$con = new mysqli($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if ($con->connect_errno) {
    die('Failed to connect to MySQL: ' . $con->connect_error);
}

// Clear analog output history for all 4 channels
$tables = ['analog_output_ch1', 'analog_output_ch2', 'analog_output_ch3', 'analog_output_ch4'];
foreach ($tables as $table) {
    $con->query("DELETE FROM $table");
}

$con->close();
header('Location: overview.php'); // Redirect back to your main page
exit();
