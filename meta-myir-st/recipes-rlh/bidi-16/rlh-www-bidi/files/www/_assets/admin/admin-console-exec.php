<?php
// _assets/admin/admin-console-exec.php
// Complete version with fast Stop/Kill functionality

require '../includes/db-connection-include.php';

session_start();

// ============================================================
// HANDLE STOP/KILL REQUEST - FASTER RESPONSE
// ============================================================
if (isset($_POST['action']) && $_POST['action'] === 'stop_command') {
    if (isset($_SESSION['running_pid']) && $_SESSION['running_pid'] > 0) {
        $pid = $_SESSION['running_pid'];
        
        // Send SIGINT (like Ctrl+C) first - more graceful
        exec("kill -INT -$pid 2>&1");
        exec("kill -INT $pid 2>&1");
        
        // Wait a moment for graceful termination
        usleep(200000);
        
        // Check if process still exists
        $check = exec("ps -p $pid --no-heading 2>&1");
        if (!empty($check)) {
            // Force kill if still running
            exec("kill -TERM -$pid 2>&1");
            exec("kill -TERM $pid 2>&1");
            usleep(100000);
            
            // Final force kill
            exec("kill -9 -$pid 2>&1");
            exec("kill -9 $pid 2>&1");
            exec("pkill -9 -P $pid 2>&1");
        }
        
        $_SESSION['running_pid'] = 0;
        $_SESSION['command_interrupted'] = true;
        
        header('Content-Type: application/json');
        echo json_encode([
            'success' => true,
            'message' => 'Command stopped successfully',
            'interrupted' => true
        ]);
        exit();
    } else {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => 'No running command to stop'
        ]);
        exit();
    }
}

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
            'cat', 'head', 'tail', 'tail -f', 'grep', 'find', 'echo', 'df -h', 'free -m',
            'ps aux', 'top', 'uptime', 'whoami',
            'ping', 'ping -c 4', 'netstat', 'ss', 'nslookup', 'dig', 'host',
            'ip addr', 'ip a', 'ip route', 'ifconfig', 'route -n',
            'systemctl status', 'systemctl restart', 'systemctl stop', 'systemctl start',
            'clear', 'history', 'help'
        ];
        foreach ($common_commands as $cmd) {
            if (strpos($cmd, $last_word) === 0) {
                $suggestions[] = $cmd;
            }
        }
        $allowed_commands = ['ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 
                             'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl',
                             'ping', 'netstat', 'ss', 'nslookup', 'dig', 'host', 'traceroute',
                             'ip', 'ifconfig', 'route', 'arp', 'ethtool', 'curl', 'wget', 'nc', 'telnet'];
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

// Reset interrupted flag
$_SESSION['command_interrupted'] = false;
$_SESSION['running_pid'] = 0;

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

