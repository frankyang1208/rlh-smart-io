<?php

header('Content-Type: application/json');

require '_assets/includes/db-connection-include.php';

/*
---------------------------------------------------
DATABASE CONNECTION
---------------------------------------------------
*/

$con = mysqli_connect(
    $DATABASE_HOST,
    $DATABASE_USER,
    $DATABASE_PASS,
    $DATABASE_NAME
);

if (mysqli_connect_errno()) {

    http_response_code(500);

    echo json_encode([
        "success" => false,
        "error" => "Database connection failed",
        "details" => mysqli_connect_error()
    ]);

    exit();
}

/*
---------------------------------------------------
GET ACTION
---------------------------------------------------
*/

$action = isset($_GET['action'])
    ? $_GET['action']
    : '';

/*
---------------------------------------------------
ROUTING
---------------------------------------------------
*/

switch ($action) {

    case 'get_messages':
        getMessages($con);
        break;

    case 'delete_message':
        deleteMessage($con);
        break;

    case 'clear_all':
        clearAllMessages($con);
        break;

    case 'delete_processed':
        deleteProcessedMessages($con);
        break;

    default:

        http_response_code(400);

        echo json_encode([
            "success" => false,
            "error" => "Unknown action"
        ]);

        break;
}

/*
---------------------------------------------------
GET MESSAGES
---------------------------------------------------
*/

function getMessages($con)
{

    $sql = "
        SELECT
            id,
            protocol,
            payload,
            processed,
            received_at
        FROM cle_incoming_messages
        ORDER BY received_at DESC
        LIMIT 30
    ";

    $result = mysqli_query($con, $sql);

    if (!$result) {

        http_response_code(500);

        echo json_encode([
            "success" => false,
            "error" => mysqli_error($con)
        ]);

        return;
    }

    $messages = [];

    while ($row = mysqli_fetch_assoc($result)) {

        $payloadString = $row['payload'];

        $decoded = json_decode($payloadString, true);

        if (json_last_error() === JSON_ERROR_NONE) {

            $row['payload'] = $decoded;

        } else {

            $row['payload'] = [
                "raw_message" => $payloadString
            ];
        }

        $row['processed'] = (bool)$row['processed'];

        $messages[] = $row;
    }

    echo json_encode([
        "success" => true,
        "count" => count($messages),
        "messages" => $messages
    ]);
}

/*
---------------------------------------------------
DELETE SINGLE MESSAGE
---------------------------------------------------
*/

function deleteMessage($con)
{
    // Only allow POST requests
    if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
        http_response_code(405);
        echo json_encode([
            "success" => false,
            "error" => "Method not allowed. Use POST."
        ]);
        return;
    }

    // Get input data
    $input = json_decode(file_get_contents('php://input'), true);
    
    if (!$input) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Invalid JSON input"
        ]);
        return;
    }

    $message_id = isset($input['message_id']) 
        ? (int)$input['message_id'] 
        : 0;

    if ($message_id <= 0) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Invalid message ID"
        ]);
        return;
    }

    // Check if message exists
    $check_sql = "SELECT id FROM cle_incoming_messages WHERE id = $message_id";
    $check_result = mysqli_query($con, $check_sql);

    if (!$check_result || mysqli_num_rows($check_result) === 0) {
        http_response_code(404);
        echo json_encode([
            "success" => false,
            "error" => "Message not found"
        ]);
        return;
    }

    // Delete the message
    $delete_sql = "DELETE FROM cle_incoming_messages WHERE id = $message_id";
    $result = mysqli_query($con, $delete_sql);

    if (!$result) {
        http_response_code(500);
        echo json_encode([
            "success" => false,
            "error" => mysqli_error($con)
        ]);
        return;
    }

    echo json_encode([
        "success" => true,
        "message" => "Message deleted successfully",
        "message_id" => $message_id
    ]);
}

/*
---------------------------------------------------
CLEAR ALL MESSAGES
---------------------------------------------------
*/

function clearAllMessages($con)
{
    // Only allow POST requests
    if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
        http_response_code(405);
        echo json_encode([
            "success" => false,
            "error" => "Method not allowed. Use POST."
        ]);
        return;
    }

    // Optional: Add confirmation check
    $input = json_decode(file_get_contents('php://input'), true);
    $confirm = isset($input['confirm']) ? $input['confirm'] : false;

    if (!$confirm) {
        http_response_code(400);
        echo json_encode([
            "success" => false,
            "error" => "Confirmation required. Set confirm=true"
        ]);
        return;
    }

    $sql = "TRUNCATE TABLE cle_incoming_messages";
    $result = mysqli_query($con, $sql);

    if (!$result) {
        http_response_code(500);
        echo json_encode([
            "success" => false,
            "error" => mysqli_error($con)
        ]);
        return;
    }

    echo json_encode([
        "success" => true,
        "message" => "All messages cleared successfully"
    ]);
}

/*
---------------------------------------------------
DELETE PROCESSED MESSAGES
---------------------------------------------------
*/

function deleteProcessedMessages($con)
{
    // Only allow POST requests
    if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
        http_response_code(405);
        echo json_encode([
            "success" => false,
            "error" => "Method not allowed. Use POST."
        ]);
        return;
    }

    $sql = "DELETE FROM cle_incoming_messages WHERE processed = 1";
    $result = mysqli_query($con, $sql);

    if (!$result) {
        http_response_code(500);
        echo json_encode([
            "success" => false,
            "error" => mysqli_error($con)
        ]);
        return;
    }

    $count = mysqli_affected_rows($con);

    echo json_encode([
        "success" => true,
        "message" => "Deleted $count processed messages",
        "count" => $count
    ]);
}

/*
---------------------------------------------------
CLOSE CONNECTION
---------------------------------------------------
*/

mysqli_close($con);

?>