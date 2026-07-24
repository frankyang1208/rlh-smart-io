<?php
/**
 * ============================================================================
 * RLH Smart BiDi REST API
 * ============================================================================
 *
 * This API provides:
 *
 * 1. Relay monitoring and control
 * 2. Device status information
 * 3. CLE (Conditional Logic Engine) JSON message ingestion
 *
 *
 * ----------------------------------------------------------------------------
 * AUTHENTICATION
 * ----------------------------------------------------------------------------
 *
 * Step 1 - Login and save session cookie
 *
 *   curl -c cookies.txt \
 *        -X POST \
 *        http://YOUR_DEVICE_IP/_assets/login/authenticate.php \
 *        -d "username=admin&password=admin"
 *
 * Step 2 - Obtain API Token from database
 *
 *   SELECT key_token FROM web LIMIT 1;
 *
 * Step 3 - Access REST API with cookie and token
 *
 *   curl -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        http://YOUR_DEVICE_IP/relays/1
 *
 *
 * ----------------------------------------------------------------------------
 * RELAY API
 * ----------------------------------------------------------------------------
 *
 * Get Relay 1 Status
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -X GET \
 *        "http://YOUR_DEVICE_IP/relays/1"
 *
 * Example Response:
 *   {
 *     "id": "1",
 *     "name": "Relay-1",
 *     "status": "OFF"
 *   }
 *
 * Get All Relays
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -X GET \
 *        "http://YOUR_DEVICE_IP/relays"
 *
 * Turn Relay 1 ON
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -H "Content-Type: application/json" \
 *        -X PUT \
 *        -d '{"status":"ON"}' \
 *        "http://YOUR_DEVICE_IP/relays/1"
 *
 * Turn Relay 1 OFF
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -H "Content-Type: application/json" \
 *        -X PUT \
 *        -d '{"status":"OFF"}' \
 *        "http://YOUR_DEVICE_IP/relays/1"
 *
 *
 * ----------------------------------------------------------------------------
 * DEVICE STATUS API
 * ----------------------------------------------------------------------------
 *
 * Get Device Status
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -X GET \
 *        "http://YOUR_DEVICE_IP/status"
 *
 *
 * ----------------------------------------------------------------------------
 * CLE JSON INGESTION API
 * ----------------------------------------------------------------------------
 *
 * Any valid JSON sent to /cle will be stored in the cle_incoming_messages
 * table for processing by the Conditional Logic Engine (CLE).
 *
 * Send Temperature/Humidity Data
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -H "Content-Type: application/json" \
 *        -X POST \
 *        -d '{"temperature":23.5,"humidity":65}' \
 *        "http://YOUR_DEVICE_IP/cle"
 *
 * Send Motion Detection Event
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -H "Content-Type: application/json" \
 *        -X POST \
 *        -d '{"motion":true,"location":"front_door"}' \
 *        "http://YOUR_DEVICE_IP/cle"
 *
 * Send Alarm Event
 *
 *   curl -i \
 *        -b cookies.txt \
 *        -H "Authorization: Bearer YOUR_API_TOKEN" \
 *        -H "Content-Type: application/json" \
 *        -X POST \
 *        -d '{"alarm":true,"zone":"warehouse"}' \
 *        "http://YOUR_DEVICE_IP/cle"
 *
 * Successful Response:
 *   {
 *     "success": true,
 *     "message": "JSON message saved to CLE successfully",
 *     "message_id": 123,
 *     "protocol": "rest-api",
 *     "payload_size": 34,
 *     "timestamp": "2026-06-10 14:40:00"
 *   }
 *
 * ----------------------------------------------------------------------------
 * AVAILABLE ENDPOINTS
 * ----------------------------------------------------------------------------
 *
 *   GET    /relays
 *   GET    /relays/{id}
 *   PUT    /relays/{id}
 *   GET    /status
 *   POST   /cle
 *
 * ============================================================================
 */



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

// Authentication (optional for CLE messages - you can make it optional)
$headers = getallheaders();
$skip_auth = false;

// Allow CLE messages without authentication (optional)
if (isset($_GET['cle']) && $_GET['cle'] === '1') {
    $skip_auth = true;
}

