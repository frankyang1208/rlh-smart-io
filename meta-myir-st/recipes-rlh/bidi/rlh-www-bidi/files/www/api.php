<?php
error_reporting(E_ALL);
ini_set('display_errors', 1);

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

// Authentication - ALL endpoints require Authorization header
$headers = getallheaders();
if (!isset($headers['Authorization']) || $headers['Authorization'] !== "Bearer $API_KEY") {
    http_response_code(401);
    echo json_encode(["error" => "Unauthorized"]);
    exit();
}

// Get request path and method
$method = $_SERVER['REQUEST_METHOD'];
$requestUri = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
$path = trim($requestUri, '/');

// Remove any prefix like "api.php/" from the path
if (strpos($path, 'api.php') === 0) {
    $path = substr($path, 7);
}
$path = trim($path, '/');

// Handle CLE message ingestion (any POST request with JSON)
if ($method === 'POST' && ($path === 'cle')) {
    handleCleMessage($con);
    exit();
}

// Handle help request - SUPPORT BOTH /help AND /api.php/help
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

// Explicit help endpoint - NOW WORKS WITH /help
if ($method === 'GET' && $path === 'help') {
    showHelp();
    exit();
}

// RESTful routing based on path - RELAYS (4) + INPUTS (4) + STATUS + CLE
switch (true) {
    case $path === 'relays':
        handleRelays($method);
        break;
    case preg_match('/^relays\/(\d+)$/', $path, $matches):
        handleSpecificRelay($method, $matches[1]);
        break;
    case $path === 'inputs':
        handleInputs($method);
        break;
    case preg_match('/^inputs\/(\d+)$/', $path, $matches):
        handleSpecificInput($method, $matches[1]);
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
        // If it's a GET request to unknown path, return 404
        if ($method === 'GET') {
            http_response_code(404);
            echo json_encode(["error" => "Endpoint not found", "available_endpoints" => [
                "GET /",
                "GET /help",
                "GET /relays",
                "GET /relays/{id}",
                "PUT /relays/{id}",
                "POST /relays",
                "GET /inputs",
                "GET /inputs/{id}",
                "GET /status",
                "POST /cle",
                "GET /?help"
            ]]);
        } else {
            // For POST requests that didn't match above
            http_response_code(404);
            echo json_encode(["error" => "Endpoint not found", "available_endpoints" => [
                "POST /relays",
                "POST /cle"
            ]]);
        }
        break;
}

/**
 * Handle incoming JSON messages and save to cle_incoming_messages table
 */
function handleCleMessage($con) {
    // Get raw input
    $raw_input = file_get_contents('php://input');
    
    // Check if payload is empty
    if (empty($raw_input)) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Empty payload. Please provide valid JSON data."
        ]);
        return;
    }
    
    // Check payload size (limit to 1KB)
    $MAX_PAYLOAD_SIZE = 1024; // 1KB
    if (strlen($raw_input) > $MAX_PAYLOAD_SIZE) {
        http_response_code(413);
        echo json_encode([
            "success" => false,
            "error" => "Payload too large. Maximum size is 1KB."
        ]);
        return;
    }
    
    // Try to parse JSON to validate it's valid JSON
    $json_data = json_decode($raw_input, true);
    
    if ($json_data === null && json_last_error() !== JSON_ERROR_NONE) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Invalid JSON format: " . json_last_error_msg(),
            "received_preview" => substr($raw_input, 0, 200) . (strlen($raw_input) > 200 ? "..." : "")
        ]);
        return;
    }
    
    // Save to database with protocol = "rest-api"
    $save_result = saveIncomingMessage($con, $raw_input);
    
    if ($save_result['success']) {
        http_response_code(201);
        echo json_encode([
            "success" => true,
            "message" => "JSON message saved to CLE successfully",
            "message_id" => $save_result['message_id'],
            "protocol" => "rest-api",
            "timestamp" => date('Y-m-d H:i:s')
        ]);
    } else {
        http_response_code(500);
        echo json_encode([
            "success" => false,
            "error" => "Failed to save message: " . $save_result['error']
        ]);
    }
}

