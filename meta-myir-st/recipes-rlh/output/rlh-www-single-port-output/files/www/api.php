<?php
//How to Use the API:
//  1.  GET Request:
//      Endpoint: /api.php
//      Purpose: Retrieve the current status of relays.
//      Example Request:
//         curl -X GET "http://device_ip/api.php"
//      Response: JSON object with the current status of all relays:
//          {
//            "device": "RLH Relay Output",
//            "Relay-1": "ON",
//            "Relay-2": "OFF",
//            ...
//          }
//      Optional Query Parameters:
//         key: Retrieve the status of a specific relay.
//         Example:  curl -X GET "http://device_ip/api.php?key=Relay-1"
//         Response:
//            {
//              "key": "Relay-1",
//              "value": "ON"
//            }
//   2. POST Request:
//      Endpoint: /your-api.php
//      Purpose: Set the status of relays (turn them ON or OFF).
//      Example Request: (turn Relay-1 ON, Relay-2 OFF)
//             curl -X POST "http://your-server/your-api.php" \
//                 -H "Content-Type: application/json" \
//                 -d '{"Relay-1": "ON", "Relay-2": "OFF"}'
//      Response: JSON object showing success or errors:
//      {
//        "success": [
//          {"key": "Relay-1", "value": "ON"},
//          {"key": "Relay-2", "value": "OFF"}
//        ],
//        "errors": []
//      }
?>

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
$sql2 = "SELECT * FROM output";
$results2 = mysqli_query($con, $sql2);

// place column data in an array
$result_array = array();
while( $row2 = mysqli_fetch_array($results2)) {
    $result_array[] = $row2;
}

// Ensure that the result array has the required number of inputs
$data = [
    "device" => "RLH Relay Output",
    "Relay-1" => isset($result_array[0]['status']) ? $result_array[0]['status'] : null,
    "Relay-2" => isset($result_array[1]['status']) ? $result_array[1]['status'] : null,
    "Relay-3" => isset($result_array[2]['status']) ? $result_array[2]['status'] : null,
    "Relay-4" => isset($result_array[3]['status']) ? $result_array[3]['status'] : null,
    "Relay-5" => isset($result_array[4]['status']) ? $result_array[4]['status'] : null,
    "Relay-6" => isset($result_array[5]['status']) ? $result_array[5]['status'] : null,
    "Relay-7" => isset($result_array[6]['status']) ? $result_array[6]['status'] : null,
    "Relay-8" => isset($result_array[7]['status']) ? $result_array[7]['status'] : null
];

// Handle the HTTP method
$method = $_SERVER['REQUEST_METHOD'];

switch ($method) {
    case 'GET':
        handleGet($data); // Handle GET request (fetch relay statuses)
        break;

    case 'POST':
        handlePost();  // Handle POST request (update relay statuses)
        break;

    default:
        // If the method is not GET or POST, return a "Method Not Allowed" error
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
    global $con; 
    $input = json_decode(file_get_contents('php://input'), true);

    if (!is_array($input)) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid data format, expected JSON object"]);
        return;
    }

    $commands = [
        "Relay-1" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PE0/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PH4/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PE0/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PH4/value"'
            ]
        ],
        "Relay-2" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PD15/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PD2/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PD15/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PD2/value"'
            ]
        ],
        "Relay-3" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PI2/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PD12/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PI2/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PD12/value"'
            ]
        ],
        "Relay-4" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PC13/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PI0/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PC13/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PI0/value"'
            ]
        ],
        "Relay-5" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PE10/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PI7/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PE10/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PI7/value"'
            ]
        ],
        "Relay-6" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PD14/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PC8/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PD14/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PC8/value"'
            ]
        ],
        "Relay-7" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PG7/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PE8/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PG7/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PE8/value"'
            ]
        ],
        "Relay-8" => [
            "ON" => [
                'sudo sh -c "echo 1 > /sys/class/gpio/PE11/value"',
                'sudo sh -c "echo 1 > /sys/class/gpio/PG12/value"'
            ],
            "OFF" => [
                'sudo sh -c "echo 0 > /sys/class/gpio/PE11/value"',
                'sudo sh -c "echo 0 > /sys/class/gpio/PG12/value"'
            ]
        ]
    ];

    $success = [];
    $errors = [];

    foreach ($input as $key => $value) {
        $value = strtoupper($value); // normalize value to upper case

        if (isset($commands[$key]) && isset($commands[$key][$value])) {
            foreach ($commands[$key][$value] as $cmd) {
                exec($cmd);
            }
            
            // Now update the database output table
            // Extract relay number from "Relay-1" (means id=0)
            $relayIndex = intval(str_replace('Relay-', '', $key)) - 1;

            $status = ($value === "ON") ? 1 : 0;

            $updateQuery = "UPDATE output SET status = $status WHERE id = $relayIndex";
            mysqli_query($con, $updateQuery);
            
            $updateQuery = "UPDATE output SET status = $status WHERE id = $relayIndex";
            mysqli_query($con, $updateQuery);
            
            mysqli_query($con, "DELETE FROM event_log WHERE id IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id ASC LIMIT 1 OFFSET 149) AS t)");
            
            // --- ADD event_log handling here ---

            $logText = "Relay " . ($relayIndex + 1) . " was triggered via HTTP API";
            $stmt = mysqli_prepare($con, "INSERT INTO event_log (log_text) VALUES (?)");
            mysqli_stmt_bind_param($stmt, "s", $logText);
            mysqli_stmt_execute($stmt);
            mysqli_stmt_close($stmt);

            // --- Done adding event_log handling ---
            
            $success[] = ["key" => $key, "value" => $value];
        } else {
            $errors[] = ["key" => $key, "error" => "Invalid relay key or value"];
        }
    }

    if (empty($errors)) {
        http_response_code(200);
    } else {
        http_response_code(207); // 207 = Multi-Status (partial success)
    }

    echo json_encode([
        "success" => $success,
        "errors" => $errors
    ]);
}

$con->close(); 
?>




