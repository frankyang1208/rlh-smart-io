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

if ($REST_ENABLED === 0) {
    http_response_code(403);
    echo json_encode(["error" => "REST API is disabled"]);
    exit();
}

$headers = getallheaders();
if (!isset($headers['Authorization']) || $headers['Authorization'] !== "Bearer $API_KEY") {
    http_response_code(401);
    echo json_encode(["error" => "Unauthorized"]);
    exit();
}

$method = $_SERVER['REQUEST_METHOD'];

// Help via query parameter
if (isset($_GET['help'])) {
    showHelp();
    exit();
}

$requestUri = parse_url($_SERVER['REQUEST_URI'], PHP_URL_PATH);
$path = trim($requestUri, '/');

// Routing – include both analog input and output if this file handles both
// For this example we focus on analog input
switch (true) {
    case $path === 'help':                  // explicit /help
        if ($method === 'GET') {
            showHelp();
        } else {
            http_response_code(405);
            echo json_encode(["error" => "Method not allowed. Use GET."]);
        }
        break;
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
                "GET /analoginput",
                "GET /analoginput/{id}",
                "GET /status",
                "GET /?help"
            ]
        ]);
        break;
}

// ---------- Analog Input Handlers ----------

function handleAnalogInput($method) {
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
    
    $analogQuery = "SELECT * FROM analog_input ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogInputs = [];
    while ($row = mysqli_fetch_assoc($analogResult)) {
        $inputId = $row['id']; // id is 1,2,3,4
        $real = (int)$row['real_value'];
        $min  = (float)$row['cali_min'];
        $max  = (float)$row['cali_max'];
        $isCalibrated = (bool)$row['calibration'];
        $value = 0;
        $unit = "";
        
        if ($deviceType == 0) { // 4-20mA
            $value = $isCalibrated
                ? 16 * ($real - $min) / ($max - $min) + 4
                : 20 * $real / 0x7FFF;
            $unit = "mA";
        } elseif ($deviceType == 1) { // 0-10V
            $value = $isCalibrated
                ? 10 * ($real - $min) / ($max - $min); //10 * 16 * ($real - $min) / ($max - $min)
                : 10 * $real / 0x7FFF;
            $unit = "V";
        }
        
        $analogInputs[] = [
            "id" => $inputId,
            "name" => "AnalogInput-$inputId",
            "raw_value" => $real,
            "calibrated_value" => round($value, 3),
            "unit" => $unit,
            "calibration" => $isCalibrated,
            "calibration_range" => ["min" => $min, "max" => $max],
            "formatted" => round($value, 3) . " " . $unit
        ];
    }
    
    // Ensure exactly 4 entries (if less exist, fill with placeholders)
    while (count($analogInputs) < 4) {
        $id = count($analogInputs) + 1;
        $analogInputs[] = [
            "id" => $id,
            "name" => "AnalogInput-$id",
            "raw_value" => 0,
            "calibrated_value" => 0,
            "unit" => "N/A",
            "calibration" => false,
            "calibration_range" => ["min" => 0, "max" => 0],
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
    
    $inputId = (int)$inputId;
    if ($inputId < 1 || $inputId > 4) {
        http_response_code(400);
        echo json_encode(["error" => "Invalid analog input ID. Must be between 1-4"]);
        return;
    }
    
    global $con;
    
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    
    $stmt = $con->prepare("SELECT * FROM analog_input WHERE id = ?");
    $stmt->bind_param("i", $inputId);
    $stmt->execute();
    $result = $stmt->get_result();
    
    if ($result->num_rows === 0) {
        http_response_code(404);
        echo json_encode(["error" => "Analog input not found"]);
        return;
    }
    
    $row = $result->fetch_assoc();
    $real = (int)$row['real_value'];
    $min  = (float)$row['cali_min'];
    $max  = (float)$row['cali_max'];
    $isCalibrated = (bool)$row['calibration'];
    $value = 0;
    $unit = "";
    
    if ($deviceType == 0) { // 4-20mA
        $value = $isCalibrated
            ? 16 * ($real - $min) / ($max - $min) + 4
            : 20 * $real / 0x7FFF;
        $unit = "mA";
    } elseif ($deviceType == 1) { // 0-10V
        $value = $isCalibrated
            ? 10 * ($real - $min) / ($max - $min)
            : 10 * $real / 0x7FFF;
        $unit = "V";
    }
    
    echo json_encode([
        "id" => $inputId,
        "name" => "AnalogInput-$inputId",
        "raw_value" => $real,
        "calibrated_value" => round($value, 3),
        "unit" => $unit,
        "calibration" => $isCalibrated,
        "calibration_range" => ["min" => $min, "max" => $max],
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
    
    $deviceQuery = "SELECT device_type FROM device LIMIT 1";
    $deviceResult = mysqli_query($con, $deviceQuery);
    $deviceRow = mysqli_fetch_assoc($deviceResult);
    $deviceType = $deviceRow['device_type'] ?? 0;
    
    $analogQuery = "SELECT * FROM analog_input ORDER BY id LIMIT 4";
    $analogResult = mysqli_query($con, $analogQuery);
    
    $analogData = [];
    while ($row = mysqli_fetch_assoc($analogResult)) {
        $inputId = $row['id'];
        $real = (int)$row['real_value'];
        $min  = (float)$row['cali_min'];
        $max  = (float)$row['cali_max'];
        $isCalibrated = (bool)$row['calibration'];
        $value = 0;
        $unit = "";
        
        if ($deviceType == 0) {
            $value = $isCalibrated
                ? 16 * ($real - $min) / ($max - $min) + 4
                : 20 * $real / 0x7FFF;
            $unit = "mA";
        } elseif ($deviceType == 1) {
            $value = $isCalibrated
                ? 10 * ($real - $min) / ($max - $min)
                : 10 * $real / 0x7FFF;
            $unit = "V";
        }
        $analogData["AnalogInput-$inputId"] = round($value, 3) . " " . $unit;
    }
    
    // Fill missing slots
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
        "description" => "Read-only API for reading analog input values (4-20mA or 0-10V)",
        "endpoints" => [
            "GET  /" => "This help message",
            "GET  /help" => "This help message",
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
        "specifications" => [
            "available_inputs" => ["AnalogInput-1", "AnalogInput-2", "AnalogInput-3", "AnalogInput-4"],
            "total_inputs" => 4,
            "device_types" => [
                "0" => "4-20mA current input",
                "1" => "0-10V voltage input"
            ],
            "fields" => [
                "raw_value" => "Raw ADC reading (0-32767)",
                "calibrated_value" => "Physical value after calibration",
                "unit" => "mA or V",
                "calibration" => "true/false – whether calibration is active",
                "calibration_range" => "min/max used for calibration"
            ]
        ],
        "troubleshooting" => [
            "check_authentication" => "Verify Bearer token matches database",
            "check_api_status" => "Ensure rest_api = 1 in web table",
            "valid_id" => "IDs 1-4 only",
            "note" => "This API is read-only; no writes are possible."
        ]
    ]);
}

$con->close();
?>