<?php
// _assets/admin/cleanup-upgrade.php

header('Content-Type: application/json');

$cleanedFiles = [];

// 清理超过2小时的状态文件
$oldTime = time() - 7200; // 2小时前

// 清理状态文件
if (file_exists('/tmp/upgrade_status.json') && filemtime('/tmp/upgrade_status.json') < $oldTime) {
    unlink('/tmp/upgrade_status.json');
    $cleanedFiles[] = 'upgrade_status.json';
}

// 清理日志文件
$logFiles = glob('/tmp/upgrade_*.log');
foreach ($logFiles as $file) {
    if (filemtime($file) < $oldTime) {
        unlink($file);
        $cleanedFiles[] = basename($file);
    }
}

// 清理PID文件
if (file_exists('/tmp/upgrade.pid')) {
    $pid = trim(file_get_contents('/tmp/upgrade.pid'));
    if (!$pid || !file_exists("/proc/$pid")) {
        unlink('/tmp/upgrade.pid');
        $cleanedFiles[] = 'upgrade.pid';
    }
}

echo json_encode([
    'success' => true,
    'message' => 'Cleanup completed',
    'cleaned_files' => $cleanedFiles,
    'count' => count($cleanedFiles),
    'timestamp' => date('Y-m-d H:i:s')
]);
?>