if (!$skip_auth && (!isset($headers['Authorization']) || $headers['Authorization'] !== "Bearer $API_KEY")) {
    http_response_code(401);
    echo json_encode(["error" => "Unauthorized"]);
    exit();
}

// Get request path and method
$method = $_SERVER['REQUEST_METHOD'];
$requestUri = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
$path = trim($requestUri, '/');

// Handle CLE message ingestion (any POST request with JSON)
if ($method === 'POST') {
    handleCleMessage($con);
    exit();
}

// Handle help request
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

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
        // If it's a GET request to unknown path, return 404
        if ($method === 'GET') {
            http_response_code(404);
            echo json_encode(["error" => "Endpoint not found", "available_endpoints" => [
                "GET /",
                "GET /relays",
                "GET /relays/{id}",
                "PUT /relays/{id}",
                "GET /status",
                "POST /{any-path} (saves JSON to CLE)",
                "GET /?help"
            ]]);
        } else {
            // For POST requests that didn't match above, they're already handled
            // This should not execute because POST is handled at top
            handleCleMessage($con);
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
    
    // Check payload size (limit to 1k)
    $MAX_PAYLOAD_SIZE = 1024; // 1k
    if (strlen($raw_input) > $MAX_PAYLOAD_SIZE) {
        http_response_code(413);
        echo json_encode([
            "success" => false,
            "error" => "Payload too large. Maximum size is 1MB."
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
            "payload_size" => strlen($raw_input),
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
 * 
 * Protocol is always set to "rest-api" to identify HTTP-sourced messages.
 * The table structure is:
 *   - id: Auto-increment primary key
 *   - protocol: Always 'rest-api' for HTTP messages
 *   - payload: The JSON message (stored as text)
 *   - processed: 0=unprocessed, 1=processed (CLE thread updates this)
 *   - received_at: Timestamp when message was received
 * 
 * @param mysqli $con Database connection
 * @param string $payload JSON message payload
 * @return array Result with success flag and message_id
 */
function saveIncomingMessage($con, $payload) {
    // ============================================================
    // 1. VALIDATE PAYLOAD SIZE (max 1KB = 1024 bytes)
    // ============================================================
    $max_payload_size = 1024; // 1KB in bytes
    
    // Check payload size in bytes
    $payload_size = strlen($payload);
    
    if ($payload_size > $max_payload_size) {
        return [
            "success" => false,
            "error" => "Payload size exceeds maximum limit of 1KB (current: " . $payload_size . " bytes)",
            "payload_size" => $payload_size,
            "max_size" => $max_payload_size
        ];
    }
    
    // ============================================================
    // 2. VALIDATE JSON FORMAT
    // ============================================================
    // Optional: Validate that payload is valid JSON
    json_decode($payload);
    if (json_last_error() !== JSON_ERROR_NONE) {
        return [
            "success" => false,
            "error" => "Invalid JSON payload: " . json_last_error_msg()
        ];
    }
    
    // ============================================================
    // 3. ESCAPE PAYLOAD FOR SAFE STORAGE
    // ============================================================
    $escaped_payload = mysqli_real_escape_string($con, $payload);
    
    // Always use "rest-api" as protocol
    $protocol = "rest-api";
    $escaped_protocol = mysqli_real_escape_string($con, $protocol);
    
    // ============================================================
    // 4. CHECK FOR DUPLICATES (within last 10 seconds)
    // ============================================================
    $check_query = "SELECT id FROM cle_incoming_messages 
                    WHERE protocol = '$escaped_protocol' 
                    AND payload = '$escaped_payload'
                    AND received_at > DATE_SUB(NOW(), INTERVAL 10 SECOND)";
    
    $check_result = mysqli_query($con, $check_query);
    
    if ($check_result && mysqli_num_rows($check_result) > 0) {
        // Update existing message's timestamp instead of inserting duplicate
        $row = mysqli_fetch_assoc($check_result);
        $message_id = $row['id'];
        
        $update_query = "UPDATE cle_incoming_messages 
                        SET received_at = NOW() 
                        WHERE id = $message_id";
        
        if (mysqli_query($con, $update_query)) {
            return [
                "success" => true,
                "message_id" => $message_id,
                "duplicate" => true,
                "payload_size" => $payload_size,
                "max_size" => $max_payload_size
            ];
        }
    }
    
    // ============================================================
    // 5. INSERT NEW MESSAGE
    // ============================================================
    $insert_query = "INSERT INTO cle_incoming_messages 
                    (protocol, payload, processed, received_at, payload_size) 
                    VALUES ('$escaped_protocol', '$escaped_payload', 0, NOW(), $payload_size)";
    
    if (mysqli_query($con, $insert_query)) {
        $message_id = mysqli_insert_id($con);
        
        // ============================================================
        // 6. KEEP ONLY LAST 30 MESSAGES
        // ============================================================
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
            "payload_size" => $payload_size,
            "max_size" => $max_payload_size
        ];
    }
    
    return [
        "success" => false,
        "error" => mysqli_error($con)
    ];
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

/**
 * Show API help/documentation
 * 
 * This function provides comprehensive documentation on how to use the API
 */
function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'] . rtrim(dirname($_SERVER['SCRIPT_NAME']), '/');
    
    echo json_encode([
        "api" => "RLH Smart BiDi REST API",
        "version" => "2.0",
        "description" => "API for relay control, device status, and CLE JSON message ingestion",
        
        "authentication" => [
            "description" => "Three-step authentication process",
            "step1_login" => [
                "description" => "Login and save session cookie",
                "command" => "curl -c cookies.txt -X POST http://YOUR_DEVICE_IP/_assets/login/authenticate.php -d \"username=admin&password=admin\""
            ],
            "step2_get_token" => [
                "description" => "Obtain API token from database",
                "sql" => "SELECT key_token FROM web LIMIT 1;"
            ],
            "step3_access_api" => [
                "description" => "Access API with cookie and token",
                "command" => "curl -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/relays/1"
            ]
        ],
        
        "endpoints" => [
            [
                "method" => "GET",
                "path" => "/",
                "description" => "This help message"
            ],
            [
                "method" => "GET",
                "path" => "/relays",
                "description" => "Get all relays status (1-8)"
            ],
            [
                "method" => "GET",
                "path" => "/relays/{id}",
                "description" => "Get specific relay status (1-8)"
            ],
            [
                "method" => "PUT",
                "path" => "/relays/{id}",
                "description" => "Set specific relay status (1-8)"
            ],
            [
                "method" => "GET",
                "path" => "/status",
                "description" => "Get device status with relays"
            ],
            [
                "method" => "POST",
                "path" => "/cle",
                "description" => "Send JSON message to CLE engine"
            ]
        ],
        
        "relay_api" => [
            "description" => "Control and monitor 8 relays",
            "valid_relays" => ["Relay-1", "Relay-2", "Relay-3", "Relay-4", "Relay-5", "Relay-6", "Relay-7", "Relay-8"],
            "valid_states" => ["ON", "OFF"],
            "examples" => [
                [
                    "action" => "Get Relay 1 Status",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/relays/1\"",
                    "response" => [
                        "id" => "1",
                        "name" => "Relay-1",
                        "status" => "OFF"
                    ]
                ],
                [
                    "action" => "Get All Relays",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/relays\"",
                    "response" => [
                        "relays" => [
                            ["id" => "1", "name" => "Relay-1", "status" => "OFF"],
                            ["id" => "2", "name" => "Relay-2", "status" => "ON"]
                        ]
                    ]
                ],
                [
                    "action" => "Turn Relay 1 ON",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"ON\"}' \"$baseUrl/relays/1\"",
                    "response" => [
                        "id" => "1",
                        "name" => "Relay-1",
                        "status" => "ON",
                        "message" => "Relay updated successfully"
                    ]
                ],
                [
                    "action" => "Turn Relay 1 OFF",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"OFF\"}' \"$baseUrl/relays/1\""
                ]
            ]
        ],
        
        "status_api" => [
            "description" => "Get device status information",
            "example" => [
                "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -X GET \"$baseUrl/status\"",
                "response" => [
                    "device" => "RLH Smart BiDi",
                    "relays" => [
                        "Relay-1" => "OFF",
                        "Relay-2" => "ON",
                        "Relay-3" => "OFF",
                        "Relay-4" => "OFF",
                        "Relay-5" => "ON",
                        "Relay-6" => "OFF",
                        "Relay-7" => "OFF",
                        "Relay-8" => "OFF"
                    ],
                    "timestamp" => "2026-06-10T14:40:00+00:00"
                ]
            ]
        ],
        
        "cle_ingestion_api" => [
            "description" => "Send any valid JSON to be stored in cle_incoming_messages table for processing by the Conditional Logic Engine (CLE)",
            "endpoint" => "POST /cle",
            "content_type" => "application/json",
            "examples" => [
                [
                    "description" => "Send Temperature/Humidity Data",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"temperature\":23.5,\"humidity\":65}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send Motion Detection Event",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"motion\":true,\"location\":\"front_door\"}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send Alarm Event",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"alarm\":true,\"zone\":\"warehouse\"}' \"$baseUrl/cle\""
                ],
                [
                    "description" => "Send Nested JSON Data",
                    "command" => "curl -i -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"sensor\":{\"temperature\":23.5,\"pressure\":1013},\"status\":\"active\"}' \"$baseUrl/cle\""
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
                    "description" => "Payload too large (max 10KB)",
                    "example" => [
                        "success" => false,
                        "error" => "Payload too large. Maximum size is 10KB."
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
        
        "cle_rules_examples" => [
            "description" => "Example CLE rules to process incoming JSON messages",
            "examples" => [
                [
                    "rule" => "Turn on Relay 1 when temperature > 30°C",
                    "message" => '{"temperature": 35.2, "sensor": "kitchen"}',
                    "rule_sql" => "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, is_enabled) VALUES (1, 'any', 'AND', 'activate', 1);",
                    "condition_sql" => "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type) VALUES (1, 'any', 'temperature', '>', '30', 'number');"
                ],
                [
                    "rule" => "Toggle Relay 2 when motion detected",
                    "message" => '{"motion": true, "location": "living_room"}',
                    "rule_sql" => "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, is_enabled) VALUES (2, 'any', 'AND', 'toggle', 1);",
                    "condition_sql" => "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type) VALUES (2, 'any', 'motion', '==', 'true', 'boolean');"
                ],
                [
                    "rule" => "Activate Relay 3 on water leak (5 second pulse)",
                    "message" => '{"leak": true, "zone": "basement"}',
                    "rule_sql" => "INSERT INTO cle_rules (output_id, source_protocol, logic_operator, action, action_value, is_enabled) VALUES (3, 'any', 'AND', 'pulse_on', '5', 1);",
                    "condition_sql" => "INSERT INTO cle_conditions (rule_id, protocol, field_path, operator, value, data_type) VALUES (3, 'any', 'leak', '==', 'true', 'boolean');"
                ]
            ]
        ],
        
        "troubleshooting" => [
            [
                "problem" => "Connection refused",
                "solution" => "Check if device is reachable (ping IP), verify API is enabled in database (rest_api=1)"
            ],
            [
                "problem" => "401 Unauthorized",
                "solution" => "Ensure you have both: 1) Valid session cookie from login, 2) Valid Bearer token from web table"
            ],
            [
                "problem" => "404 Endpoint not found",
                "solution" => "Check endpoint path. Available: /relays, /relays/{id}, /status, /cle"
            ],
            [
                "problem" => "Message not processed by CLE",
                "solution" => "Check if any outputs use control method 8 (CLE) in output table, Verify CLE processing thread is running"
            ],
            [
                "problem" => "Rules not triggering",
                "solution" => "Check field_path matches JSON structure exactly, Verify data_type matches actual JSON data type, Check rule is_enabled = 1"
            ]
        ],
        
        "quick_start" => [
            "description" => "Quick test commands (replace YOUR_DEVICE_IP and YOUR_API_TOKEN)",
            "commands" => [
                "Login" => "curl -c cookies.txt -X POST http://YOUR_DEVICE_IP/_assets/login/authenticate.php -d \"username=admin&password=admin\"",
                "Get relay status" => "curl -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" http://YOUR_DEVICE_IP/relays/1",
                "Turn relay ON" => "curl -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X PUT -d '{\"status\":\"ON\"}' http://YOUR_DEVICE_IP/relays/1",
                "Send test JSON" => "curl -b cookies.txt -H \"Authorization: Bearer YOUR_API_TOKEN\" -H \"Content-Type: application/json\" -X POST -d '{\"test\":true,\"value\":123}' http://YOUR_DEVICE_IP/cle"
            ]
        ]
    ]);
}

$con->close();
?>