// 3. ALLOWED COMMANDS (including network tools and IP config)
$allowed_commands = [
    // System commands
    'ls', 'pwd', 'cd', 'cat', 'head', 'tail', 'grep', 'find', 
    'echo', 'df', 'free', 'ps', 'top', 'uptime', 'whoami', 'systemctl',
    // Network tools
    'ping', 'netstat', 'ss', 'nslookup', 'dig', 'host', 'traceroute',
    'curl', 'wget', 'nc', 'telnet',
    // IP/Network configuration (read-only)
    'ip', 'ifconfig', 'route', 'arp', 'ethtool',
    // Network diagnostics
    'mtr', 'tracepath', 'whois'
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

// ============================================================
// BLOCK /var/www ACCESS - HELPER FUNCTION
// ============================================================
function isPathInVaraWww($path) {
    if ($path === '/var/www' || strpos($path, '/var/www/') === 0) {
        return true;
    }
    return false;
}

// ============================================================
// NETWORK TOOL VALIDATION & PROCESSING
// ============================================================
function validateNetworkCommand($command, &$cmd_parts) {
    $base = strtolower($cmd_parts[0]);
    
    // PING - Ensure it has -c flag to prevent infinite running
    if ($base === 'ping') {
        // Check if -c flag is present
        $has_c = false;
        foreach ($cmd_parts as $part) {
            if ($part === '-c') {
                $has_c = true;
                break;
            }
        }
        
        // If no -c flag, add -c 4 by default
        if (!$has_c) {
            array_splice($cmd_parts, 1, 0, ['-c', '4']);
            $command = implode(' ', $cmd_parts);
        }
        
        // Block dangerous ping options
        $dangerous_ping = ['-f', '--flood', '-b', '--broadcast', '-p', '--pattern'];
        foreach ($cmd_parts as $part) {
            foreach ($dangerous_ping as $dangerous) {
                if (strpos($part, $dangerous) === 0) {
                    header('Content-Type: application/json');
                    echo json_encode([
                        'success' => false,
                        'error' => "Dangerous ping option not allowed: $part",
                        'cwd' => $_SESSION['console_cwd']
                    ]);
                    exit();
                }
            }
        }
        
        // Limit packet count to prevent DoS
        foreach ($cmd_parts as $i => $part) {
            if ($part === '-c' && isset($cmd_parts[$i+1])) {
                $count = intval($cmd_parts[$i+1]);
                if ($count > 100) {
                    header('Content-Type: application/json');
                    echo json_encode([
                        'success' => false,
                        'error' => "Ping count limited to 100 packets maximum",
                        'cwd' => $_SESSION['console_cwd']
                    ]);
                    exit();
                }
            }
        }
    }
    
    // IP COMMAND - Allow show commands only, block modifications
    if ($base === 'ip') {
        $modify_commands = ['add', 'del', 'set', 'change', 'replace', 'flush', 'save', 'restore'];
        foreach ($cmd_parts as $part) {
            if (in_array($part, $modify_commands)) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "IP modification commands are not allowed. Only 'ip addr show', 'ip route show', etc.",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
        // If no subcommand, default to addr show
        if (count($cmd_parts) == 1) {
            $cmd_parts[] = 'addr';
            $cmd_parts[] = 'show';
            $command = implode(' ', $cmd_parts);
        }
    }
    
    // IFCONFIG - Allow show only, block modifications
    if ($base === 'ifconfig') {
        $modify_options = ['up', 'down', 'add', 'del', 'mtu', 'netmask', 'broadcast'];
        foreach ($cmd_parts as $part) {
            if (in_array($part, $modify_options)) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "ifconfig modifications are not allowed. Use 'ifconfig' to view interfaces.",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
    }
    
    // ROUTE - Allow show only, block modifications
    if ($base === 'route') {
        $modify_commands = ['add', 'del', 'flush'];
        foreach ($cmd_parts as $part) {
            if (in_array($part, $modify_commands)) {
                header('Content-Type: application/json');
                echo json_encode([
                    'success' => false,
                    'error' => "Route modifications are not allowed. Use 'route -n' to view routes.",
                    'cwd' => $_SESSION['console_cwd']
                ]);
                exit();
            }
        }
    }
    
    return $command;
}

// 4. HANDLE cat COMMAND - BLOCK /var/www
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
    
    // BLOCK /var/www and subdirectories
    if (isPathInVaraWww($real_path)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "Access to /var/www and its subdirectories is not allowed",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
    }
    
    // BLOCK EXTREMELY SENSITIVE FILES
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

// 5. HANDLE ls COMMAND - BLOCK /var/www
if ($base_command === 'ls') {
    // Get the target directory
    if (count($cmd_parts) >= 2) {
        $target = $cmd_parts[1];
        
        // Handle options like ls -la
        if (strpos($target, '-') === 0) {
            if (count($cmd_parts) >= 3) {
                $target = $cmd_parts[2];
            } else {
                $target = '.';
            }
        }
        
        // Resolve full path
        if ($target[0] === '/') {
            $full_path = $target;
        } else {
            $full_path = $_SESSION['console_cwd'] . '/' . $target;
        }
        
        $real_path = realpath($full_path);
        if ($real_path !== false && isPathInVaraWww($real_path)) {
            header('Content-Type: application/json');
            echo json_encode([
                'success' => false,
                'error' => "Access to /var/www and its subdirectories is not allowed",
                'cwd' => $_SESSION['console_cwd']
            ]);
            exit();
        }
    }
}

// 6. VALIDATE NETWORK COMMANDS (modifies $raw_command if needed)
if (in_array($base_command, ['ping', 'netstat', 'ss', 'nslookup', 'dig', 'host', 'traceroute', 
                            'curl', 'wget', 'nc', 'telnet', 'ip', 'ifconfig', 'route', 'arp', 
                            'ethtool', 'mtr', 'tracepath', 'whois'])) {
    $modified_command = validateNetworkCommand($raw_command, $cmd_parts);
    if ($modified_command !== $raw_command) {
        $raw_command = $modified_command;
    }
}

// 7. HANDLE OTHER COMMANDS (systemctl, cd, etc)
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

// 8. CD COMMAND - BLOCK /var/www
if ($base_command === 'cd') {
    $target = isset($cmd_parts[1]) ? trim($cmd_parts[1]) : '';
    
    if ($target === '' || $target === '~' || $target === '~/') {
        $new_dir = $_SERVER['HOME'] ?? '/home';
    } elseif ($target[0] === '/') {
        $new_dir = $target;
    } else {
        $new_dir = $_SESSION['console_cwd'] . '/' . $target;
    }
    
    // Block /var/www
    if (isPathInVaraWww($new_dir)) {
        header('Content-Type: application/json');
        echo json_encode([
            'success' => false,
            'error' => "Access to /var/www and its subdirectories is not allowed",
            'cwd' => $_SESSION['console_cwd']
        ]);
        exit();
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

// 9. BLOCK DANGEROUS COMMANDS (for everything except allowed network tools)
$safe_commands = ['cat', 'ls', 'cd', 'systemctl', 'head', 'tail', 'grep', 'find', 'echo', 'df', 'free', 
                  'ps', 'top', 'uptime', 'whoami', 'pwd', 'ping', 'netstat', 'ss', 'nslookup', 'dig', 
                  'host', 'traceroute', 'curl', 'nc', 'telnet', 'ip', 'ifconfig', 'route', 'arp', 
                  'ethtool', 'mtr', 'tracepath', 'whois'];

if (!in_array($base_command, $safe_commands)) {
    $blocked_patterns = [
        '/rm\s+/i', '/unlink\s+/i', '/del\s+/i', '/erase\s+/i', '/shred\s+/i',
        '/trash\s+/i', '/delete\s+/i', '/remove\s+/i', '/touch\s+/i',
        '/mv\s+/i', '/rename\s+/i', '/cp\s+/i', '/ln\s+/i',
        '/rmdir\s+/i', '/mkdir\s+/i', '/chmod\s+/i', '/chown\s+/i', '/chgrp\s+/i',
        '/>[\s]*[\w\/\.]+/i', '/>>[\s]*[\w\/\.]+/i',
        '/scp\s+/i', '/rsync\s+/i',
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
// EXECUTE COMMAND WITH FAST PROCESS KILLING
// ============================================
function runCommand($cmd, $cwd) {
    // Create temp files for output and PID tracking
    $output_file = tempnam(sys_get_temp_dir(), 'console_out_');
    $pid_file = tempnam(sys_get_temp_dir(), 'console_pid_');
    
    // Use timeout command to prevent infinite hanging
    // This will automatically kill the command after 30 seconds
    $timeout_cmd = 'timeout 30 bash -c "cd ' . escapeshellarg($cwd) . ' && ' . $cmd . '" 2>&1';
    
    // Run with process group for easy killing
    $full_cmd = 'setsid bash -c "' . $timeout_cmd . ' > ' . $output_file . ' 2>&1 & echo $! > ' . $pid_file . '"';
    
    // Execute and get PID
    exec($full_cmd);
    usleep(200000); // Wait for process to start
    
    // Read PID
    $pid = 0;
    if (file_exists($pid_file)) {
        $pid = intval(trim(file_get_contents($pid_file)));
        $_SESSION['running_pid'] = $pid;
    }
    
    // Monitor the process with interrupt checking
    $output = '';
    $interrupted = false;
    $timeout_occurred = false;
    $check_count = 0;
    
    while (true) {
        // Check for interrupt signal (faster checking)
        if (isset($_SESSION['command_interrupted']) && $_SESSION['command_interrupted']) {
            $_SESSION['command_interrupted'] = false;
            $interrupted = true;
            // Kill the process group immediately
            if ($pid > 0) {
                exec("kill -9 -$pid 2>&1");
                exec("kill -9 $pid 2>&1");
                exec("pkill -9 -P $pid 2>&1");
            }
            break;
        }
        
        // Check if process is still running
        if ($pid > 0) {
            $check = exec("ps -p $pid --no-heading 2>&1");
            if (empty($check)) {
                break;
            }
        } else {
            break;
        }
        
        // Check if output file has content
        if (file_exists($output_file) && filesize($output_file) > 0) {
            $output = file_get_contents($output_file);
            // Check if timeout occurred
            if (strpos($output, 'timeout:') !== false) {
                $timeout_occurred = true;
            }
        }
        
        // Sleep a bit but check more frequently
        usleep(100000); // 0.1 second
        $check_count++;
        
        // Safety: if process runs too long, force kill (30 seconds max)
        if ($check_count > 300) { // ~30 seconds
            if ($pid > 0) {
                exec("kill -9 -$pid 2>&1");
                exec("kill -9 $pid 2>&1");
                exec("pkill -9 -P $pid 2>&1");
            }
            break;
        }
    }
    
    // Read final output
    if (file_exists($output_file)) {
        $output = file_get_contents($output_file);
        @unlink($output_file);
    }
    @unlink($pid_file);
    $_SESSION['running_pid'] = 0;
    
    // Check for timeout
    if ($timeout_occurred) {
        return ['output' => 'Command timed out after 30 seconds', 'success' => false];
    }
    
    if ($interrupted) {
        return ['output' => trim($output) . "\n[Command interrupted by user]", 'success' => false, 'interrupted' => true];
    }
    
    return ['output' => trim($output), 'success' => true];
}

$result = runCommand($raw_command, $_SESSION['console_cwd']);

if ($result['success'] || !empty($result['output'])) {
    $response = [
        'success' => true,
        'stdout' => $result['output'] !== '' ? $result['output'] : '(command executed with no output)',
        'stderr' => '',
        'exit_code' => 0,
        'output' => $result['output'] !== '' ? $result['output'] : '(command executed with no output)',
        'cwd' => $_SESSION['console_cwd'],
        'interrupted' => $result['interrupted'] ?? false
    ];
} else {
    $response = [
        'success' => false,
        'stdout' => '',
        'stderr' => $result['error'] ?? 'Command execution failed',
        'exit_code' => -1,
        'output' => '',
        'error' => $result['error'] ?? 'Command execution failed',
        'cwd' => $_SESSION['console_cwd'],
        'interrupted' => $result['interrupted'] ?? false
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