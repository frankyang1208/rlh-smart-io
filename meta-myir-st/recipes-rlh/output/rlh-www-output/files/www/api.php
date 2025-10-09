<?php
require '_assets/includes/db-connection-include.php'; 
header('Content-Type: application/json');

// Database connection
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    http_response_code(500);
    echo json_encode(["error" => "Database connection failed"]);
    exit();
}

// Fetch API configuration
$apiRes = $con->query("SELECT key_token, rest_api FROM web LIMIT 1");
if (!$apiRes || !$row = $apiRes->fetch_assoc()) {
    http_response_code(500);
    echo json_encode(["error" => "API configuration not found"]);
    exit();
}

$API_KEY = $row['key_token'];
$REST_ENABLED = (int)$row['rest_api'];

// Check if REST API is enabled
if ($REST_ENABLED === 0) {
    http_response_code(403);
    echo json_encode(["error" => "REST API is disabled"]);
    exit();
}

// Authentication
$headers = getallheaders();
if (!isset($headers['Authorization']) || $headers['Authorization'] !== "Bearer $API_KEY") {
    http_response_code(401);
    echo json_encode(["error" => "Unauthorized"]);
    exit();
}

// Get request path and method
$method = $_SERVER['REQUEST_METHOD'];

// Handle help request
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

$requestUri = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
$path = trim($requestUri, '/');

// RESTful routing based on path - ONLY RELAYS REMAIN (8 relays)
switch (true) {
    case $path === 'relays':
        handleRelays($method);
        break;
    case preg_match('/^relays\/(\d+)$/', $path, $matches):
        handleSpecificRelay($method, $matches[1]);
        break;
    case $path === 'status':
        handleStatus($method);
        break;
    case $path === '':
        // Root endpoint - show help
        if ($method === 'GET') {
            showHelp();
        } else {
            http_response_code(405);
            echo json_encode(["error" => "Method not allowed"]);
        }
        break;
    default:
        http_response_code(404);
        echo json_encode(["error" => "Endpoint not found", "available_endpoints" => [
            "GET /",
            "GET /relays",
            "GET /relays/{id}",
            "PUT /relays/{id}",
            "POST /relays",
            "GET /status",
            "GET /?help"
        ]]);
        break;
}

function handleRelays($method) {
    global $con;
    
    switch ($method) {
        case 'GET':
            $result = $con->query("SELECT * FROM output ORDER BY id LIMIT 8");
            $relays = [];
            
            while ($row = $result->fetch_assoc()) {
                $relayNumber = $row['id'] + 1;
                $relays[] = [
                    "id" => $relayNumber,
                    "name" => "Relay-$relayNumber",
                    "status" => $row['status'] ? "ON" : "OFF"
                ];
            }
            
            echo json_encode(["relays" => $relays]);
            break;
            
        case 'POST':
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!is_array($input)) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid JSON data"]);
                return;
            }
            
            $results = [];
            foreach ($input as $relay => $status) {
                if (preg_match('/^Relay-(\d+)$/i', $relay, $matches)) {
                    $relayId = $matches[1];
                    $result = setRelayStatus($relayId - 1, $status);
                    $results[] = array_merge(["relay" => $relay], $result);
                } else {
                    $results[] = ["relay" => $relay, "error" => "Invalid relay name"];
                }
            }
            
            echo json_encode(["results" => $results]);
            break;
            
        default:
            http_response_code(405);
            echo json_encode(["error" => "Method not allowed"]);
            break;
    }
}

function handleSpecificRelay($method, $relayId) {
    $relayIndex = $relayId - 1;
    
    // Validate relay ID for 8 relays
    if ($relayId < 1 || $relayId > 8) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid relay ID. Must be between 1-8"]);
        return;
    }
    
    switch ($method) {
        case 'GET':
            global $con;
            $stmt = $con->prepare("SELECT status FROM output WHERE id = ?");
            $stmt->bind_param("i", $relayIndex);
            $stmt->execute();
            $result = $stmt->get_result();
            
            if ($result->num_rows === 0) {
                http_response_code(404);
                echo json_encode(["error" => "Relay not found"]);
                return;
            }
            
            $row = $result->fetch_assoc();
            echo json_encode([
                "id" => $relayId,
                "name" => "Relay-$relayId",
                "status" => $row['status'] ? "ON" : "OFF"
            ]);
            break;
            
        case 'PUT':
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!isset($input['status']) || !in_array(strtoupper($input['status']), ['ON', 'OFF'])) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid status. Use 'ON' or 'OFF'"]);
                return;
            }
            
            $result = setRelayStatus($relayIndex, $input['status']);
            echo json_encode(array_merge([
                "id" => $relayId,
                "name" => "Relay-$relayId"
            ], $result));
            break;
            
        default:
            http_response_code(405);
            echo json_encode(["error" => "Method not allowed"]);
            break;
    }
}

