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

// RESTful routing based on path - ONLY INPUTS REMAIN
switch (true) {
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
        http_response_code(404);
        echo json_encode(["error" => "Endpoint not found", "available_endpoints" => [
            "GET /",
            "GET /inputs",
            "GET /inputs/{id}",
            "GET /status",
            "GET /?help"
        ]]);
        break;
}

function handleInputs($method) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    global $con;
    $result = $con->query("SELECT * FROM input ORDER BY id LIMIT 8");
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
    
    $inputIndex = $inputId - 1;
    
    // Validate input ID
    if ($inputId < 1 || $inputId > 24) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid input ID. Must be between 1-24"]);
        return;
    }
    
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

function handleStatus($method) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    global $con;
    
    // Get inputs only (8 inputs)
    $inputResult = $con->query("SELECT * FROM input ORDER BY id LIMIT 24");
    $inputs = [];
    while ($row = $inputResult->fetch_assoc()) {
        $inputNumber = $row['id'] + 1;
        $inputs["Input-$inputNumber"] = $row['status'] ? "ON" : "OFF";
    }
    
    echo json_encode([
        "device" => "RLH Smart Input Sensor",
        "inputs" => $inputs,
        "timestamp" => date('c')
    ]);
}

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'];
    
    echo json_encode([
        "api" => "RLH Smart BiDi Inputs API",
        "version" => "1.0",
        "description" => "API for reading input status only (24 inputs available)",
        "endpoints" => [
            "GET  /" => "This help message",
            "GET  /inputs" => "Get all inputs status (1-24)",
            "GET  /inputs/{id}" => "Get specific input status (1-24)",
            "GET  /status" => "Get device status with inputs"
        ],
        "authentication" => "Bearer token in Authorization header",
        "examples" => [
            "Get help" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/?help'",
            "Get all inputs" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/inputs'",
            "Get specific input" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/inputs/1'",
            "Get device status" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/status'"
        ],
        "input_specifications" => [
            "available_inputs" => ["Input-1", "Input-2", "Input-3", "Input-4", "Input-5", "Input-6", "Input-7", "Input-8",
                                   "Input-9", "Input-10", "Input-11", "Input-12", "Input-13", "Input-14", "Input-15", "Input-16",
                                   "Input-17", "Input-18", "Input-19", "Input-20", "Input-21", "Input-22", "Input-23", "Input-24"],
            "total_inputs" => 24,
            "status_values" => ["ON", "OFF"],
            "notes" => "Input status is read-only. 24 inputs available (1-24)."
        ],
        "troubleshooting" => [
            "check_authentication" => "Verify Bearer token is correct",
            "check_api_status" => "Ensure REST API is enabled in database",
            "valid_input_range" => "Input IDs must be between 1-24",
            "note" => "This API version only supports input reading. Relay control is not available."
        ]
    ]);
}

$con->close();
?>