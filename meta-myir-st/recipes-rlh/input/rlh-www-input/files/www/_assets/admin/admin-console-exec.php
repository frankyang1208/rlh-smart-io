<?php
// _assets/admin/admin-console-exec.php
// Complete version with full security constraints including system binary protection

require '../includes/db-connection-include.php';

session_start();

// Add this at the beginning of admin-console-exec.php, after session start
// Check if this is an autocomplete request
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
    
    // Extract the last word (the one being typed)
    preg_match('/[\s]*([^\s]+)$/', $partial, $matches);
    $last_word = isset($matches[1]) ? $matches[1] : '';
    
    if (empty($last_word)) {
        echo json_encode(['suggestions' => []]);
        exit();
    }
    
    $suggestions = [];
    
    // Check if it's a file/directory path (contains / or starts with .)
    if (strpos($last_word, '/') !== false || strpos($last_word, '.') === 0) {
        // Handle path completion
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
        // Command completion - suggest common commands
        $common_commands = [
            'ls', 'ls -la', 'ls -l', 'pwd', 'cd', 'cd ..', 'cd /tmp', 'cd ~',
            'cat', 'head', 'tail', 'grep', 'find', 'echo', 'df -h', 'free -m',
            'ps aux', 'top', 'uptime', 'whoami', 'systemctl status', 'systemctl restart',
            'systemctl stop', 'systemctl start', 'clear', 'history', 'help'
        ];
        
        foreach ($common_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0) {
                $suggestions[] = $cmd;
            }
        }
        
        // Add allowed commands from session or config
        $allowed_commands = ['ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl'];
        foreach ($allowed_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0 && !in_array($cmd, $suggestions)) {
                $suggestions[] = $cmd;
            }
        }
    }
    
    // Limit suggestions to 20
    $suggestions = array_slice($suggestions, 0, 20);
    
    echo json_encode(['suggestions' => $suggestions]);
    exit();
}

// Initialize or get persistent working directory
if (!isset($_SESSION['console_cwd'])) {
    $_SESSION['console_cwd'] = getcwd();
}

// Check authentication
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

// Only handle POST requests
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

// ============================================
// SECURITY CONSTRAINTS - COMPLETE
// ============================================

