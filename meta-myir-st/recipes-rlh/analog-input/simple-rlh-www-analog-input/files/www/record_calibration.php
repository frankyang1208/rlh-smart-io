<?php
require '_assets/includes/db-connection-include.php';

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Check if required POST parameters are set
if (isset($_POST['real_time_value'], $_POST['threshold_type'], $_POST['id'])) {
    $realTimeValue = trim($_POST['real_time_value']);
    $thresholdType = $_POST['threshold_type'];
    $id = (int)$_POST['id']; // Ensure id is numeric

    // Normalize and validate hex string
    $hexValue = strtolower($realTimeValue);
    if (strpos($hexValue, '0x') === 0) {
        $hexValue = substr($hexValue, 2);
    }

    if (!ctype_xdigit($hexValue)) {
        echo "Error: Invalid hexadecimal value.";
        mysqli_close($con);
        exit;
    }

    // Convert to decimal
    $decimalValue = hexdec($hexValue);

    // Choose the column to update
    if ($thresholdType === 'threshold_low') {
        $column = 'cali_min';
    } elseif ($thresholdType === 'threshold_high') {
        $column = 'cali_max';
    } else {
        echo "Error: Unsupported threshold type.";
        mysqli_close($con);
        exit;
    }

    // Execute the update
    $query = "UPDATE analog_input SET $column = $decimalValue WHERE id = $id";
    if (mysqli_query($con, $query)) {
        echo "Calibration value for $column updated successfully.";
    } else {
        echo "Error: " . mysqli_error($con);
    }
} else {
    echo "Error: Missing required parameters.";
}

mysqli_close($con);
?>
