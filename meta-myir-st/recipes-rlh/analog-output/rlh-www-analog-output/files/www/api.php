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

// Authentication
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

// Handle CLE message ingestion (POST to /cle)
if ($method === 'POST' && $path === 'cle') {
    handleCleMessage($con);
    exit();
}

// Handle help request
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

// Explicit help endpoint
if ($method === 'GET' && $path === 'help') {
    showHelp();
    exit();
}

// RESTful routing for analog outputs
switch (true) {
    case $path === 'analogoutput':
        handleAnalogOutput($method);
        break;
    case preg_match('/^analogoutput\/(\d+)$/', $path, $matches):
        handleSpecificAnalogOutput($method, $matches[1]);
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
        echo json_encode([
            "error" => "Endpoint not found",
            "path" => $path,
            "available_endpoints" => [
                "GET /",
                "GET /help",
                "GET /analogoutput",
                "GET /analogoutput/{id}",
                "PUT /analogoutput/{id}",
                "POST /analogoutput",
                "GET /status",
                "POST /cle"
            ]
        ]);
        break;
}

/**
 * Handle incoming JSON messages and save to cle_incoming_messages table
 */
function handleCleMessage($con) {
    $raw_input = file_get_contents('php://input');
    
    if (empty($raw_input)) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Empty payload. Please provide valid JSON data."
        ]);
        return;
    }
    
    $MAX_PAYLOAD_SIZE = 1024; // 1KB
    if (strlen($raw_input) > $MAX_PAYLOAD_SIZE) {
        http_response_code(413);
        echo json_encode([
            "success" => false,
            "error" => "Payload too large. Maximum size is 1KB."
        ]);
        return;
    }
    
    $json_data = json_decode($raw_input, true);
    if ($json_data === null && json_last_error() !== JSON_ERROR_NONE) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Invalid JSON format: " . json_last_error_msg()
        ]);
        return;
    }
    
    $save_result = saveIncomingMessage($con, $raw_input);
    
    if ($save_result['success']) {
        http_response_code($save_result['duplicate'] ? 200 : 201);
        echo json_encode([
            "success" => true,
            "message" => $save_result['duplicate'] ? "Duplicate message - timestamp updated" : "JSON message saved to CLE successfully",
            "message_id" => $save_result['message_id'],
            "protocol" => "rest-api",
            "duplicate" => $save_result['duplicate'],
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
 * Features:
 * 1. Validates JSON format
 * 2. Checks if exact message already exists (same protocol + same payload)
 * 3. If exists, updates received_at timestamp and resets processed to 0
 * 4. If new, inserts the message
 * 5. Keeps only last 30 messages
 */
function saveIncomingMessage($con, $payload) {
    $max_payload_size = 1024;
    $payload_size = strlen($payload);
    
    if ($payload_size > $max_payload_size) {
        return [
            "success" => false,
            "error" => "Payload size exceeds maximum limit of 1KB"
        ];
    }
    
    // Validate JSON format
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
    
    // ============================================================
    // CHECK FOR DUPLICATES (exact same protocol + payload)
    // ============================================================
    // Check if the exact same message already exists in the table
    $check_query = "SELECT id, processed FROM cle_incoming_messages 
                    WHERE protocol = '$escaped_protocol' 
                    AND payload = '$escaped_payload'";
    
    $check_result = mysqli_query($con, $check_query);
    
    if ($check_result && mysqli_num_rows($check_result) > 0) {
        // Message already exists - update timestamp and reset processed flag
        $row = mysqli_fetch_assoc($check_result);
        $message_id = $row['id'];
        
        // Update received_at to current time and set processed to 0
        $update_query = "UPDATE cle_incoming_messages 
                        SET received_at = NOW(), 
                            processed = 0 
                        WHERE id = $message_id";
        
        if (mysqli_query($con, $update_query)) {
            return [
                "success" => true,
                "message_id" => $message_id,
                "duplicate" => true,
                "action" => "updated",
                "previous_processed_state" => (int)$row['processed'],
                "processed_reset_to" => 0
            ];
        } else {
            return [
                "success" => false,
                "error" => "Failed to update existing message: " . mysqli_error($con)
            ];
        }
    }
    
    // ============================================================
    // INSERT NEW MESSAGE (no duplicate found)
    // ============================================================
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
            "action" => "inserted"
        ];
    }
    
    return [
        "success" => false,
        "error" => mysqli_error($con)
    ];
}

function handleAnalogOutput($method) {
    global $con;
    
    switch ($method) {
        case 'GET':
            $deviceQuery = "SELECT device_type FROM device LIMIT 1";
            $deviceResult = mysqli_query($con, $deviceQuery);
            $deviceRow = mysqli_fetch_assoc($deviceResult);
            $deviceType = $deviceRow['device_type'] ?? 0;
            
            $analogQuery = "SELECT * FROM analog_output ORDER BY id LIMIT 4";
            $analogResult = mysqli_query($con, $analogQuery);
            
            $analogOutputs = [];
            $unit = ($deviceType == 0) ? 'mA' : 'V';
            
            while ($row = $analogResult->fetch_assoc()) {
                $outputNumber = $row['id'];
                $setValue = $row['set_value'] ?? 0;
                $actualValue = $row['actual_value'] ?? 0;
                
                $analogOutputs[] = [
                    "id" => $outputNumber,
                    "name" => "AnalogOutput-$outputNumber",
                    "set_value" => (float)$setValue,
                    "actual_value" => (float)$actualValue,
                    "unit" => $unit
                ];
            }
            
            echo json_encode(["analog_outputs" => $analogOutputs]);
            break;
            
        case 'POST':
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!is_array($input)) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid JSON data"]);
                return;
            }
            
            $results = [];
            foreach ($input as $output => $value) {
                if (preg_match('/^AnalogOutput-(\d+)$/i', $output, $matches)) {
                    $outputId = $matches[1];
                    $result = setAnalogOutputValue($outputId, $value);  // Source check happens inside
                    $results[] = array_merge(["output" => $output], $result);
                } else {
                    $results[] = ["output" => $output, "error" => "Invalid output name format. Use 'AnalogOutput-1', 'AnalogOutput-2', etc."];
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

function handleSpecificAnalogOutput($method, $outputId) {
    if ($outputId < 1 || $outputId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid analog output ID. Must be between 1-4"]);
        return;
    }
    
    global $con;
    
    switch ($method) {
        case 'GET':
            $deviceQuery = "SELECT device_type FROM device LIMIT 1";
            $deviceResult = mysqli_query($con, $deviceQuery);
            $deviceRow = mysqli_fetch_assoc($deviceResult);
            $deviceType = $deviceRow['device_type'] ?? 0;
            $unit = ($deviceType == 0) ? 'mA' : 'V';
            
            $stmt = $con->prepare("SELECT * FROM analog_output WHERE id = ?");
            $stmt->bind_param("i", $outputId);
            $stmt->execute();
            $result = $stmt->get_result();
            
            if ($result->num_rows === 0) {
                http_response_code(404);
                echo json_encode(["error" => "Analog output not found"]);
                return;
            }
            
            $row = $result->fetch_assoc();
            echo json_encode([
                "id" => $outputId,
                "name" => "AnalogOutput-$outputId",
                "set_value" => (float)($row['set_value'] ?? 0),
                "actual_value" => (float)($row['actual_value'] ?? 0),
                "unit" => $unit,
                "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
                "timestamp" => date('c')
            ]);
            break;
            
        case 'PUT':
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!isset($input['value']) || !is_numeric($input['value'])) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid value. Must be a numeric value"]);
                return;
            }
            
            $value = (float)$input['value'];
            $result = setAnalogOutputValue($outputId, $value);  // Source check happens inside
            echo json_encode(array_merge([
                "id" => $outputId,
                "name" => "AnalogOutput-$outputId"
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
    
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    $unit = ($deviceType == 0) ? 'mA' : 'V';
    
    $analogQuery = "SELECT * FROM analog_output ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogData = [];
    
    while ($row = $analogResult->fetch_assoc()) {
        $outputNumber = $row['id'];
        $setValue = $row['set_value'] ?? 0;
        $analogData["AnalogOutput-$outputNumber"] = (float)$setValue;
    }
    
    echo json_encode([
        "device" => "RLH Analog Output",
        "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
        "analog_outputs" => $analogData,
        "unit" => $unit,
        "timestamp" => date('c')
    ]);
}

function setAnalogOutputValue($outputId, $value) {
    global $con;
    
    // First, verify the output exists and has source = 3 (REST API enabled)
    $checkQuery = "SELECT source FROM analog_output WHERE id = ? AND source = 3";
    $checkStmt = $con->prepare($checkQuery);
    $checkStmt->bind_param("i", $outputId);
    $checkStmt->execute();
    $checkResult = $checkStmt->get_result();
    
    if ($checkResult->num_rows === 0) {
        return ["error" => "Analog output not found or not configured for REST API access (source != 3)"];
    }
    
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    
    if ($deviceType == 0) {
        if ($value < 4 || $value > 20) {
            return ["error" => "Value must be between 4-20 mA for current output"];
        }
    } elseif ($deviceType == 1) {
        if ($value < 0 || $value > 10) {
            return ["error" => "Value must be between 0-10 V for voltage output"];
        }
    }
    
    $stmt = $con->prepare("UPDATE analog_output SET set_value = ? WHERE id = ?");
    $stmt->bind_param("di", $value, $outputId);
    
    if (!$stmt->execute()) {
        return ["error" => "Database update failed: " . $stmt->error];
    }
    
    $unit = ($deviceType == 0) ? 'mA' : 'V';
    
    return [
        "value" => round($value, 3),
        "unit" => $unit,
        "message" => "Analog output updated successfully"
    ];
}

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'];
    
    echo json_encode([
        "api" => "RLH Analog Output REST API with CLE Integration",
        "version" => "1.0",
        "description" => "API for controlling analog outputs and CLE JSON message ingestion with duplicate detection",
        "authentication" => "Bearer token: 53565675907e6549ae3681c87a0a813c",
        "duplicate_handling" => [
            "description" => "If the same JSON message is received within 10 seconds, it updates the timestamp instead of creating a new record",
            "check_fields" => ["protocol", "payload"],
            "time_window" => "10 seconds",
            "action" => "Updates received_at timestamp"
        ],
        "endpoints" => [
            "GET /api.php" => "Help documentation",
            "GET /api.php/help" => "Help documentation",
            "GET /api.php/analogoutput" => "Get all analog outputs (1-4)",
            "GET /api.php/analogoutput/{id}" => "Get specific analog output (1-4)",
            "PUT /api.php/analogoutput/{id}" => "Set analog output value",
            "POST /api.php/analogoutput" => "Set multiple analog outputs",
            "GET /api.php/status" => "Get device status",
            "POST /api.php/cle" => "Send JSON to CLE engine"
        ],
        "examples" => [
            "Get status" => "curl -H \"Authorization: Bearer 53565675907e6549ae3681c87a0a813c\" http://192.168.1.205/api.php/status",
            "Set analog output 1 to 5.0V" => "curl -X PUT -H \"Authorization: Bearer 53565675907e6549ae3681c87a0a813c\" -H \"Content-Type: application/json\" -d '{\"value\":5.0}' http://192.168.1.205/api.php/analogoutput/1",
            "Set multiple analog outputs" => "curl -X POST -H \"Authorization: Bearer 53565675907e6549ae3681c87a0a813c\" -H \"Content-Type: application/json\" -d '{\"AnalogOutput-1\":5.0,\"AnalogOutput-2\":3.0}' http://192.168.1.205/api.php/analogoutput",
            "Send JSON to CLE" => "curl -X POST -H \"Authorization: Bearer 53565675907e6549ae3681c87a0a813c\" -H \"Content-Type: application/json\" -d '{\"test\":true,\"message\":\"Hello CLE\"}' http://192.168.1.205/api.php/cle"
        ]
    ]);
}

$con->close();
?>