// 1. BLOCKED PATTERNS - All dangerous operations
$blocked_patterns = [
    // File deletion commands
    '/rm\s+/i', '/unlink\s+/i', '/del\s+/i', '/erase\s+/i', '/shred\s+/i',
    '/trash\s+/i', '/delete\s+/i', '/remove\s+/i',
    
    // File modification commands
    '/touch\s+/i', '/>[\s]*[\w\/\.]+/i', '/>>[\s]*[\w\/\.]+/i', 
    '/mv\s+/i', '/rename\s+/i', '/cp\s+/i', '/ln\s+/i',
    
    // Directory operations
    '/rmdir\s+/i', '/mkdir\s+/i', '/chmod\s+/i', '/chown\s+/i', '/chgrp\s+/i',
    
    // ========================================
    // SOURCE CODE PROTECTION
    // ========================================
    
    // Block reading source code directories
    '/cat\s+.*\/var\/www/i',
    '/cat\s+.*\/_assets/i',
    '/cat\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    
    '/head\s+.*\/var\/www/i',
    '/head\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    
    '/tail\s+.*\/var\/www/i',
    '/tail\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    
    '/more\s+.*\/var\/www/i',
    '/more\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    
    '/less\s+.*\/var\/www/i',
    '/less\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    
    // Block editors on source files
    '/nano\s+.*\.(php|inc|config|ini)/i',
    '/vim\s+.*\.(php|inc|config|ini)/i',
    '/vi\s+.*\.(php|inc|config|ini)/i',
    
    // Block grep on source directory
    '/grep\s+.*\/var\/www/i',
    '/grep\s+.*\.(php|inc|config|ini)/i',
    
    // Block find command on source directory
    '/find\s+\/var\/www/i',
    
    // Block ls with detailed view of source
    '/ls\s+-la\s+\/var\/www/i',
    '/ls\s+-al\s+\/var\/www/i',
    
    // ========================================
    // SYSTEM BINARY DIRECTORIES PROTECTION (NEW)
    // ========================================
    
    // Block access to /usr/bin, /usr/sbin, /bin, /sbin
    '/\/(usr\/bin|usr\/sbin|bin|sbin|usr\/local\/bin|usr\/local\/sbin)/i',
    
    // Block ls on system binary directories
    '/ls\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/ls\s+.*\/(bin|sbin)/i',
    
    // Block cd to system binary directories
    '/cd\s+\/(usr\/bin|usr\/sbin|bin|sbin|usr\/local\/bin|usr\/local\/sbin)/i',
    
    // Block cat/head/tail on binary files
    '/cat\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/head\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/tail\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    
    // Block which, whereis, type commands (reveal binary locations)
    '/which\s+/i',
    '/whereis\s+/i',
    '/type\s+/i',
    '/command\s+-v/i',
    
    // ========================================
    // ADDITIONAL SYSTEM PROTECTION
    // ========================================
    
    // Block access to /proc, /sys, /dev (system directories)
    '/\/(proc|sys|dev)\//i',
    '/ls\s+.*\/(proc|sys|dev)/i',
    '/cat\s+.*\/(proc|sys|dev)/i',
    
    // Block access to other sensitive directories
    '/\/(etc\/ssl\/private|etc\/ssh|root\/\.ssh|var\/backups)/i',
    
    // Block download commands that could exfiltrate code
    '/wget\s+/i',
    '/curl\s+.*-o\s+/i',
    '/curl\s+.*--output/i',
    '/scp\s+/i',
    '/rsync\s+/i',
    
    // Block reading sensitive system files
    '/cat\s+\/etc\/shadow/i',
    '/cat\s+\/etc\/passwd/i',
    '/cat\s+\/etc\/sudoers/i',
    '/cat\s+\/root\//i',
    '/cat\s+\/home\/[^\/]+\/\./i',
    
    // Block tar/zip operations on source
    '/tar\s+-cf\s+\/var\/www/i',
    '/zip\s+.*\/var\/www/i',
    
    // Dangerous system commands
    '/mkfs\.[a-z]/i', '/dd\s+if=/i',
    '/:\(\)\s*\{\s*:\|:&\s*\};:/', '/>\/dev\/sd[a-z][0-9]?/i',
    '/poweroff/i', '/halt/i', '/reboot/i', '/shutdown/i',
    '/init\s+[0-6]/i',
    '/systemctl\s+(halt|poweroff|reboot|kexec|exit|switch-root)/i',
    
    // Package management
    '/apt-get\s+(install|remove|purge|autoremove)/i',
    '/apt\s+(install|remove|purge)/i', '/yum\s+(install|remove|erase)/i',
    '/dnf\s+(install|remove|erase)/i', '/pacman\s+(-S|--sync)/i',
    
    // Network dangerous commands
    '/iptables\s+-F/i', '/ufw\s+(disable|reset)/i', '/route\s+(add|del)/i',
    
    // Process killing
    '/kill\s+-9\s+/i', '/pkill\s+/i', '/killall\s+/i',
    
    // Password/Security
    '/passwd\s+/i', '/chpasswd/i', '/visudo/i', '/sudo\s+/i',
    
    // Database dangerous
    '/drop\s+database/i', '/drop\s+table/i', '/truncate\s+/i',
    
    // Compile/Execute uploaded files
    '/gcc\s+/i', '/make\s+/i', '/\.\/[\w]+/i',
    
    // Block sudo or privilege escalation
    '/sudo\s+/i', '/su\s+/i', '/root/i',
    
    // Interactive monitoring commands
    '/^top\s*$/i',           // top command
    '/^htop\s*$/i',          // htop command
    '/^iotop\s*$/i',         // iotop command
    '/^nmon\s*$/i',          // nmon command
    '/^glances\s*$/i',       // glances command
];

// 2. ALLOWED SYSTEMCTL COMMANDS (whitelist)
$allowed_systemctl_commands = [
    'status', 'show', 'is-active', 'is-enabled', 'is-failed',
    'list-units', 'list-unit-files', 'cat', 'help',
    'restart', 'stop', 'start', 'reload', 'enable', 'disable'
];

// 3. ALLOWED SERVICES (whitelist)
$allowed_services = [
    'nginx', 'apache2', 'httpd', 'mariadb', 'mysql', 'postgresql',
    'redis', 'memcached', 'cron', 'fail2ban', 'ufw', 'networking',
    'network-manager', 'systemd-journald', 'systemd-logind', 'systemd-timesyncd',
    'ssh', 'sshd', 'php7.4-fpm', 'php8.0-fpm', 'php8.1-fpm', 'php8.2-fpm', 'php8.3-fpm',
    'rlh-pairing-analog-input', 'rlh-pairing-analog-output', 'rlh-pairing-io',
    'rlh-pairing-input', 'rlh-pairing-output', 'opendnp3-outstation',
    'modbus', 'rlh-dds-publisher', 'rlh-dds-subscriber',
    'rlh-mqtt-subscriber', 'rlh-mqtt-publisher', 'check-system-updated'
];

