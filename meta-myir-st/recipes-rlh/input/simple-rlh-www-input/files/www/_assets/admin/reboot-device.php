<?php
// _assets/admin/reboot-device.php
header('Content-Type: application/json');

// 直接调用非交互式脚本
try {
    $output = [];
    $returnCode = 0;
    
    // 执行非交互式切换并重启
    exec('sudo -n /usr/bin/switch-boot-partition.sh switch 2>&1', $output, $returnCode);
    
    if ($returnCode !== 0) {
        $errorMsg = implode("\n", $output);
        
        // 分析常见错误
        $details = '';
        if (strpos($errorMsg, 'sudo: a password is required') !== false) {
            $details = 'sudo requires password. Check sudoers configuration.';
        } elseif (strpos($errorMsg, 'Permission denied') !== false) {
            $details = 'Permission denied. Check script permissions.';
        }
        
        http_response_code(500);
        echo json_encode([
            'success' => false,
            'error' => 'Failed to switch boot partition',
            'details' => $details ?: $errorMsg,
            'output' => $errorMsg,
            'returnCode' => $returnCode
        ]);
        exit;
    }
    
    // 如果成功，返回成功消息
    echo json_encode([
        'success' => true,
        'message' => 'Boot partition switched and reboot initiated',
        'output' => implode("\n", $output),
        'timestamp' => date('Y-m-d H:i:s')
    ]);
    
} catch (Exception $e) {
    http_response_code(500);
    echo json_encode([
        'success' => false,
        'error' => 'System error: ' . $e->getMessage()
    ]);
}
?>