<?php
// _assets/admin/exec-dd-upgrade.php

session_start();
header('Content-Type: application/json');

// 验证权限（暂时注释掉）
// if (!isset($_SESSION['loggedin']) || $_SESSION['id'] == 2) {
//     echo json_encode(['success' => false, 'error' => 'Unauthorized']);
//     exit;
// }

error_reporting(0);
ini_set('display_errors', 0);
set_time_limit(0);  // 设置为 0 表示无限制
ini_set('memory_limit', '512M');

// 立即返回响应，避免 HTTP 超时
echo json_encode([
    'success' => true,
    'message' => 'Upgrade process started in background',
    'timestamp' => date('Y-m-d H:i:s'),
    'pid' => getmypid()
]);

// 刷新输出缓冲区
flush();
if (function_exists('fastcgi_finish_request')) {
    fastcgi_finish_request();  // 结束请求，让脚本在后台继续执行
}

// 从这里开始在后台执行
ob_start();

try {
    // 执行固件升级脚本
    $command = "sudo /usr/bin/dd-upgrade.sh 2>&1";
    
    $output = [];
    $return_var = 0;
    
    // 执行命令
    exec($command, $output, $return_var);
    
    // 将输出保存到文件，以便前端查询
    $logFile = '/tmp/upgrade_' . date('Ymd_His') . '.log';
    file_put_contents($logFile, implode("\n", $output));
    
    // 保存结果状态
    $statusFile = '/tmp/upgrade_status.json';
    file_put_contents($statusFile, json_encode([
        'success' => ($return_var === 0),
        'return_code' => $return_var,
        'output_file' => $logFile,
        'completed_at' => date('Y-m-d H:i:s')
    ]));
    
} catch (Exception $e) {
    // 记录错误
    error_log("Upgrade error: " . $e->getMessage());
}

ob_end_clean();
exit;
?>