// Function to check if read command is allowed (protect source code)
function isReadCommandAllowed($command) {
    // Block any read command that tries to access PHP/config files
    if (preg_match('/\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i', $command)) {
        return false;
    }
    
    // Block any read command with absolute path to /var/www
    if (strpos($command, '/var/www') !== false) {
        return false;
    }
    
    // Block access to system binary directories
    $blocked_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin'];
    foreach ($blocked_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    
    // Block access to /proc, /sys, /dev
    $blocked_system_dirs = ['/proc', '/sys', '/dev'];
    foreach ($blocked_system_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    
    // Block path traversal that might reach source
    if (strpos($command, '../') !== false) {
        // Count number of ../ patterns
        preg_match_all('/\.\.\//', $command, $matches);
        $traversal_count = count($matches[0]);
        
        // If more than 2 traversals, likely trying to reach root
        if ($traversal_count > 2) {
            return false;
        }
    }
    
    // Allow basic read commands with relative paths ONLY (no absolute paths)
    $allowed_patterns = [
        '/^cat\s+[^\/][\w\-\.\/]+$/',     // No leading slash
        '/^head\s+[^\/][\w\-\.\/]+$/',
        '/^tail\s+[^\/][\w\-\.\/]+$/',
        '/^more\s+[^\/][\w\-\.\/]+$/',
        '/^less\s+[^\/][\w\-\.\/]+$/',
        '/^grep\s+[\w\-\.]+\s+[^\/][\w\-\.\/]+$/',
        '/^find\s+\.\s+/',
    ];
    
    foreach ($allowed_patterns as $pattern) {
        if (preg_match($pattern, $command)) {
            return true;
        }
    }
    
    return false;
}

// Function to check if ls command is allowed (protect system directories)
function isLsCommandAllowed($command) {
    // Block ls on system binary directories
    $blocked_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin', '/proc', '/sys', '/dev'];
    foreach ($blocked_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    
    // Allow ls on current directory or relative paths
    if (preg_match('/^ls\s*$/i', $command)) {
        return true; // ls with no arguments
    }
    
    if (preg_match('/^ls\s+[-a-z]+$/i', $command)) {
        return true; // ls with options only (no path)
    }
    
    if (preg_match('/^ls\s+[^\/][\w\-\.\/]*$/i', $command)) {
        return true; // ls with relative path (no leading slash)
    }
    
    // Block ls with absolute paths
    if (preg_match('/^ls\s+\//i', $command)) {
        return false;
    }
    
    return true;
}

// Function to check if systemctl command is allowed
function isSystemctlAllowed($command) {
    global $allowed_systemctl_commands, $allowed_services;
    
    if (preg_match('/^systemctl\s+([a-z\-]+)\s+([a-zA-Z0-9\-\.]+)/i', $command, $matches)) {
        $cmd = strtolower($matches[1]);
        $service = strtolower($matches[2]);
        
        if (!in_array($cmd, $allowed_systemctl_commands)) {
            return false;
        }
        
        if (in_array($cmd, ['restart', 'stop', 'start', 'enable', 'disable'])) {
            return in_array($service, $allowed_services);
        }
        
        return true;
    }
    
    if (preg_match('/^systemctl\s+(' . implode('|', $allowed_systemctl_commands) . ')\s*$/i', $command)) {
        return true;
    }
    
    return false;
}

// Check for blocked patterns
$is_blocked = false;
$blocked_reason = '';

foreach ($blocked_patterns as $pattern) {
    if (preg_match($pattern, $raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Command contains prohibited operation";
        break;
    }
}

// Special check for ls commands
if (preg_match('/^ls/i', $raw_command)) {
    if (!isLsCommandAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Access to system binary directories (/usr/bin, /bin, /sbin, etc.) is not allowed.";
    }
}

// Special check for read commands to protect source code
if (preg_match('/^(cat|head|tail|more|less|grep|find)\s+/i', $raw_command)) {
    if (!isReadCommandAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Reading source code, system files, or binary directories is not allowed. Use relative paths for non-PHP files only.";
    }
}

// Special check for systemctl commands
if (preg_match('/^systemctl/i', $raw_command)) {
    if (!isSystemctlAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Systemctl command not allowed. Allowed commands: " . implode(', ', $allowed_systemctl_commands);
    }
}

// Block any command that tries to escape the allowed directory
if (strpos($raw_command, '../') !== false && !preg_match('/^cd\s+\.\./', $raw_command)) {
    if (!preg_match('/^cd\s+\.\./', $raw_command) && !preg_match('/^ls\s+\.\./', $raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Parent directory traversal (..) not allowed in commands (except 'cd ..' or 'ls ..')";
    }
}

if ($is_blocked) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false, 
        'error' => 'Security constraint violated: ' . $blocked_reason,
        'stderr' => 'Command blocked for security reasons',
        'cwd' => $_SESSION['console_cwd'],
        'allowed_commands' => 'ls, pwd, cd, cat (non-PHP files only, relative paths), systemctl status, df, free, ps, top'
    ]);
    exit();
}

// ============================================
// CD COMMAND HANDLER
// ============================================
if (preg_match('/^cd\s*(.*)$/', $raw_command, $matches)) {
    $target = isset($matches[1]) ? trim($matches[1]) : '';
    
    // Block cd to system binary directories
    $blocked_cd_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin', '/proc', '/sys', '/dev'];
    foreach ($blocked_cd_dirs as $dir) {
        if (strpos($target, $dir) === 0 || $target === $dir) {
            $response = [
                'success' => false,
                'stdout' => '',
                'stderr' => "cd: Access to system directory '$target' is not allowed",
                'exit_code' => 1,
                'output' => '',
                'error' => "Access to system directory not allowed",
                'cwd' => $_SESSION['console_cwd']
            ];
            header('Content-Type: application/json');
            echo json_encode($response);
            exit();
        }
    }
    
    // Handle cd with no arguments (go home)
    if ($target === '') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    }
    // Handle ~ (home directory)
    elseif ($target === '~' || $target === '~/') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    }
    // Handle absolute paths
    elseif ($target[0] === '/') {
        $new_dir = $target;
    }
    // Handle relative paths
    else {
        $new_dir = $_SESSION['console_cwd'] . '/' . $target;
    }
    
    // Clean up the path (remove extra slashes, resolve . and ..)
    $parts = explode('/', $new_dir);
    $resolved = [];
    foreach ($parts as $part) {
        if ($part === '' || $part === '.') continue;
        if ($part === '..') {
            array_pop($resolved);
        } else {
            $resolved[] = $part;
        }
    }
    $clean_dir = '/' . implode('/', $resolved);
    
    // Check if directory exists and is readable
    if (is_dir($clean_dir) && is_readable($clean_dir)) {
        $_SESSION['console_cwd'] = $clean_dir;
        $response = [
            'success' => true,
            'stdout' => "Changed directory to: " . $_SESSION['console_cwd'],
            'stderr' => '',
            'exit_code' => 0,
            'output' => $_SESSION['console_cwd'],
            'cwd' => $_SESSION['console_cwd']
        ];
    } else {
        $response = [
            'success' => false,
            'stdout' => '',
            'stderr' => "cd: $target: No such file or directory or permission denied",
            'exit_code' => 1,
            'output' => '',
            'error' => "Directory does not exist or is not accessible: $target",
            'cwd' => $_SESSION['console_cwd']
        ];
    }
    
    header('Content-Type: application/json');
    echo json_encode($response);
    exit();
}

// ============================================
// COMMAND EXECUTION
// ============================================
function runCommand($cmd, $cwd) {
    $full_cmd = 'cd ' . escapeshellarg($cwd) . ' && ' . $cmd . ' 2>&1';
    $full_cmd = 'bash -c ' . escapeshellarg($full_cmd);
    
    if (function_exists('shell_exec')) {
        $output = shell_exec($full_cmd);
        if ($output !== null) {
            return [
                'output' => trim($output),
                'success' => true
            ];
        }
    }
    
    if (function_exists('exec')) {
        $output = [];
        $return_var = 0;
        exec($full_cmd, $output, $return_var);
        return [
            'output' => implode("\n", $output),
            'success' => true
        ];
    }
    
    return [
        'output' => '',
        'success' => false,
        'error' => 'No execution function available'
    ];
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

// Log command execution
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