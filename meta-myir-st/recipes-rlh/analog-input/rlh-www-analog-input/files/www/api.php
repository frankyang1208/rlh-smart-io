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

// RESTful routing for analog inputs
switch (true) {
    case $path === 'analoginput':
        handleAnalogInput($method);
        break;
    case preg_match('/^analoginput\/(\d+)$/', $path, $matches):
        handleSpecificAnalogInput($method, $matches[1]);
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
            "GET /analoginput",
            "GET /analoginput/{id}",
            "GET /status",
            "GET /?help"
        ]]);
        break;
}

function handleAnalogInput($method) {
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
    
    // Fetch analog input values
    $analogQuery = "SELECT * FROM analog_input ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogInputs = [];
    $index = 0;
    
    while ($row = mysqli_fetch_assoc($analogResult)) {
        $inputNumber = $row['id'] + 1;
        $value = 0;
        $real = $row['real_value'];
        $min  = $row['cali_min'];
        $max  = $row['cali_max'];
        $isCalibrated = $row['calibration'];
        $unit = "";

        if ($deviceType == 0) { // 4–20mA
            $value = $isCalibrated
                ? 16 * ($real - $min) / ($max - $min)
                : 20 * $real / 0x7FFF;
            $unit = "mA";
        } elseif ($deviceType == 1) { // 0–10V
            $value = $isCalibrated
                ? 10 * 16 * ($real - $min) / ($max - $min)
                : 10 * $real / 0x7FFF;
            $unit = "V";
        }
        
        $analogInputs[] = [
            "id" => $inputNumber,
            "name" => "AnalogInput-$inputNumber",
            "raw_value" => (int)$real,
            "calibrated_value" => round($value, 3),
            "unit" => $unit,
            "calibration" => (bool)$isCalibrated,
            "calibration_range" => [
                "min" => (float)$min,
                "max" => (float)$max
            ],
            "formatted" => round($value, 3) . " " . $unit
        ];
        $index++;
    }
    
    // Fill remaining slots if less than 4 inputs
    while (count($analogInputs) < 4) {
        $inputNumber = count($analogInputs) + 1;
        $analogInputs[] = [
            "id" => $inputNumber,
            "name" => "AnalogInput-$inputNumber",
            "raw_value" => 0,
            "calibrated_value" => 0,
            "unit" => "N/A",
            "calibration" => false,
            "calibration_range" => [
                "min" => 0,
                "max" => 0
            ],
            "formatted" => "N/A"
        ];
    }
    
    echo json_encode(["analog_inputs" => $analogInputs]);
}

function handleSpecificAnalogInput($method, $inputId) {
    if ($method !== 'GET') {
        http_response_code(405);
        echo json_encode(["error" => "Method not allowed"]);
        return;
    }
    
    // Validate input ID
    if ($inputId < 1 || $inputId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid analog input ID. Must be between 1-4"]);
        return;
    }
    
    $inputIndex = $inputId;
    global $con;
    
    // Fetch device type
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    
    // Fetch specific analog input
    $stmt = $con->prepare("SELECT * FROM analog_input WHERE id = ?");
    $stmt->bind_param("i", $inputIndex);
    $stmt->execute();
    $result = $stmt->get_result();
    
    if ($result->num_rows === 0) {
        http_response_code(404);
        echo json_encode(["error" => "Analog input not found"]);
        return;
    }
    
    $row = $result->fetch_assoc();
    
    $value = 0;
    $real = $row['real_value'];
    $min  = $row['cali_min'];
    $max  = $row['cali_max'];
    $isCalibrated = $row['calibration'];
    $unit = "";

    if ($deviceType == 0) { // 4–20mA
        $value = $isCalibrated
            ? 16 * ($real - $min) / ($max - $min)
            : 20 * $real / 0x7FFF;
        $unit = "mA";
    } elseif ($deviceType == 1) { // 0–10V
        $value = $isCalibrated
            ? 10 * 16 * ($real - $min) / ($max - $min)
            : 10 * $real / 0x7FFF;
        $unit = "V";
    }
    
    echo json_encode([
        "id" => $inputId,
        "name" => "AnalogInput-$inputId",
        "raw_value" => (int)$real,
        "calibrated_value" => round($value, 3),
        "unit" => $unit,
        "calibration" => (bool)$isCalibrated,
        "calibration_range" => [
            "min" => (float)$min,
            "max" => (float)$max
        ],
        "formatted" => round($value, 3) . " " . $unit,
        "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
        "timestamp" => date('c')
    ]);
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
    
    // Fetch analog input values
    $analogQuery = "SELECT * FROM analog_input ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogData = [];
    
    while ($row = mysqli_fetch_assoc($analogResult)) {
        $inputNumber = $row['id'] + 1;
        $value = 0;
        $real = $row['real_value'];
        $min  = $row['cali_min'];
        $max  = $row['cali_max'];
        $isCalibrated = $row['calibration'];
        $unit = "";

        if ($deviceType == 0) { // 4–20mA
            $value = $isCalibrated
                ? 16 * ($real - $min) / ($max - $min)
                : 20 * $real / 0x7FFF;
            $unit = "mA";
        } elseif ($deviceType == 1) { // 0–10V
            $value = $isCalibrated
                ? 10 * 16 * ($real - $min) / ($max - $min)
                : 10 * $real / 0x7FFF;
            $unit = "V";
        }
        
        $analogData["AnalogInput-$inputNumber"] = round($value, 3) . " " . $unit;
    }
    
    // Fill remaining slots
    for ($i = count($analogData) + 1; $i <= 4; $i++) {
        $analogData["AnalogInput-$i"] = "N/A";
    }
    
    echo json_encode([
        "device" => "RLH Analog Input",
        "device_type" => $deviceType == 0 ? "4-20mA" : "0-10V",
        "analog_inputs" => $analogData,
        "timestamp" => date('c')
    ]);
}

function showHelp() {
    $baseUrl = "http://" . $_SERVER['HTTP_HOST'];
    
    echo json_encode([
        "api" => "RLH Analog Input REST API",
        "version" => "1.0",
        "description" => "API for reading analog input values (4-20mA or 0-10V)",
        "endpoints" => [
            "GET  /" => "This help message",
            "GET  /analoginput" => "Get all analog inputs with detailed information",
            "GET  /analoginput/{id}" => "Get specific analog input details (1-4)",
            "GET  /status" => "Get device status with analog inputs"
        ],
        "authentication" => "Bearer token in Authorization header",
        "examples" => [
            "Get help" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/?help'",
            "Get all analog inputs" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/analoginput'",
            "Get specific analog input" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/analoginput/1'",
            "Get device status" => "curl -H 'Authorization: Bearer your-token' '$baseUrl/status'"
        ],
        "analoginput_specifications" => [
            "available_inputs" => ["AnalogInput-1", "AnalogInput-2", "AnalogInput-3", "AnalogInput-4"],
            "total_inputs" => 4,
            "device_types" => [
                "0" => "4-20mA current input",
                "1" => "0-10V voltage input"
            ],
            "data_format" => [
                "raw_value" => "Raw ADC value (0-32767)",
                "calibrated_value" => "Calibrated physical value",
                "unit" => "Measurement unit (mA or V)",
                "calibration" => "Whether calibration is enabled",
                "calibration_range" => "Calibration min/max values"
            ]
        ],
        "troubleshooting" => [
            "check_authentication" => "Verify Bearer token is correct",
            "check_api_status" => "Ensure REST API is enabled in database",
            "valid_input_range" => "Input IDs must be between 1-4",
            "note" => "This API provides read-only access to analog inputs"
        ]
    ]);
}

$con->close();
?>