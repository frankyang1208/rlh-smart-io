<?php
require '_assets/includes/db-connection-include.php';

$con = new mysqli($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if ($con->connect_errno) {
    echo json_encode(['error' => $con->connect_error]);
    exit;
}

function fetchData($con, $table) {
    $sql = "SELECT voltage_value, record_time FROM $table ORDER BY record_time DESC LIMIT 24";
    $result = $con->query($sql);
    $data = [];
    if ($result) {
        $rows = $result->fetch_all(MYSQLI_ASSOC);
        $rows = array_reverse($rows);
        foreach ($rows as $row) {
            $data[] = [
                'voltage' => (float)$row['voltage_value'],
                'time' => date('H:i', strtotime($row['record_time']))
            ];
        }
    }
    return $data;
}

// Fetch data from each channel
$channels = [
    'ch1' => fetchData($con, 'analog_output_ch1'),
    'ch2' => fetchData($con, 'analog_output_ch2'),
    'ch3' => fetchData($con, 'analog_output_ch3'),
    'ch4' => fetchData($con, 'analog_output_ch4'),
];

// Collect all unique timestamps from all channels
// Use ch1 as the reference for time labels (or whichever is most reliable)
$timeLabels = array_map(function($entry) {
    return $entry['time'];
}, $channels['ch1']);

// Map channel voltages aligned to $timeLabels, fill missing with null
function mapChannelToLabels($channel, $labels) {
    $map = [];
    foreach ($labels as $label) {
        $found = null;
        foreach ($channel as $entry) {
            if ($entry['time'] === $label) {
                $found = $entry['voltage'];
                break;
            }
        }
        $map[] = $found;
    }
    return $map;
}

$voltages = [];
foreach ($channels as $channel) {
    $voltages[] = mapChannelToLabels($channel, $timeLabels);
}

header('Content-Type: application/json');
echo json_encode([
    'timeLabels' => $timeLabels,
    'voltages' => $voltages
]);
exit();