function handleStatus($method) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    global $con;
    
    // Get outputs only (8 relays, no inputs)
    $outputResult = $con->query("SELECT * FROM output ORDER BY id LIMIT 8");
    $outputs = [];
    while ($row = $outputResult->fetch_assoc()) {
        $outputNumber = $row['id'] + 1;
        $outputs["Relay-$outputNumber"] = $row['status'] ? "ON" : "OFF";
    }
    
    echo json_encode([
        "device" => "RLH Smart BiDi",
        "relays" => $outputs,
        "timestamp" => date('c')
    ]);
}

function setRelayStatus($relayIndex, $status) {
    global $con;
    
    $status = strtoupper($status);
    $statusValue = ($status === "ON") ? 1 : 0;
    
    // Updated commands array for 8 relays
    $commands = [
        0 => [ // Relay-1
            "ON" => ['sudo /usr/bin/gpio_write.sh PE0 1', 'sudo /usr/bin/gpio_write.sh PH4 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PE0 0', 'sudo /usr/bin/gpio_write.sh PH4 0']
        ],
        1 => [ // Relay-2
            "ON" => ['sudo /usr/bin/gpio_write.sh PD15 1', 'sudo /usr/bin/gpio_write.sh PD2  1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PD15 0', 'sudo /usr/bin/gpio_write.sh PD2  0']
        ],
        2 => [ // Relay-3
            "ON" => ['sudo /usr/bin/gpio_write.sh PI2 1', 'sudo /usr/bin/gpio_write.sh PD12 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PI2 0', 'sudo /usr/bin/gpio_write.sh PD12 0']
        ],
        3 => [ // Relay-4
            "ON" => ['sudo /usr/bin/gpio_write.sh PC13 1', 'sudo /usr/bin/gpio_write.sh PI0 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PC13 0', 'sudo /usr/bin/gpio_write.sh PI0 0']
        ],
        4 => [ // Relay-5 - ADD NEW RELAY COMMANDS HERE
            "ON" => ['sudo /usr/bin/gpio_write.sh PE10 1', 'sudo /usr/bin/gpio_write.sh PI7 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PE10 0', 'sudo /usr/bin/gpio_write.sh PI7 0']
        ],
        5 => [ // Relay-6 - ADD NEW RELAY COMMANDS HERE
            "ON" => ['sudo /usr/bin/gpio_write.sh PD14 1', 'sudo /usr/bin/gpio_write.sh PC8 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PD14 0', 'sudo /usr/bin/gpio_write.sh PC8 0']
        ],
        6 => [ // Relay-7 - ADD NEW RELAY COMMANDS HERE
            "ON" => ['sudo /usr/bin/gpio_write.sh PG7 1', 'sudo /usr/bin/gpio_write.sh PE8 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PG7 0', 'sudo /usr/bin/gpio_write.sh PE8 0']
        ],
        7 => [ // Relay-8 - ADD NEW RELAY COMMANDS HERE
            "ON" => ['sudo /usr/bin/gpio_write.sh PE11 1', 'sudo /usr/bin/gpio_write.sh PG12 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PE11 0', 'sudo /usr/bin/gpio_write.sh PG12 0']
        ]
    ];
    
    if (!isset($commands[$relayIndex]) || !isset($commands[$relayIndex][$status])) {
        return ["error" => "Invalid relay or status"];
    }
    
    foreach ($commands[$relayIndex][$status] as $cmd) {
        exec($cmd);
    }
    
    $stmt = $con->prepare("UPDATE output SET status = ? WHERE id = ?");
    $stmt->bind_param("ii", $statusValue, $relayIndex);
    $stmt->execute();
    
    $logText = "Relay " . ($relayIndex + 1) . " was set to $status via HTTP API";
    $logStmt = $con->prepare("INSERT INTO event_log (log_text) VALUES (?)");
    $logStmt->bind_param("s", $logText);
    $logStmt->execute();
    
    $con->query("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) AS temp)");
    
    return ["status" => $status, "message" => "Relay updated successfully"];
}

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'];
    
    echo json_encode([
        "api" => "RLH Smart BiDi Relay API",
        "version" => "1.0",
        "description" => "API for controlling 8 relays (input functionality removed)",
        "endpoints" => [
            "GET  /" => "This help message",
            "GET  /relays" => "Get all relays status (1-8)",
            "GET  /relays/{id}" => "Get specific relay status (1-8)",
            "PUT  /relays/{id}" => "Set specific relay status (1-8)",
            "POST /relays" => "Set multiple relays",
            "GET  /status" => "Get device status with relays"
        ],
        "authentication" => "Bearer token in Authorization header",
        "examples" => [
            "Get help" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/?help'",
            "Get all relays" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/relays'",
            "Get specific relay" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/relays/1'",
            "Set relay to ON" => "curl -X PUT -H 'Authorization: Bearer your-token' -H 'Content-Type: application/json' -d '{\"status\":\"ON\"}' '$baseUrl/relays/1'",
            
            "Set multiple relays" => [
                "description" => "Set multiple relays in a single POST request",
                "curl_example" => "curl -X POST -H 'Authorization: Bearer your-token' -H 'Content-Type: application/json' -d '{\"Relay-1\": \"ON\", \"Relay-2\": \"OFF\", \"Relay-3\": \"ON\", \"Relay-5\": \"OFF\"}' '$baseUrl/relays'",
                "javascript_example" => "fetch('$baseUrl/relays', {
  method: 'POST',
  headers: {
    'Authorization': 'Bearer your-token',
    'Content-Type': 'application/json'
  },
  body: JSON.stringify({
    'Relay-1': 'ON',
    'Relay-2': 'OFF', 
    'Relay-3': 'ON',
    'Relay-5': 'OFF'
  })
}).then(response => response.json()).then(console.log);"
            ],
            
            "Get device status" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/status'"
        ],
        "relay_specifications" => [
            "valid_relays" => ["Relay-1", "Relay-2", "Relay-3", "Relay-4", "Relay-5", "Relay-6", "Relay-7", "Relay-8"],
            "total_relays" => 8,
            "valid_states" => ["ON", "OFF", "on", "off", "On", "Off"],
            "notes" => "Relay names are case-sensitive. States are case-insensitive."
        ],
        "common_scenarios" => [
            "turn_on_all_relays" => "{\"Relay-1\": \"ON\", \"Relay-2\": \"ON\", \"Relay-3\": \"ON\", \"Relay-4\": \"ON\", \"Relay-5\": \"ON\", \"Relay-6\": \"ON\", \"Relay-7\": \"ON\", \"Relay-8\": \"ON\"}",
            "turn_off_all_relays" => "{\"Relay-1\": \"OFF\", \"Relay-2\": \"OFF\", \"Relay-3\": \"OFF\", \"Relay-4\": \"OFF\", \"Relay-5\": \"OFF\", \"Relay-6\": \"OFF\", \"Relay-7\": \"OFF\", \"Relay-8\": \"OFF\"}",
            "alternate_relays" => "{\"Relay-1\": \"ON\", \"Relay-2\": \"OFF\", \"Relay-3\": \"ON\", \"Relay-4\": \"OFF\", \"Relay-5\": \"ON\", \"Relay-6\": \"OFF\", \"Relay-7\": \"ON\", \"Relay-8\": \"OFF\"}",
            "first_four_on" => "{\"Relay-1\": \"ON\", \"Relay-2\": \"ON\", \"Relay-3\": \"ON\", \"Relay-4\": \"ON\"}"
        ],
        "troubleshooting" => [
            "check_authentication" => "Verify Bearer token is correct",
            "check_content_type" => "Ensure Content-Type: application/json header is set",
            "check_json_format" => "Verify JSON is properly formatted",
            "check_relay_names" => "Use exact relay names: Relay-1 through Relay-8",
            "check_api_status" => "Ensure REST API is enabled in database",
            "note" => "Input functionality has been removed. Only relay control is available."
        ]
    ]);
}

$con->close();
?>




