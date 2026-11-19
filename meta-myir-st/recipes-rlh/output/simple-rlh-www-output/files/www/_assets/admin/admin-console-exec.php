<?php
// _assets/admin/admin-console-exec.php
// Enhanced security: Full read-only access including /etc, systemctl, network tools
// Block all modifications AND block all .php file access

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
                // NEW: do not suggest .php files
                if (preg_match('/\.php$/i', $file)) continue;
                if (preg_match('/\.py$/i', $file)) continue;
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
            'systemctl stop', 'systemctl start', 'clear', 'history', 'help',
            'ip addr', 'ip route', 'ifconfig', 'netstat', 'ss', 'ping',
            'less', 'more', 'nl', 'od', 'hexdump', 'strings', 'journalctl'
        ];
        foreach ($common_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0) {
                $suggestions[] = $cmd;
            }
        }
        $allowed_commands = ['ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 'echo', 'df', 'du', 'free', 'ps', 'top', 'journalctl', 'uptime', 'whoami', 'systemctl', 'ip', 'ifconfig', 'netstat', 'ss', 'ping', 'nslookup', 'dig', 'host', 'traceroute', 'route', 'less', 'more', 'nl', 'od', 'hexdump', 'strings'];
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
// SECURITY: BLOCK ALL MODIFICATIONS - READ ONLY ACCESS
// ============================================================

// 1. BLOCK COMMAND CHAINING AND SUBSTITUTION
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

// ============================================================
// NEW: BLOCK ALL .php FILE ACCESS
// Any attempt to open/read/search-in a .php file is rejected.
// This applies to ALL commands, including find/grep/strings.
// ============================================================
if (preg_match('/\.php(\s|$|\/|\*|\?|"|\')/i', $raw_command) ||
    preg_match('/\.php\b/i', $raw_command)) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => 'Access to PHP source files is not allowed.',
        'stderr' => 'Blocked: .php file access',
        'cwd' => $_SESSION['console_cwd']
    ]);
    exit();
}

// ============================================================
// NEW: BLOCK ALL .py FILE ACCESS
// Any attempt to open/read/search-in a .py file is rejected.
// This applies to ALL commands, including find/grep/strings.
// ============================================================
if (preg_match('/\.py(\s|$|\/|\*|\?|"|\')/i', $raw_command) ||
    preg_match('/\.py\b/i', $raw_command)) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => 'Access to Python source files is not allowed.',
        'stderr' => 'Blocked: .py file access',
        'cwd' => $_SESSION['console_cwd']
    ]);
    exit();
}

// 2. ALLOWED COMMANDS - READ-ONLY AND NETWORK TOOLS
$allowed_commands = [
    // System info (read-only)
    'ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 'echo', 
    'df', 'du', 'free', 'ps', 'top', 'uptime', 'whoami', 'date', 'cal',
    'less', 'more', 'nl', 'od', 'hexdump', 'strings', 'wc', 'sort', 'uniq',
    'cut', 'awk', 'sed', 'tr', 'diff', 'comm', 'cmp', 'journalctl',
    
    // Systemctl - all commands allowed (but we'll filter dangerous ones)
    'systemctl',
    
    // Network tools - read-only status
    'ip', 'ifconfig', 'netstat', 'ss', 'ping', 'nslookup', 'dig', 
    'host', 'traceroute', 'route', 'arp', 'ethtool', 'mtr', 'tracepath',
    'whois', 'nmcli', 'networkctl', 'brctl', 'tc', 'iptables',
    'tcpdump', 'tshark', 'netcat', 'nc'
];

$cmd_parts = explode(' ', $raw_command);
$base_command = strtolower($cmd_parts[0]);

// Check if command is allowed
if (!in_array($base_command, $allowed_commands)) {
    header('Content-Type: application/json');
    echo json_encode([
        'success' => false,
        'error' => "Command '$base_command' is not allowed. Use read-only and network diagnostic commands.",
        'cwd' => $_SESSION['console_cwd']
    ]);
    exit();
}

