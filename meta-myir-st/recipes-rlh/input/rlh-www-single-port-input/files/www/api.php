<?php 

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

// get current values for page
$sql2 = "SELECT * FROM input";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array[] = $row2;
}

// Ensure that the result array has the required number of inputs
$data = [
    "device" => "RLH Input Sensor",
    "input-1" => isset($result_array[0]['status']) ? $result_array[0]['status'] : null,
    "input-2" => isset($result_array[1]['status']) ? $result_array[1]['status'] : null,
    "input-3" => isset($result_array[2]['status']) ? $result_array[2]['status'] : null,
    "input-4" => isset($result_array[3]['status']) ? $result_array[3]['status'] : null,
    "input-5" => isset($result_array[4]['status']) ? $result_array[4]['status'] : null,
    "input-6" => isset($result_array[5]['status']) ? $result_array[5]['status'] : null,
    "input-7" => isset($result_array[6]['status']) ? $result_array[6]['status'] : null,
    "input-8" => isset($result_array[7]['status']) ? $result_array[7]['status'] : null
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


