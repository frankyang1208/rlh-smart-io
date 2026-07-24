<?php
// _assets/admin/admin-console-exec.php
// Allows cat on ALL files except the most sensitive ones

require '../includes/db-connection-include.php';

session_start();

// Autocomplete handling
$is_autocomplete = isset($_GET['autocomplete']) && $_GET['autocomplete'] == 1;
if ($is_autocomplete) {
    handleAutocomplete();
    exit();
}

function handleAutocomplete() {
    global $_SESSION;
    if (!isset($_GET['partial']) || empty(trim($_GET['partial']))) {
        echo json_encode(['suggestions' => []]);
        exit();
    }
    $partial = trim($_GET['partial']);
    $cwd = $_SESSION['console_cwd'] ?? getcwd();
    preg_match('/[\s]*([^\s]+)$/', $partial, $matches);
    $last_word = isset($matches[1]) ? $matches[1] : '';
    if (empty($last_word)) {
        echo json_encode(['suggestions' => []]);
        exit();
    }
    $suggestions = [];
    if (strpos($last_word, '/') !== false || strpos($last_word, '.') === 0) {
        $dir = dirname($last_word);
        $base = basename($last_word);
        if ($dir === '.') {
            $search_dir = $cwd;
        } elseif ($dir[0] === '/') {
            $search_dir = $dir;
        } else {
            $search_dir = $cwd . '/' . $dir;
        }
        if (is_dir($search_dir)) {
            $files = scandir($search_dir);
            foreach ($files as $file) {
                if ($file === '.' || $file === '..') continue;
                if ($base === '' || strpos($file, $base) === 0) {
                    $full_path = ($dir === '.' ? '' : $dir . '/') . $file;
                    if (is_dir($search_dir . '/' . $file)) {
                        $full_path .= '/';
                    }
                    $suggestions[] = $full_path;
                }
            }
        }
    } else {
        $common_commands = [
            'ls', 'ls -la', 'ls -l', 'pwd', 'cd', 'cd ..', 'cd /tmp', 'cd ~',
            'cat', 'head', 'tail', 'grep', 'find', 'echo', 'df -h', 'free -m',
            'ps aux', 'top', 'uptime', 'whoami', 
            'systemctl status', 'systemctl restart', 'systemctl stop', 'systemctl start',
            'clear', 'history', 'help'
        ];
        foreach ($common_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0) {
                $suggestions[] = $cmd;
            }
        }
        $allowed_commands = ['ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 
                             'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl'];
        foreach ($allowed_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0 && !in_array($cmd, $suggestions)) {
                $suggestions[] = $cmd;
            }
        }
    }
    $suggestions = array_slice($suggestions, 0, 20);
    echo json_encode(['suggestions' => $suggestions]);
    exit();
}

// Initialize persistent working directory
if (!isset($_SESSION['console_cwd'])) {
    $_SESSION['console_cwd'] = getcwd();
}

// Authentication checks
if (!isset($_SESSION['loggedin'])) {
    header('Content-Type: application/json');
    echo json_encode(['success' => false, 'error' => 'Authentication required.']);
    exit();
}
if ($_SESSION['id'] == 2) {
    header('Content-Type: application/json');
    echo json_encode(['success' => false, 'error' => 'Guest users cannot execute commands.']);
    exit();
}

// Only POST requests
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    echo json_encode(['success' => false, 'error' => 'Method not allowed']);
    exit();
}
if (!isset($_POST['linux_cmd']) || empty(trim($_POST['linux_cmd']))) {
    echo json_encode(['success' => false, 'error' => 'No command provided']);
    exit();
}

$raw_command = trim($_POST['linux_cmd']);

// ============================================================
// SIMPLIFIED SECURITY - WHITELIST ONLY
// ============================================================

// 1. BLOCK COMMAND CHAINING (always block)
if (preg_match('/[;&|]{2,}/', $raw_command) || 
    preg_match('/\|\s*$/', $raw_command) || 
    preg_match('/`[^`]*`/', $raw_command) || 
    preg_match('/\$\([^)]*\)/', $raw_command)) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => 'Command chaining or substitution is not allowed.',
        'cwd' => $_SESSION['console_cwd']
    ]);
    exit();
}

// 2. GET COMMAND BASE
$cmd_parts = explode(' ', trim($raw_command));
$base_command = strtolower($cmd_parts[0]);

// 3. ALLOWED COMMANDS
$allowed_commands = [
    'ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 
    'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl'
];

if (!in_array($base_command, $allowed_commands)) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => "Command '$base_command' is not allowed",
        'cwd' => $_SESSION['console_cwd']
    ]);
    exit();
}

