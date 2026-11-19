<?php
// check-file.php

header('Content-Type: application/json; charset=utf-8');

$filename = $_GET['filename'] ?? '';

if (empty($filename) || !preg_match('/\.ext4$/i', $filename)) {
    echo json_encode(['success' => false, 'error' => 'Invalid filename']);
    exit;
}

$filename = basename($filename);
$filePath = '/usr/local/update/' . $filename;

$exists = file_exists($filePath);
$size = $exists ? filesize($filePath) : 0;

echo json_encode([
    'success' => true,
    'exists' => $exists,
    'filename' => $filename,
    'file_path' => $filePath,
    'size' => $size,
    'size_mb' => round($size / 1024 / 1024, 2)
]);

exit;
?>