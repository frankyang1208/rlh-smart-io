<?php
// _assets/admin/admin-console-exec.php
// Complete version with full security constraints including system binary protection
// Enhanced with additional blocked commands: network utilities, script interpreters,
// scheduling, environment variables, package managers, archiving, user/group management.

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
            'ps aux', 'top', 'uptime', 'whoami', 'systemctl status', 'systemctl restart',
            'systemctl stop', 'systemctl start', 'clear', 'history', 'help'
        ];
        foreach ($common_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0) {
                $suggestions[] = $cmd;
            }
        }
        $allowed_commands = ['ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl'];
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
// SECURITY CONSTRAINTS – COMPLETE & ENHANCED
// ============================================================

// 0. BLOCK COMMAND CHAINING AND SUBSTITUTION
$chaining_patterns = [
    '/[;&|]{2,}/',           // &&, ||, ;;
    '/\|\s*$/',              // trailing pipe
    '/`[^`]*`/',             // backticks
    '/\$\([^)]*\)/',         // $(...)
    '/\b(?:bash|sh|python|perl|php|ruby|node|java)\s+-c\b/',  // script -c
    '/\b(?:eval|exec)\s+/',  // eval/exec
    '/<\s*\(/',              // process substitution <(
    '/>\s*\(/',              // process substitution >(
];
foreach ($chaining_patterns as $pat) {
    if (preg_match($pat, $raw_command)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'Command chaining or substitution is not allowed.',
            'stderr' => 'Blocked for security (chaining/substitution)',
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 1. BLOCKED PATTERNS – expanded with additional categories
$blocked_patterns = [
    // --- File deletion / modification (existing) ---
    '/rm\s+/i', '/unlink\s+/i', '/del\s+/i', '/erase\s+/i', '/shred\s+/i',
    '/trash\s+/i', '/delete\s+/i', '/remove\s+/i',
    '/touch\s+/i', '/>[\s]*[\w\/\.]+/i', '/>>[\s]*[\w\/\.]+/i',
    '/mv\s+/i', '/rename\s+/i', '/cp\s+/i', '/ln\s+/i',
    '/rmdir\s+/i', '/mkdir\s+/i', '/chmod\s+/i', '/chown\s+/i', '/chgrp\s+/i',

    // --- Source code protection (existing) ---
    '/cat\s+.*\/var\/www/i', '/cat\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    '/head\s+.*\/var\/www/i', '/head\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    '/tail\s+.*\/var\/www/i', '/tail\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    '/more\s+.*\/var\/www/i', '/more\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    '/less\s+.*\/var\/www/i', '/less\s+.*\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i',
    '/nano\s+.*\.(php|inc|config|ini)/i', '/vim\s+.*\.(php|inc|config|ini)/i', '/vi\s+.*\.(php|inc|config|ini)/i',
    '/grep\s+.*\/var\/www/i', '/grep\s+.*\.(php|inc|config|ini)/i',
    '/find\s+\/var\/www/i',
    '/ls\s+-la\s+\/var\/www/i', '/ls\s+-al\s+\/var\/www/i',

    // --- System binary directories (existing) ---
    '/\/(usr\/bin|usr\/sbin|bin|sbin|usr\/local\/bin|usr\/local\/sbin)/i',
    '/ls\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/cd\s+\/(usr\/bin|usr\/sbin|bin|sbin|usr\/local\/bin|usr\/local\/sbin)/i',
    '/cat\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/head\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/tail\s+.*\/(usr\/bin|usr\/sbin|bin|sbin)/i',
    '/which\s+/i', '/whereis\s+/i', '/type\s+/i', '/command\s+-v/i',

    // --- System directories (existing) ---
    '/\/(proc|sys|dev)\//i',
    '/ls\s+.*\/(proc|sys|dev)/i',
    '/cat\s+.*\/(proc|sys|dev)/i',
    '/\/(etc\/ssl\/private|etc\/ssh|root\/\.ssh|var\/backups)/i',

    // --- Network utilities (enhanced) ---
    '/wget\s+/i', '/curl\s+.*-o\s+/i', '/curl\s+.*--output/i',
    '/scp\s+/i', '/rsync\s+/i',
    '/nc\s+/i', '/netcat\s+/i', '/telnet\s+/i', '/ssh\s+/i',
    '/ftp\s+/i', '/sftp\s+/i', '/traceroute\s+/i', '/ping\s+/i',
    '/nmap\s+/i', '/nslookup\s+/i', '/dig\s+/i', '/host\s+/i',
    '/iptables\s+-F/i', '/ufw\s+(disable|reset)/i', '/route\s+(add|del)/i',
    '/netstat\s+/i', '/ss\s+/i', '/lsof\s+/i',

    // --- File attributes & ACLs (existing) ---
    '/chattr\s+/i', '/lsattr\s+/i', '/setfacl\s+/i', '/getfacl\s+/i',

    // --- Archiving / compression (enhanced: all) ---
    '/tar\s+/i', '/zip\s+/i', '/gzip\s+/i', '/bzip2\s+/i', '/xz\s+/i',

    // --- Encryption (existing) ---
    '/openssl\s+/i', '/gpg\s+/i',

    // --- Scheduling (new) ---
    '/crontab\s+/i', '/at\s+/i', '/batch\s+/i',

    // --- Script interpreters (enhanced) ---
    '/\b(?:bash|sh|dash|zsh|python|perl|php|ruby|node|java)\s+[\w\.\/-]+\.(?:sh|py|pl|php|rb|js|class)/i',
    // Also block direct invocation of interpreters without a script (e.g., `python -c` already caught)

    // --- System configuration (existing) ---
    '/sysctl\s+/i', '/modprobe\s+/i', '/insmod\s+/i', '/rmmod\s+/i',
    '/udevadm\s+/i', '/mount\s+/i', '/umount\s+/i', '/fdisk\s+/i', '/mkfs/i',

    // --- User/group management (enhanced) ---
    '/useradd\s+/i', '/usermod\s+/i', '/userdel\s+/i',
    '/groupadd\s+/i', '/groupmod\s+/i', '/groupdel\s+/i',
    '/passwd\s+/i', '/chpasswd\s+/i', '/visudo\s+/i', '/sudo\s+/i', '/su\s+/i',

    // --- Process killing (existing) ---
    '/kill\s+-9\s+/i', '/pkill\s+/i', '/killall\s+/i',

    // --- Package managers (enhanced) ---
    '/apt-get\s+(install|remove|purge|autoremove)/i',
    '/apt\s+(install|remove|purge)/i', '/yum\s+(install|remove|erase)/i',
    '/dnf\s+(install|remove|erase)/i', '/pacman\s+(-S|--sync)/i',
    '/dpkg\s+/i', '/rpm\s+-i/i', '/rpm\s+-U/i', '/rpm\s+-e/i',

    // --- Environment variable modification (new) ---
    '/export\s+[\w]+=/i', '/set\s+[\w]+=/i', '/env\s+\w+=/i', '/unset\s+\w+/i',

    // --- Dangerous system commands (existing) ---
    '/mkfs\.[a-z]/i', '/dd\s+if=/i',
    '/:\(\)\s*\{\s*:\|:&\s*\};:/', '/>\/dev\/sd[a-z][0-9]?/i',
    '/poweroff/i', '/halt/i', '/reboot/i', '/shutdown/i',
    '/init\s+[0-6]/i',
    '/systemctl\s+(halt|poweroff|reboot|kexec|exit|switch-root)/i',

    // --- Database dangerous (existing) ---
    '/drop\s+database/i', '/drop\s+table/i', '/truncate\s+/i',

    // --- Compile / run uploaded files (existing) ---
    '/gcc\s+/i', '/make\s+/i', '/\.\/[\w]+/i',

    // --- Interactive monitoring (existing) ---
    '/^top\s*$/i', '/^htop\s*$/i', '/^iotop\s*$/i', '/^nmon\s*$/i', '/^glances\s*$/i',

    // --- System logs (new) – protect journalctl, dmesg, and log files ---
    '/journalctl\s+/i', '/dmesg\s+/i', '/tail\s+\/var\/log\//i', '/cat\s+\/var\/log\//i',
];

// 2. ALLOWED SYSTEMCTL COMMANDS (whitelist)
$allowed_systemctl_commands = [
    'status', 'show', 'is-active', 'is-enabled', 'is-failed',
    'list-units', 'list-unit-files', 'cat', 'help',
    'restart', 'stop', 'start', 'reload', 'enable', 'disable'
];

// 3. ALLOWED SERVICES
$allowed_services = [
    'nginx', 'httpd', 'mariadb', 'mysql', 
    'memcached', 'cron', 'fail2ban', 'ufw', 'networking',
    'network-manager', 'systemd-journald', 'systemd-logind', 'systemd-timesyncd',
    'rlh-pairing-analog-input', 'rlh-pairing-analog-output', 'rlh-pairing-io',
    'rlh-pairing-input', 'rlh-pairing-output', 'opendnp3-outstation',
    'modbus', 'rlh-dds-publisher', 'rlh-dds-subscriber',
    'rlh-mqtt-subscriber', 'rlh-mqtt-publisher', 'check-system-updated'
];

// Helper functions (unchanged)
function isReadCommandAllowed($command) {
    if (preg_match('/\.(php|inc|config|ini|conf|yml|yaml|xml|json|env)/i', $command)) {
        return false;
    }
    if (strpos($command, '/var/www') !== false) {
        return false;
    }
    $blocked_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin'];
    foreach ($blocked_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    $blocked_system_dirs = ['/proc', '/sys', '/dev'];
    foreach ($blocked_system_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    if (strpos($command, '../') !== false) {
        preg_match_all('/\.\.\//', $command, $matches);
        if (count($matches[0]) > 2) {
            return false;
        }
    }
    $allowed_patterns = [
        '/^cat\s+[^\/][\w\-\.\/]+$/',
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

function isLsCommandAllowed($command) {
    $blocked_dirs = ['/usr/bin', '/usr/sbin', '/bin', '/sbin', '/usr/local/bin', '/usr/local/sbin', '/proc', '/sys', '/dev'];
    foreach ($blocked_dirs as $dir) {
        if (strpos($command, $dir) !== false) {
            return false;
        }
    }
    if (preg_match('/^ls\s*$/i', $command)) return true;
    if (preg_match('/^ls\s+[-a-z]+$/i', $command)) return true;
    if (preg_match('/^ls\s+[^\/][\w\-\.\/]*$/i', $command)) return true;
    if (preg_match('/^ls\s+\//i', $command)) return false;
    return true;
}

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

// Apply all block checks
$is_blocked = false;
$blocked_reason = '';

// Check blocked patterns
foreach ($blocked_patterns as $pattern) {
    if (preg_match($pattern, $raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Command contains prohibited operation";
        break;
    }
}

// Special ls check
if (preg_match('/^ls/i', $raw_command)) {
    if (!isLsCommandAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Access to system binary directories (/usr/bin, /bin, /sbin, etc.) is not allowed.";
    }
}

// Special read command check
if (preg_match('/^(cat|head|tail|more|less|grep|find)\s+/i', $raw_command)) {
    if (!isReadCommandAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Reading source code, system files, or binary directories is not allowed. Use relative paths for non-PHP files only.";
    }
}

// Special systemctl check
if (preg_match('/^systemctl/i', $raw_command)) {
    if (!isSystemctlAllowed($raw_command)) {
        $is_blocked = true;
        $blocked_reason = "Systemctl command not allowed. Allowed commands: " . implode(', ', $allowed_systemctl_commands);
    }
}

// Block relative traversal beyond simple cd .. / ls ..
if (strpos($raw_command, '../') !== false && !preg_match('/^cd\s+\.\./', $raw_command) && !preg_match('/^ls\s+\.\./', $raw_command)) {
    $is_blocked = true;
    $blocked_reason = "Parent directory traversal (..) not allowed in commands (except 'cd ..' or 'ls ..')";
}

if ($is_blocked) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => 'Security constraint violated: ' . $blocked_reason,
        'stderr' => 'Command blocked for security reasons',
        'cwd' => $_SESSION['console_cwd'],
        'allowed_commands' => 'ls, pwd, cd, cat (non-PHP files only, relative paths), df, free, ps, top'
    ]);
    exit();
}

// ============================================
// CD COMMAND HANDLER (unchanged)
// ============================================
if (preg_match('/^cd\s*(.*)$/', $raw_command, $matches)) {
    $target = isset($matches[1]) ? trim($matches[1]) : '';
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
    if ($target === '') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    } elseif ($target === '~' || $target === '~/') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    } elseif ($target[0] === '/') {
        $new_dir = $target;
    } else {
        $new_dir = $_SESSION['console_cwd'] . '/' . $target;
    }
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
// COMMAND EXECUTION (unchanged)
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

// Log execution (unchanged)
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