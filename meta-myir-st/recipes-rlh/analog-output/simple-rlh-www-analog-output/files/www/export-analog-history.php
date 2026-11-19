<?php
require '_assets/includes/db-connection-include.php';
session_start();

if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

$con = new mysqli($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if ($con->connect_errno) {
    die('Failed to connect to MySQL: ' . $con->connect_error);
}

function fetchData($con, $table) {
    $sql = "SELECT voltage_value, record_time FROM $table ORDER BY record_time DESC LIMIT 24";
    $result = $con->query($sql);
    $data = [];
    if ($result) {
        $rows = $result->fetch_all(MYSQLI_ASSOC);
        $rows = array_reverse($rows); // To get ascending time order
        foreach ($rows as $row) {
            $data[] = [
                'voltage' => (float)$row['voltage_value'],
                'time' => date('H:i', strtotime($row['record_time']))
            ];
        }
    }
    return $data;
}

// Fetch all channels
$channels = [
    'ch1' => fetchData($con, 'analog_output_ch1'),
    'ch2' => fetchData($con, 'analog_output_ch2'),
    'ch3' => fetchData($con, 'analog_output_ch3'),
    'ch4' => fetchData($con, 'analog_output_ch4'),
];

// Time labels from ch1 (assumed most reliable)
$timeLabels = array_map(function($entry) {
    return $entry['time'];
}, $channels['ch1']);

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

// Build rows: time + voltages
$ao1 = mapChannelToLabels($channels['ch1'], $timeLabels);
$ao2 = mapChannelToLabels($channels['ch2'], $timeLabels);
$ao3 = mapChannelToLabels($channels['ch3'], $timeLabels);
$ao4 = mapChannelToLabels($channels['ch4'], $timeLabels);

// === Output as CSV ===
header('Content-Type: text/csv');
header('Content-Disposition: attachment;filename="analog_output_history.csv"');

$output = fopen('php://output', 'w');
fputcsv($output, ['Time', 'AO1', 'AO2', 'AO3', 'AO4']);

for ($i = 0; $i < count($timeLabels); $i++) {
    fputcsv($output, [
        $timeLabels[$i],
        $ao1[$i] ?? '',
        $ao2[$i] ?? '',
        $ao3[$i] ?? '',
        $ao4[$i] ?? ''
    ]);
}

fclose($output);
$con->close();
exit;
?>
