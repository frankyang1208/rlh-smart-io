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

if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_POST['record_period'])) {
    $period = (int) $_POST['record_period'];

    if ($period >= 1) {
        // Update the existing row with id = 1
        $stmt = $con->prepare("UPDATE record_period SET value = ?");
        $stmt->bind_param('i', $period);
        $stmt->execute();
        $stmt->close();
        
        // Update the 'updated' table and set period = 1
        // $stmt2 = $con->prepare("UPDATE `updated` SET period = 1");
        // $stmt2->execute();
        // $stmt2->close();
    }
}

$con->close();
header("Location: overview.php");
exit();