// ============================================================
// NEW: RESOLVE ARGUMENTS AND BLOCK .php PATH TARGETS
// Even if the raw string escapes the regex above (e.g. via
// globs or shell expansion), we resolve each argument that
// looks like a path and reject it if it resolves to a .php file.
// ============================================================
foreach ($cmd_parts as $arg) {
    $arg = trim($arg, "\"'");
    if ($arg === '' || $arg[0] === '-') continue;

    // Only check args that look like file paths
    if (strpos($arg, '/') === false && strpos($arg, '.') === false && !is_file($arg)) {
        continue;
    }

    // Build absolute path
    if ($arg[0] === '/') {
        $abs = $arg;
    } else {
        $abs = rtrim($_SESSION['console_cwd'], '/') . '/' . $arg;
    }

    // Block if the argument itself ends in .php
    if (preg_match('/\.php$/i', $abs)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'Access to PHP source files is not allowed.',
            'stderr' => 'Blocked: .php file access',
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }

    // If it exists as a real path, use realpath to defeat ../ tricks
    $real = @realpath($abs);
    if ($real !== false && preg_match('/\.php$/i', $real)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'Access to PHP source files is not allowed.',
            'stderr' => 'Blocked: .php file access',
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 3. BLOCK MODIFICATION COMMANDS - More specific patterns
$modification_patterns = [
    // File deletion/removal (dangerous)
    '/\brm\s+/i', '/\bunlink\s+/i', '/\bdel\s+/i', '/\berase\s+/i', '/\bshred\s+/i',
    '/\btrash\s+/i', '/\bdelete\s+/i', '/\bremove\s+/i',
    
    // File creation/modification
    '/\btouch\s+/i', '/\bmv\s+/i', '/\bcp\s+/i', '/\bln\s+/i',
    '/\brmdir\s+/i', '/\bmkdir\s+/i', '/\bchmod\s+/i', '/\bchown\s+/i', '/\bchgrp\s+/i',
    '/\bchattr\s+/i', '/\blsattr\s+/i', '/\bsetfacl\s+/i', '/\bgetfacl\s+/i',
    
    // File redirection (writing to files)
    '/[^>]>[\s]*[\w\/\.]+/i', '/[^>]>>[\s]*[\w\/\.]+/i',
    
    // File compression (creating/altering)
    '/\btar\s+-c/i', '/\btar\s+-r/i', '/\btar\s+-u/i', '/\bzip\s+-[dr]/i', 
    '/\bgzip\s+/i', '/\bbzip2\s+/i', '/\bxz\s+/i',
    
    // Encryption
    '/\bopenssl\s+(enc|genrsa|req|ca|pkcs12|x509)/i', '/\bgpg\s+--encrypt/i', '/\bgpg\s+--sign/i',
    
    // Network configuration (modify)
    '/\bip\s+(add\b|del\b|set\b|change\b|replace\b|flush\b|save\b|restore\b)/i',
    '/\bifconfig\s+\w+\s+(up|down|add|del|mtu|netmask|broadcast|pointopoint)/i',
    '/\broute\s+(add|del|flush)/i',
    '/\biptables\s+-[AID]/i', '/\biptables\s+--append/i', '/\biptables\s+--delete/i', '/\biptables\s+--insert/i',
    '/\bufw\s+(allow|deny|reject|limit|enable|disable|reset)/i',
    '/\bnmcli\s+(con|device)\s+(add|modify|delete|down|up|reapply)/i',
    '/\btc\s+(qdisc|class|filter)\s+(add|change|replace|del)/i',
    
    // System services (modify)
    '/\bsystemctl\s+(enable|disable|mask|unmask|set-default|set-property|preset|revert)/i',
    '/\bsystemctl\s+edit/i', '/\bsystemctl\s+set-environment/i', '/\bsystemctl\s+unset-environment/i',
    
    // Process management
    '/\bkill\s+/i', '/\bpkill\s+/i', '/\bkillall\s+/i', '/\bnice\s+/i', '/\brenice\s+/i',
    
    // Package management
    '/\bapt-get\s+(install|remove|purge|autoremove|update|upgrade|dist-upgrade)/i',
    '/\bapt\s+(install|remove|purge|update|upgrade)/i', 
    '/\byum\s+(install|remove|erase|update|upgrade)/i',
    '/\bdnf\s+(install|remove|erase|update|upgrade)/i', 
    '/\bpacman\s+(-S|--sync)/i',
    '/\bdpkg\s+-i/i', '/\brpm\s+-i/i', '/\brpm\s+-U/i', '/\brpm\s+-e/i',
    
    // User/group management
    '/\buseradd\s+/i', '/\busermod\s+/i', '/\buserdel\s+/i',
    '/\bgroupadd\s+/i', '/\bgroupmod\s+/i', '/\bgroupdel\s+/i',
    '/\bpasswd\s+/i', '/\bchpasswd\s+/i', '/\bvisudo\s+/i', '/\bsudo\s+/i', '/\bsu\s+/i',
    
    // System configuration
    '/\bsysctl\s+-w/i', '/\bsysctl\s+--write/i',
    '/\bmodprobe\s+-[ar]/i', '/\binsmod\s+/i', '/\brmmod\s+/i',
    '/\budevadm\s+(control|settle|trigger)/i',
    '/\bmount\s+/i', '/\bumount\s+/i', '/\bfdisk\s+/i', '/\bmkfs/i', '/\bdd\s+if=/i',
    
    // System power
    '/\bpoweroff/i', '/\bhalt/i', '/\breboot/i', '/\bshutdown/i',
    '/\binit\s+[0-6]/i',
    '/\bsystemctl\s+(halt|poweroff|reboot|kexec|exit|switch-root|rescue|emergency)/i',
    
    // Environment variables
    '/\bexport\s+[\w]+=/i', '/\bset\s+[\w]+=/i', '/\benv\s+\w+=/i', '/\bunset\s+\w+/i',
    
    // Scheduling
    '/\bcrontab\s+/i', '/\bat\s+/i', '/\bbatch\s+/i',
    
    // Database
    '/\bdrop\s+database/i', '/\bdrop\s+table/i', '/\btruncate\s+/i',
    
    // Compilation
    '/\bgcc\s+/i', '/\bmake\s+/i', '/\.\/[\w]+/i',
    
    // Shell scripts (running)
    '/\b(?:bash|sh|dash|zsh|python|perl|php|ruby|node|java)\s+[\w\.\/-]+\.(?:sh|py|pl|php|rb|js|class)/i',
    
    // Dangerous find with exec
    '/find\s+.*-exec\s+rm/i', '/find\s+.*-delete/i',
];

// Check modification patterns
foreach ($modification_patterns as $pattern) {
    if (preg_match($pattern, $raw_command)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'Modification commands are not allowed. Read-only access only.',
            'stderr' => 'Command blocked: ' . $raw_command,
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 4. SPECIAL HANDLING FOR SYSTEMCTL - Allow all status commands and service management
if ($base_command === 'systemctl') {
    // Define ALL allowed systemctl commands (including status and management)
    $allowed_systemctl = [
        'status', 'show', 'is-active', 'is-enabled', 'is-failed', 'is-system-running',
        'list-units', 'list-unit-files', 'list-sockets', 'list-timers', 'list-machines',
        'cat', 'help', 'version',
        // Allow service management (restart, stop, start, reload) with restrictions
        'restart', 'stop', 'start', 'reload', 'reload-or-restart', 'try-restart'
    ];
    
    // Parse systemctl command
    if (count($cmd_parts) >= 2) {
        $action = strtolower($cmd_parts[1]);
        
        // Check if action is allowed
        if (!in_array($action, $allowed_systemctl)) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "systemctl $action is not allowed. Use status commands or service management.",
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
        
        // For service management commands (restart, stop, start, reload), restrict to specific services
        $management_actions = ['restart', 'stop', 'start', 'reload', 'reload-or-restart', 'try-restart'];
        if (in_array($action, $management_actions)) {
            if (count($cmd_parts) < 3) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "systemctl $action requires a service name",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
            
            $service = strtolower($cmd_parts[2]);
            
            // ALLOWED SERVICES for management (read-only services that are safe to manage)
            $allowed_services = [
                'nginx', 'httpd', 'apache2', 'mariadb', 'mysql', 
                'memcached', 'cron', 'fail2ban', 'ufw', 'networking',
                'network-manager', 'systemd-journald', 'systemd-logind', 
                'systemd-timesyncd', 'ssh', 'sshd',
                'rlh-pairing-analog-input', 'rlh-pairing-analog-output', 'rlh-pairing-io',
                'rlh-pairing-input', 'rlh-pairing-output', 'opendnp3-outstation', 
                'modbus', 'rlh-dds-publisher', 'rlh-dds-subscriber',
                'rlh-mqtt-subscriber', 'rlh-mqtt-publisher', 'check-system-updated',
                'rlh-opcua-server', 'rlh-opcua-client'
            ];
            
            if (!in_array($service, $allowed_services)) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "Service '$service' is not in the allowed list for management operations.",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
    }
}

// 5. BLOCK SENSITIVE FILES FOR ALL COMMANDS
$sensitive_files = [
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

// Check if command is trying to access sensitive files
foreach ($sensitive_files as $sensitive) {
    if (strpos($raw_command, $sensitive) !== false) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "Access to sensitive file '$sensitive' is not allowed.",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
}

// 6. CD COMMAND HANDLER - Allow cd to any directory except the most dangerous
if ($base_command === 'cd') {
    $target = isset($cmd_parts[1]) ? trim($cmd_parts[1]) : '';
    
    if ($target === '' || $target === '~' || $target === '~/') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    } elseif ($target[0] === '/') {
        $new_dir = $target;
    } else {
        $new_dir = $_SESSION['console_cwd'] . '/' . $target;
    }
    
    // Block only the most dangerous directories
    $blocked_cd_dirs = ['/root', '/proc', '/sys', '/dev', '/boot'];
    foreach ($blocked_cd_dirs as $dir) {
        if (strpos($new_dir, $dir) === 0) {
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
    
    // Resolve path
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

// 7. HANDLE NETWORK COMMANDS - Add required flags for safety
if (in_array($base_command, ['ping', 'traceroute', 'mtr', 'tracepath'])) {
    // Add -c 4 to ping if not present
    if ($base_command === 'ping') {
        $has_c = false;
        foreach ($cmd_parts as $part) {
            if ($part === '-c') {
                $has_c = true;
                break;
            }
        }
        if (!$has_c && count($cmd_parts) > 1) {
            array_splice($cmd_parts, 1, 0, ['-c', '4']);
            $raw_command = implode(' ', $cmd_parts);
        }
    }
}

// 8. ADD SIZE LIMIT FOR READING FILES (prevent reading huge files)
$read_commands = ['cat', 'head', 'tail', 'less', 'more', 'nl', 'od', 'hexdump', 'strings'];

if (in_array($base_command, $read_commands)) {
    // Extract file path from command
    $file_path = '';
    foreach ($cmd_parts as $part) {
        if (strpos($part, '-') !== 0 && $part !== $base_command) {
            $file_path = $part;
            break;
        }
    }
    
    if (!empty($file_path) && $file_path[0] !== '-') {
        // Resolve full path
        if ($file_path[0] === '/') {
            $full_path = $file_path;
        } else {
            $full_path = $_SESSION['console_cwd'] . '/' . $file_path;
        }
        
        // Check if it's a file and get size
        if (is_file($full_path) && is_readable($full_path)) {
            $size = filesize($full_path);
            // Limit to 10MB
            if ($size > 10485760) { // 10MB
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "File is too large to display (limit: 10MB). Use head or tail instead.",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
    }
}

// ============================================================
// COMMAND EXECUTION WITH PROPER PATH
// ============================================================

function runCommand($cmd, $cwd) {
    // Set proper PATH for system commands
    $path = '/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin';
    
    // Build the full command with proper PATH and timeout
    $full_cmd = 'export PATH=' . $path . '; cd ' . escapeshellarg($cwd) . ' && timeout 30 ' . $cmd . ' 2>&1';
    $full_cmd = 'bash -c ' . escapeshellarg($full_cmd);
    
    // Try shell_exec first (it returns null on failure)
    if (function_exists('shell_exec')) {
        $shell_output = shell_exec($full_cmd);
        
        // Only use shell_exec if it succeeded (returned non-null)
        if ($shell_output !== null) {
            $trimmed = trim($shell_output);
            return [
                'output' => $trimmed !== '' ? $trimmed : '(command executed with no output)',
                'success' => true
            ];
        }
        // shell_exec returned null - silently fallback to exec
    }
    
    // Fallback to exec
    if (function_exists('exec')) {
        $output = [];
        $return_var = 0;
        exec($full_cmd, $output, $return_var);
        $result = implode("\n", $output);
        return ['output' => $result, 'success' => ($return_var === 0)];
    }
    
    return ['output' => 'No execution function available', 'success' => false];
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