/**
 * Save incoming message to cle_incoming_messages table
 */
function saveIncomingMessage($con, $payload) {
    $max_payload_size = 1024; // 1KB in bytes
    $payload_size = strlen($payload);
    
    if ($payload_size > $max_payload_size) {
        return [
            "success" => false,
            "error" => "Payload size exceeds maximum limit of 1KB (current: " . $payload_size . " bytes)",
            "payload_size" => $payload_size,
            "max_size" => $max_payload_size
        ];
    }
    
    json_decode($payload);
    if (json_last_error() !== JSON_ERROR_NONE) {
        return [
            "success" => false,
            "error" => "Invalid JSON payload: " . json_last_error_msg()
        ];
    }
    
    $escaped_payload = mysqli_real_escape_string($con, $payload);
    $protocol = "rest-api";
    $escaped_protocol = mysqli_real_escape_string($con, $protocol);
    
    // Check for duplicates (within last 10 seconds)
    $check_query = "SELECT id, processed FROM cle_incoming_messages 
                    WHERE protocol = '$escaped_protocol' 
                    AND payload = '$escaped_payload' ";
    
    $check_result = mysqli_query($con, $check_query);
    
    if ($check_result && mysqli_num_rows($check_result) > 0) {
        $row = mysqli_fetch_assoc($check_result);
        $message_id = $row['id'];
        $processed  = (int)$row['processed'];
        
        // If the existing message was already processed (processed = 1),
        // reset it: update timestamp AND set processed = 0 so CLE picks it up again
        if ($processed === 1) {
            $update_query = "UPDATE cle_incoming_messages 
                            SET received_at = NOW(), processed = 0 
                            WHERE id = $message_id";
        } else {
            // Otherwise just refresh the timestamp (keep processed = 0)
            $update_query = "UPDATE cle_incoming_messages 
                            SET received_at = NOW() 
                            WHERE id = $message_id";
        }
        
        if (mysqli_query($con, $update_query)) {
            return [
                "success" => true,
                "message_id" => $message_id,
                "duplicate" => true,
                "processed_reset" => ($processed === 1),
                "payload_size" => $payload_size,
                "max_size" => $max_payload_size
            ];
        }
    }
    
    // Insert new message
    $insert_query = "INSERT INTO cle_incoming_messages 
                    (protocol, payload, processed, received_at) 
                    VALUES ('$escaped_protocol', '$escaped_payload', 0, NOW())";
    
    if (mysqli_query($con, $insert_query)) {
        $message_id = mysqli_insert_id($con);
        
        // Keep only last 30 messages
        $cleanup_query = "DELETE FROM cle_incoming_messages 
                         WHERE id NOT IN (
                             SELECT id FROM (
                                 SELECT id FROM cle_incoming_messages 
                                 ORDER BY received_at DESC 
                                 LIMIT 30
                             ) AS temp
                         )";
        mysqli_query($con, $cleanup_query);
        
        return [
            "success" => true,
            "message_id" => $message_id,
            "duplicate" => false,
            "max_size" => $max_payload_size
        ];
    }
    
    return [
        "success" => false,
        "error" => mysqli_error($con)
    ];
}

/* ============================================================
   RELAY HANDLERS (4 relays)
   ============================================================ */