// 4. HANDLE cat COMMAND - ALLOW ALL FILES EXCEPT THE MOST SENSITIVE
if ($base_command === 'cat') {
    // Get the file parameter
    if (count($cmd_parts) < 2) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'cat requires a file parameter',
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // Get file (skip options like -n)
    $file_index = 1;
    if (count($cmd_parts) > 2 && strpos($cmd_parts[1], '-') === 0) {
        $file_index = 2;
    }
    $file = $cmd_parts[$file_index] ?? '';
    
    if (empty($file)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'cat requires a file parameter',
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // Resolve full path
    if ($file[0] === '/') {
        $full_path = $file;
    } else {
        $full_path = $_SESSION['console_cwd'] . '/' . $file;
    }
    
    // Normalize path
    $real_path = realpath($full_path);
    
    // If file doesn't exist
    if ($real_path === false) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "File not found: $file",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // ONLY BLOCK EXTREMELY SENSITIVE FILES
    $blocked_files = [
        '/etc/shadow',
        '/etc/gshadow',
        '/etc/sudoers',
        '/etc/ssh/ssh_host_rsa_key',
        '/etc/ssh/ssh_host_dsa_key',
        '/etc/ssh/ssh_host_ecdsa_key',
        '/etc/ssh/ssh_host_ed25519_key',
        '/root/.ssh/id_rsa',
        '/root/.ssh/id_dsa',
        '/root/.ssh/id_ecdsa',
        '/root/.ssh/id_ed25519',
        '/root/.bash_history',
        '/root/.mysql_history'
    ];
    
    foreach ($blocked_files as $blocked) {
        if ($real_path === $blocked || strpos($real_path, $blocked) === 0) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "Access to sensitive file not allowed: " . basename($real_path),
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
    }
    
    // BLOCK BINARY DIRECTORIES
    $blocked_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin', '/proc', '/sys', '/dev'];
    foreach ($blocked_dirs as $dir) {
        if (strpos($real_path, $dir) === 0) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "Access to system directory not allowed",
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
    }
    
    // ALLOW ALL OTHER FILES - No source code blocking!
    // PHP files, config files, everything else is allowed
    
    // Check file size (max 1MB)
    if (filesize($real_path) > 1048576) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "File too large (max 1MB)",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // Check if readable
    if (!is_readable($real_path)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "File not readable",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // Check if directory
    if (is_dir($real_path)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "Cannot cat a directory",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 5. HANDLE OTHER COMMANDS (systemctl, cd, etc)
if ($base_command === 'systemctl') {
    $allowed_systemctl = ['status', 'show', 'is-active', 'is-enabled', 'is-failed', 'list-units', 'list-unit-files', 'cat', 'help', 'restart', 'stop', 'start', 'reload', 'enable', 'disable'];
    $allowed_services = ['nginx', 'httpd', 'mariadb', 'mysql', 'memcached', 'cron', 'fail2ban', 'ufw', 'networking', 'network-manager'];
    
    if (count($cmd_parts) >= 2) {
        $action = strtolower($cmd_parts[1]);
        if (!in_array($action, $allowed_systemctl)) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "systemctl $action not allowed",
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
        
        $dangerous = ['restart', 'stop', 'start', 'enable', 'disable'];
        if (in_array($action, $dangerous) && count($cmd_parts) >= 3) {
            $service = strtolower($cmd_parts[2]);
            if (!in_array($service, $allowed_services)) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "Service '$service' not in whitelist",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
    }
}

// 6. CD COMMAND
if ($base_command === 'cd') {
    $target = isset($cmd_parts[1]) ? trim($cmd_parts[1]) : '';
    
    if ($target === '' || $target === '~' || $target === '~/') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    } elseif ($target[0] === '/') {
        $new_dir = $target;
    } else {
        $new_dir = $_SESSION['console_cwd'] . '/' . $target;
    }
    
    // Block dangerous dirs
    $blocked = ['/usr', '/bin', '/sbin', '/proc', '/sys', '/dev'];
    foreach ($blocked as $dir) {
        if (strpos($new_dir, $dir) === 0) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "Access to system directory not allowed",
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
    }
    
    $parts = explode('/', $new_dir);
    $resolved = [];
    foreach ($parts as $part) {
        if ($part === '' || $part === '.') continue;
        if ($part === '..') array_pop($resolved);
        else $resolved[] = $part;
    }
    $clean_dir = '/' . implode('/', $resolved);
    
    if (is_dir($clean_dir) && is_readable($clean_dir)) {
        $_SESSION['console_cwd'] = $clean_dir;
        header('Content-Type: application/json');
        echo json_encode([
            'success' => true,
            'stdout' => "Changed to: " . $clean_dir,
            'cwd' => $clean_dir
        ]);
        exit();
    } else {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "Directory not found: $target",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 7. BLOCK DANGEROUS COMMANDS (for everything except cat)
$blocked_patterns = [
    '/rm\s+/i', '/unlink\s+/i', '/del\s+/i', '/erase\s+/i', '/shred\s+/i',
    '/trash\s+/i', '/delete\s+/i', '/remove\s+/i', '/touch\s+/i',
    '/mv\s+/i', '/rename\s+/i', '/cp\s+/i', '/ln\s+/i',
    '/rmdir\s+/i', '/mkdir\s+/i', '/chmod\s+/i', '/chown\s+/i', '/chgrp\s+/i',
    '/>[\s]*[\w\/\.]+/i', '/>>[\s]*[\w\/\.]+/i',
    '/wget\s+/i', '/curl\s+/i', '/scp\s+/i', '/rsync\s+/i',
    '/nc\s+/i', '/netcat\s+/i', '/telnet\s+/i', '/ssh\s+/i',
    '/ftp\s+/i', '/sftp\s+/i', '/traceroute\s+/i', '/ping\s+/i',
    '/nmap\s+/i', '/nslookup\s+/i', '/dig\s+/i', '/host\s+/i',
    '/iptables\s+/i', '/ufw\s+/i',
    '/useradd\s+/i', '/usermod\s+/i', '/userdel\s+/i',
    '/groupadd\s+/i', '/groupmod\s+/i', '/groupdel\s+/i',
    '/passwd\s+/i', '/chpasswd\s+/i', '/visudo\s+/i', '/sudo\s+/i', '/su\s+/i',
    '/apt-get\s+/i', '/apt\s+/i', '/yum\s+/i', '/dnf\s+/i', '/pacman\s+/i',
    '/dpkg\s+/i', '/rpm\s+/i',
    '/kill\s+-9\s+/i', '/pkill\s+/i', '/killall\s+/i',
    '/poweroff/i', '/halt/i', '/reboot/i', '/shutdown/i',
    '/init\s+[0-6]/i', '/mount\s+/i', '/umount\s+/i', '/fdisk\s+/i',
    '/mkfs/i', '/dd\s+/i',
    '/\b(?:bash|sh|dash|zsh|python|perl|php|ruby|node|java)\s+/i',
    '/gcc\s+/i', '/make\s+/i', '/\.\/[\w]+/i',
    '/export\s+[\w]+=/i', '/set\s+[\w]+=/i', '/env\s+\w+=/i', '/unset\s+\w+/i',
    '/crontab\s+/i', '/at\s+/i', '/batch\s+/i',
    '/journalctl\s+/i', '/dmesg\s+/i'
];

// Check blocked patterns (skip cat since we already validated it)
if ($base_command !== 'cat') {
    foreach ($blocked_patterns as $pattern) {
        if (preg_match($pattern, $raw_command)) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => 'Security constraint violated: Command contains prohibited operation',
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
    }
}

// ============================================
// EXECUTE COMMAND
// ============================================
function runCommand($cmd, $cwd) {
    $full_cmd = 'cd ' . escapeshellarg($cwd) . ' && ' . $cmd . ' 2>&1';
    $full_cmd = 'bash -c ' . escapeshellarg($full_cmd);
    if (function_exists('shell_exec')) {
        $output = shell_exec($full_cmd);
        if ($output !== null) {
            return ['output' => trim($output), 'success' => true];
        }
    }
    if (function_exists('exec')) {
        $output = [];
        $return_var = 0;
        exec($full_cmd, $output, $return_var);
        return ['output' => implode("\n", $output), 'success' => true];
    }
    return ['output' => '', 'success' => false, 'error' => 'No execution function available'];
}

$result = runCommand($raw_command, $_SESSION['console_cwd']);

if ($result['success'] || !empty($result['output'])) {
    $response = [
        'success' => true,
        'stdout' => $result['output'] !== '' ? $result['output'] : '(command executed with no output)',
        'stderr' => '',
        'exit_code' => 0,
        'output' => $result['output'] !== '' ? $result['output'] : '(command executed with no output)',
        'cwd' => $_SESSION['console_cwd']
    ];
} else {
    $response = [
        'success' => false,
        'stdout' => '',
        'stderr' => $result['error'] ?? 'Command execution failed',
        'exit_code' => -1,
        'output' => '',
        'error' => $result['error'] ?? 'Command execution failed',
        'cwd' => $_SESSION['console_cwd']
    ];
}

// Log execution
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if ($con) {
    $log_text = "Console: User executed in " . $_SESSION['console_cwd'] . ": " . mysqli_real_escape_string($con, substr($raw_command, 0, 200));
    $sql = "INSERT INTO event_log (log_text) VALUES ('$log_text')";
    mysqli_query($con, $sql);
    mysqli_close($con);
}

header('Content-Type: application/json');
echo json_encode($response);
exit();
?>