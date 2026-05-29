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

    // case 'get_rules':
    //     getRules($con);
    //     break;

    default:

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
        LIMIT 20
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
GET RULES
---------------------------------------------------
*/

// function getRules($con)
// {
// 
//     $sql = "
//         SELECT *
//         FROM cle_rules
//         ORDER BY priority DESC
//     ";
// 
//     $result = mysqli_query($con, $sql);
// 
//     if (!$result) {
// 
//         echo json_encode([
//             "success" => false,
//             "error" => mysqli_error($con)
//         ]);
// 
//         return;
//     }
// 
//     $rules = [];
// 
//     while ($row = mysqli_fetch_assoc($result)) {
// 
//         $rules[] = $row;
//     }
// 
//     echo json_encode([
//         "success" => true,
//         "rules" => $rules
//     ]);
// }

/*
---------------------------------------------------
CLOSE CONNECTION
---------------------------------------------------
*/

mysqli_close($con);

?>