function handleRelays($method) {
    global $con;
    
    switch ($method) {
        case 'GET':
            $result = $con->query("SELECT * FROM output ORDER BY id LIMIT 4");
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
    
    // Validate relay ID for 4 relays
    if ($relayId < 1 || $relayId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid relay ID. Must be between 1-4"]);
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

/**
 * Helper function to check if a relay is API-controllable (control = 2)
 */
function isRelayApiControllable($relayIndex) {
    global $con;
    $stmt = $con->prepare("SELECT control FROM output WHERE id = ?");
    $stmt->bind_param("i", $relayIndex);
    $stmt->execute();
    $result = $stmt->get_result();
    if ($row = $result->fetch_assoc()) {
        return (int)$row['control'] === 2;
    }
    return false;
}

function setRelayStatus($relayIndex, $status) {
    global $con;
    
    // Check control again as a safety layer
    if (!isRelayApiControllable($relayIndex)) {
        return ["error" => "Output Relay is not configured for REST API control."];
    }
    
    $status = strtoupper($status);
    $statusValue = ($status === "ON") ? 1 : 0;
    
    // Commands array for 4 relays
    $commands = [
        0 => [ // Relay-1
            "ON" => ['sudo /usr/bin/gpio_write.sh PE10 1', 'sudo /usr/bin/gpio_write.sh PD12 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PE10 0', 'sudo /usr/bin/gpio_write.sh PD12 0']
        ],
        1 => [ // Relay-2
            "ON" => ['sudo /usr/bin/gpio_write.sh PD14 1', 'sudo /usr/bin/gpio_write.sh PE8  1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PD14 0', 'sudo /usr/bin/gpio_write.sh PE8  0']
        ],
        2 => [ // Relay-3
            "ON" => ['sudo /usr/bin/gpio_write.sh PG7 1', 'sudo /usr/bin/gpio_write.sh PI0 1'],
            "OFF" => ['sudo /usr/bin/gpio_write.sh PG7 0', 'sudo /usr/bin/gpio_write.sh PI0 0']
        ],
        3 => [ // Relay-4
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
    
    $logText = "Output Relay " . ($relayIndex + 1) . " was set to $status via HTTP API";
    $logStmt = $con->prepare("INSERT INTO event_log (log_text) VALUES (?)");
    $logStmt->bind_param("s", $logText);
    $logStmt->execute();
    
    $con->query("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) AS temp)");
    
    return ["status" => $status, "message" => "Relay updated successfully"];
}

/* ============================================================
   INPUT HANDLERS (4 inputs)
   ============================================================ */

function handleInputs($method) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    global $con;
    $result = $con->query("SELECT * FROM input ORDER BY id LIMIT 4");
    $inputs = [];
    
    while ($row = $result->fetch_assoc()) {
        $inputNumber = $row['id'] + 1;
        $inputs[] = [
            "id" => $inputNumber,
            "name" => "Input-$inputNumber",
            "status" => $row['status'] ? "ON" : "OFF"
        ];
    }
    
    echo json_encode(["inputs" => $inputs]);
}

function handleSpecificInput($method, $inputId) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    if ($inputId < 1 || $inputId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid input ID. Must be between 1-4"]);
        return;
    }
    
    $inputIndex = $inputId - 1;
    global $con;
    
    $stmt = $con->prepare("SELECT status FROM input WHERE id = ?");
    $stmt->bind_param("i", $inputIndex);
    $stmt->execute();
    $result = $stmt->get_result();
    
    if ($result->num_rows === 0) {
        http_response_code(404);
        echo json_encode(["error" => "Input not found"]);
        return;
    }
    
    $row = $result->fetch_assoc();
    echo json_encode([
        "id" => $inputId,
        "name" => "Input-$inputId",
        "status" => $row['status'] ? "ON" : "OFF"
    ]);
}

/* ============================================================
   STATUS HANDLER (relays + inputs)
   ============================================================ */

function handleStatus($method) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    global $con;
    
    // Get inputs (4)
    $inputResult = $con->query("SELECT * FROM input ORDER BY id LIMIT 4");
    $inputs = [];
    while ($row = $inputResult->fetch_assoc()) {
        $inputNumber = $row['id'] + 1;
        $inputs["Input-$inputNumber"] = $row['status'] ? "ON" : "OFF";
    }
    
    // Get outputs/relays (4)
    $outputResult = $con->query("SELECT * FROM output ORDER BY id LIMIT 4");
    $outputs = [];
    while ($row = $outputResult->fetch_assoc()) {
        $outputNumber = $row['id'] + 1;
        $outputs["Relay-$outputNumber"] = $row['status'] ? "ON" : "OFF";
    }
    
    echo json_encode([
        "device" => "RLH Smart BiDi",
        "inputs" => $inputs,
        "relays" => $outputs,
        "timestamp" => date('c')
    ]);
}

/* ============================================================
   HELP
   ============================================================ */

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'] . rtrim(dirname($_SERVER['SCRIPT_NAME']), '/');
    
    echo json_encode([
        "api" => "RLH Smart BiDi REST API",
        "version" => "2.0",
        "description" => "API for relay control (4), input reading (4), device status, and CLE JSON message ingestion",
        
        "authentication" => [
            "description" => "Bearer token authentication required for all endpoints",
            "header" => "Authorization: Bearer YOUR_API_TOKEN",
            "token_location" => "web.key_token table or System → Web → HTTP/HTTPS in web interface"
        ],
        
        "endpoints" => [
            [
                "method" => "GET",
                "path" => "/",
                "description" => "This help message"
            ],
            [
                "method" => "GET",
                "path" => "/help",
                "description" => "This help message"
            ],
            [
                "method" => "GET",
                "path" => "/relays",
                "description" => "Get all relays status (1-4)"
            ],
            [
                "method" => "GET",
                "path" => "/relays/{id}",
                "description" => "Get specific relay status (1-4)"
            ],
            [
                "method" => "PUT",
                "path" => "/relays/{id}",
                "description" => "Set specific relay status (1-4)"
            ],
            [
                "method" => "POST",
                "path" => "/relays",
                "description" => "Set multiple relays at once"
            ],
            [
                "method" => "GET",
                "path" => "/inputs",
                "description" => "Get all inputs status (1-4)"
            ],
            [
                "method" => "GET",
                "path" => "/inputs/{id}",
                "description" => "Get specific input status (1-4)"
            ],
            [
                "method" => "GET",
                "path" => "/status",
                "description" => "Get complete device status (relays + inputs)"
            ],
            [
                "method" => "POST",
                "path" => "/cle",
                "description" => "Send JSON message to CLE engine (requires Bearer token)"
            ]
        ],
        
        "relay_api" => [
            "description" => "Control and monitor 4 relays",
            "valid_relays" => ["Relay-1", "Relay-2", "Relay-3", "Relay-4"],
            "valid_states" => ["ON", "OFF"],
            "examples" => [
                [
                    "action" => "Get Relay 1 Status",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/relays/1\"",
                    "response" => [
                        "id" => "1",
                        "name" => "Relay-1",
                        "status" => "OFF"
                    ]
                ],
                [
                    "action" => "Get All Relays",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/relays\"",
                    "response" => [
                        "relays" => [
                            ["id" => "1", "name" => "Relay-1", "status" => "OFF"],
                            ["id" => "2", "name" => "Relay-2", "status" => "ON"]
                        ]
                    ]
                ],
                [
                    "action" => "Turn Relay 1 ON",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"ON\"}' \"$baseUrl/relays/1\"",
                    "response" => [
                        "id" => "1",
                        "name" => "Relay-1",
                        "status" => "ON",
                        "message" => "Relay updated successfully"
                    ]
                ],
                [
                    "action" => "Turn Relay 1 OFF",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"OFF\"}' \"$baseUrl/relays/1\""
                ],
                [
                    "action" => "Set Multiple Relays",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"Relay-1\":\"ON\",\"Relay-2\":\"OFF\",\"Relay-3\":\"ON\"}' \"$baseUrl/relays\""
                ]
            ]
        ],
        
        "input_api" => [
            "description" => "Read 4 input statuses (read-only)",
            "valid_inputs" => ["Input-1", "Input-2", "Input-3", "Input-4"],
            "status_values" => ["ON", "OFF"],
            "examples" => [
                [
                    "action" => "Get All Inputs",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/inputs\"",
                    "response" => [
                        "inputs" => [
                            ["id" => "1", "name" => "Input-1", "status" => "OFF"],
                            ["id" => "2", "name" => "Input-2", "status" => "ON"]
                        ]
                    ]
                ],
                [
                    "action" => "Get Specific Input",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/inputs/1\"",
                    "response" => [
                        "id" => "1",
                        "name" => "Input-1",
                        "status" => "OFF"
                    ]
                ]
            ]
        ],
        
        "status_api" => [
            "description" => "Get complete device status including all relays and inputs",
            "endpoint" => "GET /status",
            "example" => [
                "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/status\"",
                "response" => [
                    "device" => "RLH Smart BiDi",
                    "inputs" => [
                        "Input-1" => "OFF",
                        "Input-2" => "ON",
                        "Input-3" => "OFF",
                        "Input-4" => "ON"
                    ],
                    "relays" => [
                        "Relay-1" => "OFF",
                        "Relay-2" => "ON",
                        "Relay-3" => "OFF",
                        "Relay-4" => "OFF"
                    ],
                    "timestamp" => "2026-06-10T14:40:00+00:00"
                ]
            ]
        ],
        
        "cle_ingestion_api" => [
            "description" => "Send any valid JSON to be stored in cle_incoming_messages table for processing by the Conditional Logic Engine (CLE)",
            "endpoint" => "POST /cle",
            "content_type" => "application/json",
            "authentication" => "Bearer token required",
            "max_payload_size" => "1KB (1024 bytes)",
            "examples" => [
                [
                    "description" => "Send Temperature/Humidity Data",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"temperature\":23.5,\"humidity\":65}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send Motion Detection Event",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"motion\":true,\"location\":\"front_door\"}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send Alarm Event",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"alarm\":true,\"zone\":\"warehouse\"}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send GPIO Control Format",
                    "command" => "curl -i -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"from\":\"192.168.1.100\",\"status\":\"10101010\",\"mask\":\"11111111\"}' \"$baseUrl/cle\""
                ]
            ],
            "success_response" => [
                "success" => true,
                "message" => "JSON message saved to CLE successfully",
                "message_id" => 123,
                "protocol" => "rest-api",
                "payload_size" => 34,
                "timestamp" => "2026-06-10 14:40:00"
            ],
            "error_responses" => [
                [
                    "code" => 400,
                    "description" => "Empty payload or invalid JSON",
                    "example" => [
                        "success" => false,
                        "error" => "Invalid JSON format: Syntax error"
                    ]
                ],
                [
                    "code" => 401,
                    "description" => "Unauthorized - Missing or invalid token",
                    "example" => [
                        "success" => false,
                        "error" => "Unauthorized"
                    ]
                ],
                [
                    "code" => 413,
                    "description" => "Payload too large (max 1KB)",
                    "example" => [
                        "success" => false,
                        "error" => "Payload too large. Maximum size is 1KB."
                    ]
                ]
            ]
        ],
        
        "verify_cle_messages" => [
            "description" => "Check stored messages in database",
            "sql_queries" => [
                [
                    "description" => "View recently received messages",
                    "sql" => "SELECT id, protocol, payload, processed, received_at FROM cle_incoming_messages ORDER BY id DESC LIMIT 20;"
                ],
                [
                    "description" => "Check unprocessed messages",
                    "sql" => "SELECT COUNT(*) FROM cle_incoming_messages WHERE processed = 0;"
                ],
                [
                    "description" => "View messages from last hour",
                    "sql" => "SELECT * FROM cle_incoming_messages WHERE received_at > DATE_SUB(NOW(), INTERVAL 1 HOUR) ORDER BY received_at DESC;"
                ]
            ],
            "processed_field" => [
                "0" => "Waiting for CLE processing",
                "1" => "Processed by CLE engine"
            ]
        ],
        
        "quick_start" => [
            "description" => "Quick test commands (replace YOUR_DEVICE_IP and YOUR_API_TOKEN)",
            "commands" => [
                "Get help" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/help",
                "Get relay status" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/relays/1",
                "Turn relay ON" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"ON\"}' http://YOUR_DEVICE_IP/relays/1",
                "Get all inputs" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/inputs",
                "Get device status" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/status",
                "Send test JSON" => "curl -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"test\":true,\"value\":123}' http://YOUR_DEVICE_IP/cle"
            ]
        ]
    ]);
}

$con->close();
?>