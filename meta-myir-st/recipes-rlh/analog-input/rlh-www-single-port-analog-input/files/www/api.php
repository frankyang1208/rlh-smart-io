<?php
/*
Step 1: Log in with the correct username and password
curl -c cookies.txt -X POST http://<device_ip>/_assets/login/authenticate.php -d "username=admin&password=admin"

Step 2: Access the API using the saved cookie
curl -b cookies.txt http://<device_ip>/api.php
curl -b cookies.txt -X GET "http://<device_ip>/api.php?key=analog-input-1"
*/

error_reporting(E_ALL);
ini_set('display_errors', 1);
require '_assets/includes/db-connection-include.php'; 
session_start();

// For API, return JSON error instead of redirect
if (!isset($_SESSION['loggedin'])) {
    http_response_code(401); // Unauthorized
    echo json_encode(["error" => "Authentication required. Please log in."]);
    exit();
}

// Optional: Block guest user (id == 2) from API access
if ($_SESSION['id'] == 2) {
    http_response_code(403); // Forbidden
    echo json_encode(["error" => "Guest access is not allowed for API endpoints."]);
    exit();
}

header('Content-Type: application/json');


// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

$device_sql = "SELECT device_type FROM device;";
$device_result = mysqli_query($con, $device_sql);
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'];

$sql2 = "SELECT * FROM analog_input LIMIT 4";
$results2 = mysqli_query($con, $sql2);

$dec = [];
// place column data in an array
while( $row2 = mysqli_fetch_array($results2)) {
    $entry = $row2;
    $val = 0;
    if ($device_type == 0) { // 4–20mA
        if ($entry['calibration'] == 1) {
            $val = 16 * ($entry['real_value'] - $entry['cali_min']) / ($entry['cali_max'] - $entry['cali_min']);
        } else {
            $val = 20 * $entry['real_value'] / 0x7FFF;
        }
        $dec[] = round($val, 3) . " mA";
    } else if ($device_type == 1) { // 0–10V
        if ($entry['calibration'] == 1) {
            $val = 10 * 16 * ($entry['real_value'] - $entry['cali_min']) / ($entry['cali_max'] - $entry['cali_min']);
        } else {
            $val = 10 * $entry['real_value'] / 0x7FFF;
        }
        $dec[] = round($val, 3) . " V";
    }
}

// Ensure that the result array has the required number of inputs
$data = [
    "device" => "RLH Analog Input",
    "analog-input-1" => $dec[0],
    "analog-input-2" => $dec[1],
    "analog-input-3" => $dec[2],
    "analog-input-4" => $dec[3]
];

// Handle the HTTP method
$method = $_SERVER['REQUEST_METHOD'];

switch ($method) {
    case 'GET':
        handleGet($data);
        break;

    case 'POST':
        handlePost();
        break;

    default:
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        break;
}

// GET Method handler
function handleGet($data) {
    if (isset($_GET['key'])) {
        $key = $_GET['key'];
        if (array_key_exists($key, $data)) {
            echo json_encode(["key" => $key, "value" => $data[$key]]);
        } else {
            http_response_code(404);
            echo json_encode(["error" => "Key not found"]);
        }
    } else {
        // Return all data as default if no specific key is requested
        echo json_encode($data);
    }
}

// POST Method handler (SET data)
function handlePost() {
    $input = json_decode(file_get_contents('php://input'), true);

    if (isset($input['key']) && isset($input['value'])) {
        $key = $input['key'];
        $value = $input['value'];
        // Normally, you'd save this to a database or similar
        // Here we just simulate a successful save
        http_response_code(200);
        echo json_encode(["message" => "Data set successfully", "key" => $key, "value" => $value]);
    } else {
        http_response_code(400);
        echo json_encode(["error" => "Invalid data"]);
    }
}

$con->close(); 
?>


