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

// Handle help request via query parameter
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

$requestUri = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
$path = trim($requestUri, '/');

// RESTful routing for analog outputs
switch (true) {
    case $path === 'help':
        // NEW: Explicit /help endpoint
        if ($method === 'GET') {
            showHelp();
        } else {
            http_response_code(405);
            echo json_encode(["error" => "Method not allowed. Use GET."]);
        }
        break;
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
            "available_endpoints" => [
                "GET /",
                "GET /help",
                "GET /analogoutput",
                "GET /analogoutput/{id}",
                "PUT /analogoutput/{id}",
                "POST /analogoutput",
                "GET /status",
                "GET /?help"
            ]
        ]);
        break;
}

function handleAnalogOutput($method) {
    global $con;
    
    switch ($method) {
        case 'GET':
            // Fetch device type
            $deviceQuery = "SELECT device_type FROM device LIMIT 1";
            $deviceResult = mysqli_query($con, $deviceQuery);
            $deviceRow = mysqli_fetch_assoc($deviceResult);
            $deviceType = $deviceRow['device_type'] ?? 0;
            
            // Fetch analog output values - ID starts from 1 to 4
            $analogQuery = "SELECT * FROM analog_output ORDER BY id LIMIT 4";
            $analogResult = mysqli_query($con, $analogQuery);
            
            $analogOutputs = [];
            $unit = ($deviceType == 0) ? 'mA' : 'V';
            
            while ($row = $analogResult->fetch_assoc()) {
                $outputNumber = $row['id']; // ID is already 1, 2, 3, 4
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
            // Set multiple analog outputs
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!is_array($input)) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid JSON data"]);
                return;
            }
            
            $results = [];
            foreach ($input as $output => $value) {
                if (preg_match('/^AnalogOutput-(\d+)$/i', $output, $matches)) {
                    $outputId = $matches[1]; // ID is 1, 2, 3, 4
                    $result = setAnalogOutputValue($outputId, $value); // Pass direct ID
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
    // Validate output ID for 4 outputs (ID 1-4)
    if ($outputId < 1 || $outputId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid analog output ID. Must be between 1-4"]);
        return;
    }
    
    global $con;
    
    switch ($method) {
        case 'GET':
            // Fetch device type
            $deviceQuery = "SELECT device_type FROM device LIMIT 1";
            $deviceResult = mysqli_query($con, $deviceQuery);
            $deviceRow = mysqli_fetch_assoc($deviceResult);
            $deviceType = $deviceRow['device_type'] ?? 0;
            $unit = ($deviceType == 0) ? 'mA' : 'V';
            
            // Fetch specific analog output - use direct ID (1-4)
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
            $setValue = $row['set_value'] ?? 0;
            $actualValue = $row['actual_value'] ?? 0;
            
            echo json_encode([
                "id" => $outputId,
                "name" => "AnalogOutput-$outputId",
                "set_value" => (float)$setValue,
                "actual_value" => (float)$actualValue,
                "unit" => $unit,
                "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
                "timestamp" => date('c')
            ]);
            break;
            
        case 'PUT':
            // Set specific analog output value
            $input = json_decode(file_get_contents('php://input'), true);
            
            if (!isset($input['value']) || !is_numeric($input['value'])) {
                http_response_code(400);
                echo json_encode(["error" => "Invalid value. Must be a numeric value"]);
                return;
            }
            
            $value = (float)$input['value'];
            $result = setAnalogOutputValue($outputId, $value); // Pass direct ID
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
    
    // Fetch device type
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    $unit = ($deviceType == 0) ? 'mA' : 'V';
    
    // Fetch analog output values - ID 1-4
    $analogQuery = "SELECT * FROM analog_output ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogData = [];
    
    while ($row = $analogResult->fetch_assoc()) {
        $outputNumber = $row['id'];
        $setValue = (float)($row['set_value'] ?? 0);
        $actualValue = (float)($row['actual_value'] ?? 0);
        
        $analogData["AnalogOutput-$outputNumber"] = [
            "set_value" => $setValue,
            "actual_value" => $actualValue
        ];
    }
    
    echo json_encode([
        "device" => "RLH Analog Output",
        "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
        "unit" => $unit,
        "analog_outputs" => $analogData,
        "timestamp" => date('c')
    ]);
}


function setAnalogOutputValue($outputId, $value) {
    global $con;
    
    // Validate value range based on device type
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    
    if ($deviceType == 0) { // 4-20mA
        if ($value < 4 || $value > 20) {
            return ["error" => "Value must be between 4-20 mA for current output"];
        }
    } elseif ($deviceType == 1) { // 0-10V
        if ($value < 0 || $value > 10) {
            return ["error" => "Value must be between 0-10 V for voltage output"];
        }
    }
    
    // Update database - use direct ID (1-4)
    $stmt = $con->prepare("UPDATE analog_output SET set_value = ? WHERE id = ?");
    $stmt->bind_param("di", $value, $outputId);
    
    if (!$stmt->execute()) {
        return ["error" => "Database update failed: " . $stmt->error];
    }
    
    // Here you would typically add code to actually set the physical output
    // For example: exec("sudo /path/to/your/output_script.sh $outputId $value");
    
    $unit = ($deviceType == 0) ? 'mA' : 'V';
    
    // Log event
    $logText = "Analog output $outputId set to " . round($value, 3) . " " . $unit . " via HTTP API";
    $logStmt = $con->prepare("INSERT INTO event_log (log_text) VALUES (?)");
    $logStmt->bind_param("s", $logText);
    $logStmt->execute();
    
    // Clean up old logs
    $con->query("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER by id DESC LIMIT 150) AS temp)");
    
    return [
        "value" => round($value, 3),
        "unit" => $unit,
        "message" => "Analog output updated successfully"
    ];
}

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'];
    
    echo json_encode([
        "api" => "RLH Analog Output REST API",
        "version" => "1.0",
        "description" => "API for controlling analog outputs (4-20mA or 0-10V)",
        "endpoints" => [
            "GET  /" => "This help message",
            "GET  /help" => "This help message (same as /)",
            "GET  /analogoutput" => "Get all analog outputs status (1-4)",
            "GET  /analogoutput/{id}" => "Get specific analog output status (1-4)",
            "PUT  /analogoutput/{id}" => "Set specific analog output value (1-4)",
            "POST /analogoutput" => "Set multiple analog outputs",
            "GET  /status" => "Get device status with analog outputs"
        ],
        "authentication" => "Bearer token in Authorization header",
        "examples" => [
            "Get help" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/?help'",
            "Get help (explicit)" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/help'",
            "Get all analog outputs" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/analogoutput'",
            "Get specific analog output" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/analogoutput/1'",
            "Set analog output value" => "curl -X PUT -H 'Authorization: Bearer your-token' -H 'Content-Type: application/json' -d '{\"value\":12.5}' '$baseUrl/analogoutput/1'",
            
            "Set multiple analog outputs" => [
                "description" => "Set multiple analog outputs in a single POST request",
                "curl_example" => "curl -X POST -H 'Authorization: Bearer your-token' -H 'Content-Type: application/json' -d '{\"AnalogOutput-1\": 12.5, \"AnalogOutput-2\": 8.2, \"AnalogOutput-3\": 16.7}' '$baseUrl/analogoutput'"
            ],
            
            "Get device status" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/status'"
        ],
        "analogoutput_specifications" => [
            "available_outputs" => ["AnalogOutput-1", "AnalogOutput-2", "AnalogOutput-3", "AnalogOutput-4"],
            "total_outputs" => 4,
            "device_types" => [
                "0" => "4-20mA current output (range: 4-20 mA)",
                "1" => "0-10V voltage output (range: 0-10 V)"
            ],
            "data_format" => [
                "set_value" => "Requested output value",
                "actual_value" => "Actual measured output value",
                "unit" => "Measurement unit (mA or V)"
            ]
        ],
        "troubleshooting" => [
            "check_authentication" => "Verify Bearer token is correct",
            "check_api_status" => "Ensure REST API is enabled in database",
            "valid_output_range" => "Output IDs must be between 1-4",
            "value_validation" => "Values must be within device-specific ranges (4-20mA or 0-10V)",
            "note" => "This API provides read/write access to analog outputs"
        ]
    ]);
}

$con->close();
?>