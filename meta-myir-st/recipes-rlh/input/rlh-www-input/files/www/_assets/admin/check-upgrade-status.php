<?php
// _assets/admin/check-upgrade-status.php

header('Content-Type: application/json');

// 检查是否有dd进程在运行
function checkDDProcess() {
    // 方法1: 查找所有dd进程
    $pids = [];
    exec("pgrep -x dd", $pids, $returnCode);
    
    if (!empty($pids)) {
        // 找到dd进程
        return [
            'running' => true,
            'pid' => (int)$pids[0], // 返回第一个找到的pid
            'all_pids' => $pids,
            'count' => count($pids),
            'method' => 'pgrep'
        ];
    }
    
    // 方法2: 使用ps查找所有dd进程
    $output = [];
    exec("ps aux | grep '^[^ ]*[ ]*[0-9].*dd' | grep -v grep", $output, $returnCode);
    
    if (!empty($output)) {
        $ddPids = [];
        foreach ($output as $line) {
            $parts = preg_split('/\s+/', $line);
            if (count($parts) >= 2 && is_numeric($parts[1])) {
                $ddPids[] = (int)$parts[1];
            }
        }
        
        if (!empty($ddPids)) {
            return [
                'running' => true,
                'pid' => $ddPids[0],
                'all_pids' => $ddPids,
                'count' => count($ddPids),
                'method' => 'ps'
            ];
        }
    }
    
    return [
        'running' => false,
        'pid' => null,
        'all_pids' => [],
        'count' => 0,
        'method' => 'none'
    ];
}

// 主逻辑
$ddStatus = checkDDProcess();

echo json_encode([
    'success' => true,
    'is_dd_running' => $ddStatus['running'],
    'dd_pid' => $ddStatus['pid'],
    'dd_pids' => $ddStatus['all_pids'],
    'dd_count' => $ddStatus['count']
]);

exit;