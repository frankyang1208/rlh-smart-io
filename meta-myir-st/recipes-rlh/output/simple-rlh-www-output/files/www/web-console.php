<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),  // true if HTTPS
    'httponly' => true,
    'samesite' => 'Lax'
]);

session_start();

// Refresh the session cookie to extend expiration
setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// If the user is not logged in redirect to the login page...
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

if ($_SESSION['id'] == 2) { // user is the guest and can only view the overview page
    header('Location: overview.php');
    exit();
}

// Initialize session working directory if not set
if (!isset($_SESSION['console_cwd'])) {
    $_SESSION['console_cwd'] = getcwd();
}

// Reset interrupted flag
$_SESSION['command_interrupted'] = false;

?>

<?php require '_assets/includes/head-include.php'; ?>

    <title>Linux Console Commander</title>
    <style>
        .console-card {
            border-radius: 1rem;
            box-shadow: 0 0.5rem 1rem rgba(0, 0, 0, 0.08);
            border: none;
            overflow: hidden;
        }
        .card-header-console {
            background: #1e2a3e;
            color: #ecf0f1;
            font-weight: 600;
            border-bottom: 1px solid #2c3e50;
            padding: 1rem 1.5rem;
        }
        .terminal-window {
            background-color: #0a0e1a;
            color: #e4e4e4;
            font-family: 'Fira Code', 'SF Mono', 'Cascadia Code', monospace;
            font-size: 14px;
            border-radius: 0.75rem;
            padding: 1rem;
            height: 460px;
            overflow-y: auto;
            white-space: pre-wrap;
            word-break: break-word;
            line-height: 1.4;
            border: 1px solid #2c3e50;
        }
        .terminal-window::-webkit-scrollbar {
            width: 8px;
        }
        .terminal-window::-webkit-scrollbar-track {
            background: #1e2a36;
            border-radius: 4px;
        }
        .terminal-window::-webkit-scrollbar-thumb {
            background: #4a627a;
            border-radius: 4px;
        }
        .command-prompt {
            background: #1e2a3a;
            font-family: monospace;
            font-size: 1rem;
        }
        .btn-console-run {
            background-color: #2c7da0;
            border-color: #2c7da0;
            transition: all 0.2s;
        }
        .btn-console-run:hover {
            background-color: #1f5e7a;
            border-color: #1f5e7a;
        }
        .btn-console-run:disabled {
            opacity: 0.6;
            cursor: not-allowed;
        }
        .btn-console-stop {
            background-color: #dc3545;
            border-color: #dc3545;
            color: white;
            transition: all 0.2s;
            display: none;
        }
        .btn-console-stop:hover {
            background-color: #c82333;
            border-color: #bd2130;
            color: white;
        }
        .btn-console-stop:disabled {
            opacity: 0.6;
            cursor: not-allowed;
        }
        .btn-console-clear {
            background-color: #5c6e7e;
            border-color: #5c6e7e;
        }
        .btn-console-clear:hover {
            background-color: #3e4e5e;
        }
        .output-label {
            font-size: 0.8rem;
            letter-spacing: 0.5px;
            font-weight: 500;
            color: #6c86a3;
        }
        .footer-note {
            font-size: 0.75rem;
            border-top: 1px solid #dee2e6;
            padding-top: 1rem;
            margin-top: 1rem;
            color: #6c757d;
        }
        .command-history-item {
            cursor: pointer;
            transition: background 0.2s;
        }
        .command-history-item:hover {
            background-color: #e9ecef;
        }
        .error_message, .success_message {
            margin-bottom: 1rem;
        }
        .current-dir-display {
            background: #1e2a3e;
            color: #0f0;
            font-family: monospace;
            font-size: 0.9rem;
            border-left: 4px solid #2c7da0;
        }
        .security-info {
            background: #fff3cd;
            border-left: 4px solid #ffc107;
            font-size: 0.8rem;
        }
        .security-allowed {
            color: #155724;
            background: #d4edda;
            border-radius: 4px;
            padding: 2px 6px;
        }
        .security-blocked {
            color: #721c24;
            background: #f8d7da;
            border-radius: 4px;
            padding: 2px 6px;
        }
        .badge-allowed {
            background-color: #28a745;
            color: white;
            font-size: 0.7rem;
        }
        .badge-blocked {
            background-color: #dc3545;
            color: white;
            font-size: 0.7rem;
        }
        .terminal-warning {
            color: #ffc107;
        }
        .terminal-error {
            color: #f8b48c;
        }
        .terminal-success {
            color: #8bc34a;
        }
        .terminal-info {
            color: #64b5f6;
        }
        .terminal-muted {
            color: #6c8b9e;
        }
        .btn-group-console {
            display: flex;
            gap: 10px;
            flex-wrap: wrap;
        }
        .status-indicator {
            display: inline-block;
            width: 10px;
            height: 10px;
            border-radius: 50%;
            margin-right: 8px;
        }
        .status-idle {
            background-color: #28a745;
        }
        .status-running {
            background-color: #ffc107;
            animation: pulse 1s infinite;
        }
        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.3; }
            100% { opacity: 1; }
        }
    </style>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Interactive Linux Console
                <!-- Help link to manual -->
                <a href="manual.php?page=console.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_console" class="error_message" style="display: none;">
                <p></p>
            </div>
            <div id="success_message_console" class="success_message" style="display: none;">
                <p></p>
            </div>
            
            <div class="card console-card mb-4">
                <div class="card-header-console d-flex justify-content-between align-items-center">
                    <span><i class="fas fa-linux me-2"></i> Secure Linux Console</span>
                    <span class="badge bg-warning text-dark"><i class="fas fa-shield-alt"></i> Restricted Access</span>
                </div>
                <div class="card-body bg-white p-4">
                    
                    <!-- CURRENT DIRECTORY DISPLAY -->
                    <div class="form-group row mb-3">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="alert current-dir-display p-2 mb-0">
                                <i class="fas fa-folder-open me-2"></i> 
                                <strong>Current Directory:</strong> 
                                <span id="current_directory"><?php echo htmlspecialchars($_SESSION['console_cwd']); ?></span>
                            </div>
                        </div>
                    </div>
                    
                    <!-- COMMAND INPUT SECTION -->
                    <div class="form-group row mb-3">
                        <label for="linux_command" class="col-sm-2 col-form-label fw-semibold"><i class="fas fa-dollar-sign"></i> Command:</label>
                        <div class="col-sm-10">
                            <div class="input-group">
                                <span class="input-group-text command-prompt text-white" id="prompt_icon">$</span>
                                <input type="text" class="form-control form-control-lg" id="linux_command" 
                                       placeholder="e.g., ls -la, cd .., pwd, systemctl status nginx" autocomplete="off">
                            </div>
                            <div class="form-text text-muted mt-1">
                                <i class="fas fa-info-circle"></i> Type <kbd>help</kbd> for allowed commands | 
                                Press <kbd>Ctrl+C</kbd> or use Stop button to interrupt running commands
                            </div>
                        </div>
                    </div>

                    <!-- BUTTONS: RUN + STOP + CLEAR -->
                    <div class="form-group row mb-4">
                        <div class="col-sm-10 offset-sm-2">
                            <div class="btn-group-console">
                                <button type="button" id="run_cmd_btn" class="btn btn-console-run btn-lg px-4">
                                    <i class="fas fa-play me-2"></i> Run Command
                                </button>
                                <button type="button" id="stop_cmd_btn" class="btn btn-console-stop btn-lg px-4">
                                    <i class="fas fa-stop me-2"></i> Stop Command
                                </button>
                                <button type="button" id="clear_console_btn" class="btn btn-console-clear btn-lg px-4">
                                    <i class="fas fa-eraser me-2"></i> Clear Output
                                </button>
                                <button type="button" id="clear_input_btn" class="btn btn-outline-secondary btn-lg px-3">
                                    <i class="fas fa-undo-alt me-2"></i> Clear Input
                                </button>
                            </div>
                            <div class="mt-2">
                                <span id="status_indicator" class="status-indicator status-idle"></span>
                                <span id="status_text" class="text-muted small">Idle</span>
                            </div>
                        </div>
                    </div>

                    <!-- OUTPUT SECTION -->
                    <div class="mt-3">
                        <div class="d-flex justify-content-between align-items-center mb-2">
                            <label class="output-label"><i class="fas fa-scroll"></i> COMMAND OUTPUT</label>
                            <span id="cmd_timestamp" class="small text-muted"></span>
                        </div>
                        <div class="terminal-window" id="console_output_area">
                            <span class="terminal-muted">// Welcome to Secure Linux Console Commander</span><br>
                            <span class="terminal-muted">// Directory changes persist across commands</span><br>
                            <span class="terminal-info">// Current directory: <?php echo htmlspecialchars($_SESSION['console_cwd']); ?></span><br>
                            <span class="terminal-muted">// Press Ctrl+C or click Stop to interrupt running commands</span><br>
                            <span class="terminal-muted">// --------------------------------------------</span><br>
                        </div>
                    </div>

                    <!-- Command History Section -->
                    <div class="row mt-4">
                        <div class="col-md-12">
                            <div class="card">
                                <div class="card-header bg-light">
                                    <i class="fas fa-history me-2"></i> Command History (Last 10) - Click to reuse
                                </div>
                                <div class="card-body p-2" id="command_history_list" style="max-height: 150px; overflow-y: auto;">
                                    <div class="text-muted text-center small p-2">No commands executed yet</div>
                                </div>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
    </div>
    
    <script>
        // DOM elements
        const commandInput = document.getElementById('linux_command');
        const runBtn = document.getElementById('run_cmd_btn');
        const stopBtn = document.getElementById('stop_cmd_btn');
        const clearOutputBtn = document.getElementById('clear_console_btn');
        const clearInputBtn = document.getElementById('clear_input_btn');
        const outputArea = document.getElementById('console_output_area');
        const timestampSpan = document.getElementById('cmd_timestamp');
        const errorMsgDiv = document.getElementById('error_message_console');
        const successMsgDiv = document.getElementById('success_message_console');
        const commandHistoryList = document.getElementById('command_history_list');
        const currentDirSpan = document.getElementById('current_directory');
        const promptIcon = document.getElementById('prompt_icon');
        const statusIndicator = document.getElementById('status_indicator');
        const statusText = document.getElementById('status_text');
        
        // Store command history (max 10)
        let commandHistory = [];
        let isCommandRunning = false;
        let currentCommand = '';
        
        // Helper: show temporary status message
        function showErrorMessage(message) {
            errorMsgDiv.style.display = 'block';
            errorMsgDiv.querySelector('p').innerHTML = `<i class="fas fa-exclamation-triangle me-2"></i>${message}`;
            successMsgDiv.style.display = 'none';
            setTimeout(() => {
                errorMsgDiv.style.display = 'none';
            }, 5000);
        }
        
        function showSuccessMessage(message) {
            successMsgDiv.style.display = 'block';
            successMsgDiv.querySelector('p').innerHTML = `<i class="fas fa-check-circle me-2"></i>${message}`;
            errorMsgDiv.style.display = 'none';
            setTimeout(() => {
                successMsgDiv.style.display = 'none';
            }, 3000);
        }
        
        // Set status indicator
        function setStatus(status) {
            if (status === 'running') {
                statusIndicator.className = 'status-indicator status-running';
                statusText.textContent = 'Command Running...';
                statusText.style.color = '#ffc107';
            } else {
                statusIndicator.className = 'status-indicator status-idle';
                statusText.textContent = 'Idle';
                statusText.style.color = '#6c757d';
            }
        }
        
        // Function to append text to terminal
        function appendToTerminal(text, type = 'normal') {
            const timestamp = new Date().toLocaleTimeString();
            const wrapperDiv = document.createElement('div');
            wrapperDiv.style.marginBottom = '6px';
            wrapperDiv.style.borderBottom = '1px solid #2c3e5022';
            wrapperDiv.style.paddingBottom = '4px';
            
            const timeSpan = document.createElement('span');
            timeSpan.className = 'terminal-muted small me-2';
            timeSpan.innerText = `[${timestamp}]`;
            
            const contentSpan = document.createElement('span');
            contentSpan.style.fontFamily = 'monospace';
            
            switch(type) {
                case 'error':
                    contentSpan.className = 'terminal-error';
                    break;
                case 'warning':
                    contentSpan.className = 'terminal-warning';
                    break;
                case 'success':
                    contentSpan.className = 'terminal-success';
                    break;
                case 'info':
                    contentSpan.className = 'terminal-info';
                    break;
                default:
                    contentSpan.style.color = '#d4d4dc';
            }
            contentSpan.innerText = text;
            
            wrapperDiv.appendChild(timeSpan);
            wrapperDiv.appendChild(contentSpan);
            outputArea.appendChild(wrapperDiv);
            outputArea.scrollTop = outputArea.scrollHeight;
        }
        
        // Update current directory display
        function updateCurrentDirectory(newDir) {
            if (newDir) {
                currentDirSpan.innerText = newDir;
                promptIcon.title = newDir;
            }
        }
        
        // Clear entire output area
        function clearConsoleOutput() {
            outputArea.innerHTML = '';
            const placeholderLine = document.createElement('div');
            placeholderLine.className = 'terminal-muted';
            placeholderLine.style.fontStyle = 'italic';
            placeholderLine.innerText = '// Console cleared. Run a new command.';
            outputArea.appendChild(placeholderLine);
            timestampSpan.innerText = '';
            showSuccessMessage('Output cleared');
        }
        
        // Clear input field
        function clearInputField() {
            commandInput.value = '';
            commandInput.focus();
            showSuccessMessage('Input field cleared');
        }
        
        // Update command history UI
        function updateCommandHistoryUI() {
            if (commandHistory.length === 0) {
                commandHistoryList.innerHTML = '<div class="text-muted text-center small p-2">No commands executed yet</div>';
                return;
            }
            
            commandHistoryList.innerHTML = '';
            commandHistory.forEach((cmd, index) => {
                const historyItem = document.createElement('div');
                historyItem.className = 'command-history-item p-2 border-bottom small';
                historyItem.innerHTML = `<i class="fas fa-terminal text-secondary me-2"></i><code>${escapeHtml(cmd)}</code>`;
                historyItem.addEventListener('click', () => {
                    commandInput.value = cmd;
                    commandInput.focus();
                });
                commandHistoryList.appendChild(historyItem);
            });
        }
        
        // Simple escape function to prevent XSS
        function escapeHtml(str) {
            return str.replace(/[&<>]/g, function(m) {
                if (m === '&') return '&amp;';
                if (m === '<') return '&lt;';
                if (m === '>') return '&gt;';
                return m;
            });
        }
        
        // Add command to history (maintain max 10)
        function addToHistory(command) {
            const index = commandHistory.indexOf(command);
            if (index !== -1) {
                commandHistory.splice(index, 1);
            }
            commandHistory.unshift(command);
            if (commandHistory.length > 10) {
                commandHistory.pop();
            }
            updateCommandHistoryUI();
        }
        
        // Stop running command
        async function stopCommand() {
            if (!isCommandRunning) {
                showErrorMessage('No command is currently running');
                return;
            }
            
            if (!confirm('Are you sure you want to stop the running command?')) {
                return;
            }
            
            appendToTerminal('⟳ Sending stop signal...', 'warning');
            
            try {
                const formData = new FormData();
                formData.append('action', 'stop_command');
                
                const response = await fetch('_assets/admin/admin-console-exec.php', {
                    method: 'POST',
                    body: formData
                });
                
                const data = await response.json();
                
                if (data.success) {
                    appendToTerminal('✓ Command stopped by user', 'warning');
                    isCommandRunning = false;
                    runBtn.disabled = false;
                    stopBtn.style.display = 'none';
                    setStatus('idle');
                    showSuccessMessage('Command stopped successfully');
                } else {
                    appendToTerminal('✗ Failed to stop command: ' + data.error, 'error');
                    showErrorMessage('Failed to stop command: ' + data.error);
                }
            } catch (err) {
                console.error('Error stopping command:', err);
                appendToTerminal('✗ Error stopping command: ' + err.message, 'error');
                showErrorMessage('Error stopping command');
            }
        }
        
        // Display help message
        function showHelp() {
            appendToTerminal('=== Allowed Commands ===', 'info');
            appendToTerminal('  System: ls, pwd, cd, echo, df, free, ps, uptime, whoami', 'normal');
            appendToTerminal('  File View: cat, head, tail, grep, find', 'normal');
            appendToTerminal('  Service: systemctl status|restart|stop|start (allowed services)', 'normal');
            appendToTerminal('  Network: ping, netstat, ss, nslookup, dig, host, traceroute', 'normal');
            appendToTerminal('  IP Config: ip addr, ip route, ifconfig, route -n (read-only)', 'normal');
            appendToTerminal('', 'normal');
            appendToTerminal('=== Blocked Commands ===', 'error');
            appendToTerminal('  rm, touch, mv, cp, chmod, mkdir, kill, sudo', 'error');
            appendToTerminal('  wget, scp, rsync, iptables', 'error');
            appendToTerminal('  Access to /var/www directory', 'error');
            appendToTerminal('  Modifying network configuration', 'error');
        }
        
        // Core function to send command to backend
        async function executeCommand(command) {
            if (!command.trim()) {
                showErrorMessage('Please enter a valid Linux command.');
                return false;
            }
            
            // Show help if requested
            if (command.trim().toLowerCase() === 'help') {
                showHelp();
                return true;
            }
            
            // Check if command is running
            if (isCommandRunning) {
                showErrorMessage('A command is already running. Please stop it first.');
                return false;
            }
            
            // Disable button during execution
            runBtn.disabled = true;
            stopBtn.style.display = 'inline-block';
            isCommandRunning = true;
            currentCommand = command;
            setStatus('running');
            
            const originalBtnHtml = runBtn.innerHTML;
            runBtn.innerHTML = '<i class="fas fa-spinner fa-spin me-2"></i>Executing...';
            
            // Show in terminal that command is running with current directory context
            const currentDir = currentDirSpan.innerText;
            appendToTerminal(`$ ${command}`, 'info');
            
            try {
                const formData = new FormData();
                formData.append('linux_cmd', command);
                
                const response = await fetch('_assets/admin/admin-console-exec.php', {
                    method: 'POST',
                    body: formData
                });
                
                if (!response.ok) {
                    throw new Error(`HTTP error ${response.status}`);
                }
                
                const data = await response.json();
                
                // Update current directory if returned from backend
                if (data.cwd) {
                    updateCurrentDirectory(data.cwd);
                }
                
                if (data.success) {
                    // Add to command history
                    addToHistory(command);
                    
                    // Display stdout
                    if (data.stdout && data.stdout.trim() !== '') {
                        const lines = data.stdout.split('\n');
                        for (const line of lines) {
                            if (line.trim() !== '') {
                                appendToTerminal(line, 'normal');
                            }
                        }
                    } else {
                        appendToTerminal('[command executed successfully with no output]', 'success');
                    }
                    
                    timestampSpan.innerText = `Last executed: ${new Date().toLocaleString()}`;
                    showSuccessMessage('Command executed successfully');
                } else {
                    let errMsg = data.error || data.stderr || 'Unknown backend error';
                    appendToTerminal(`Error: ${errMsg}`, 'error');
                    showErrorMessage(`Execution failed: ${errMsg}`);
                }
            } catch (err) {
                console.error('Fetch error:', err);
                if (err.name === 'AbortError') {
                    appendToTerminal('Command interrupted by user', 'warning');
                } else {
                    appendToTerminal(`System error: ${err.message}`, 'error');
                    showErrorMessage(`Network/Server error: ${err.message}`);
                }
            } finally {
                isCommandRunning = false;
                runBtn.disabled = false;
                stopBtn.style.display = 'none';
                setStatus('idle');
                runBtn.innerHTML = originalBtnHtml;
                commandInput.value = '';
                commandInput.focus();
            }
            return true;
        }
        
        // Event Listeners
        runBtn.addEventListener('click', () => {
            const cmd = commandInput.value.trim();
            if (cmd === '') {
                showErrorMessage('Please type a command before running.');
                commandInput.focus();
                return;
            }
            executeCommand(cmd);
        });
        
        stopBtn.addEventListener('click', stopCommand);
        
        clearOutputBtn.addEventListener('click', clearConsoleOutput);
        clearInputBtn.addEventListener('click', clearInputField);
    
        // Tab autocomplete functionality
        let currentSuggestions = [];
        let suggestionIndex = -1;
        let originalCommand = '';
        let suggestionDisplayTimeout = null;
        
        // Create suggestion dropdown element
        function createSuggestionDropdown() {
            const dropdown = document.createElement('div');
            dropdown.id = 'autocomplete-suggestions';
            dropdown.style.cssText = `
                position: absolute;
                background: #2d2d2d;
                color: #f8f8f2;
                border: 1px solid #444;
                border-radius: 4px;
                max-height: 200px;
                overflow-y: auto;
                z-index: 1000;
                font-family: monospace;
                font-size: 14px;
                box-shadow: 0 2px 8px rgba(0,0,0,0.3);
                display: none;
            `;
            document.body.appendChild(dropdown);
            return dropdown;
        }
        
        const suggestionDropdown = createSuggestionDropdown();
        
        // Position dropdown below input
        function positionDropdown() {
            const rect = commandInput.getBoundingClientRect();
            suggestionDropdown.style.left = rect.left + 'px';
            suggestionDropdown.style.top = (rect.bottom + 2) + 'px';
            suggestionDropdown.style.width = (rect.width - 10) + 'px';
        }
        
        // Show suggestions
        function showSuggestions(suggestions, searchTerm) {
            if (!suggestions || suggestions.length === 0) {
                suggestionDropdown.style.display = 'none';
                return;
            }
            
            currentSuggestions = suggestions;
            suggestionIndex = -1;
            
            suggestionDropdown.innerHTML = '';
            suggestions.forEach((suggestion, index) => {
                const item = document.createElement('div');
                item.style.cssText = `
                    padding: 6px 12px;
                    cursor: pointer;
                    border-bottom: 1px solid #444;
                `;
                item.innerHTML = suggestion;
                item.addEventListener('click', () => {
                    selectSuggestion(suggestion);
                });
                item.addEventListener('mouseenter', () => {
                    suggestionIndex = index;
                    highlightSuggestion();
                });
                suggestionDropdown.appendChild(item);
            });
            
            positionDropdown();
            suggestionDropdown.style.display = 'block';
            
            // Auto-hide after 3 seconds if no interaction
            if (suggestionDisplayTimeout) clearTimeout(suggestionDisplayTimeout);
            suggestionDisplayTimeout = setTimeout(() => {
                suggestionDropdown.style.display = 'none';
            }, 3000);
        }
        
        function highlightSuggestion() {
            const items = suggestionDropdown.querySelectorAll('div');
            items.forEach((item, index) => {
                if (index === suggestionIndex) {
                    item.style.background = '#4a6a8a';
                } else {
                    item.style.background = '#2d2d2d';
                }
            });
        }
        
        function selectSuggestion(suggestion) {
            // Get current command and replace the last word
            const currentCmd = commandInput.value;
            const parts = currentCmd.split(/\s+/);
            
            if (parts.length === 1) {
                // Single word command
                commandInput.value = suggestion;
            } else {
                // Multi-word command - replace last part
                parts[parts.length - 1] = suggestion;
                commandInput.value = parts.join(' ');
            }
            
            suggestionDropdown.style.display = 'none';
            commandInput.focus();
        }
        
        // Autocomplete function
        async function getAutocomplete(partial) {
            if (!partial || partial.trim() === '') {
                suggestionDropdown.style.display = 'none';
                return;
            }
            
            try {
                const response = await fetch('_assets/admin/admin-console-exec.php?autocomplete=1&partial=' + encodeURIComponent(partial));
                const data = await response.json();
                
                if (data.suggestions && data.suggestions.length > 0) {
                    showSuggestions(data.suggestions, partial);
                } else {
                    suggestionDropdown.style.display = 'none';
                }
            } catch (err) {
                console.error('Autocomplete error:', err);
                suggestionDropdown.style.display = 'none';
            }
        }
        
        // Debounce function to avoid too many requests
        let debounceTimeout;
        function debouncedAutocomplete(partial) {
            if (debounceTimeout) clearTimeout(debounceTimeout);
            debounceTimeout = setTimeout(() => {
                getAutocomplete(partial);
            }, 100);
        }
        
        // Handle Tab key for autocomplete
        commandInput.addEventListener('keydown', (e) => {
            if (e.key === 'Tab') {
                e.preventDefault();
                
                const currentValue = commandInput.value;
                const cursorPos = commandInput.selectionStart;
                const textBeforeCursor = currentValue.substring(0, cursorPos);
                
                // If we have suggestions and tab is pressed
                if (currentSuggestions.length > 0) {
                    if (suggestionIndex < currentSuggestions.length - 1) {
                        suggestionIndex++;
                        highlightSuggestion();
                    } else {
                        suggestionIndex = 0;
                        highlightSuggestion();
                    }
                    
                    // Show the selected suggestion in input temporarily
                    const selectedSuggestion = currentSuggestions[suggestionIndex];
                    const parts = currentValue.split(/\s+/);
                    if (parts.length === 1) {
                        commandInput.value = selectedSuggestion;
                    } else {
                        parts[parts.length - 1] = selectedSuggestion;
                        commandInput.value = parts.join(' ');
                    }
                    commandInput.setSelectionRange(commandInput.value.length, commandInput.value.length);
                } else {
                    // Get autocomplete for the last word
                    const lastWord = textBeforeCursor.split(/\s+/).pop();
                    if (lastWord && lastWord.length > 0) {
                        getAutocomplete(lastWord);
                    }
                }
            }
            
            // Handle Escape to close suggestions
            if (e.key === 'Escape') {
                suggestionDropdown.style.display = 'none';
                currentSuggestions = [];
                suggestionIndex = -1;
            }
        });
        
        // Update suggestions as user types
        commandInput.addEventListener('input', (e) => {
            const value = e.target.value;
            const cursorPos = commandInput.selectionStart;
            const textBeforeCursor = value.substring(0, cursorPos);
            const lastWord = textBeforeCursor.split(/\s+/).pop();
            
            if (lastWord && lastWord.length >= 2) {  // Only suggest after 2 characters
                debouncedAutocomplete(lastWord);
            } else {
                suggestionDropdown.style.display = 'none';
                currentSuggestions = [];
            }
        });
        
        // Close suggestions when input loses focus
        commandInput.addEventListener('blur', () => {
            setTimeout(() => {
                suggestionDropdown.style.display = 'none';
            }, 200);
        });
        
        // Reposition dropdown on window resize or scroll
        window.addEventListener('resize', () => {
            if (suggestionDropdown.style.display === 'block') {
                positionDropdown();
            }
        });
        
        window.addEventListener('scroll', () => {
            if (suggestionDropdown.style.display === 'block') {
                positionDropdown();
            }
        });
        
        // Optional: Add keyboard navigation for suggestions
        commandInput.addEventListener('keydown', (e) => {
            if (currentSuggestions.length === 0) return;
            
            if (e.key === 'ArrowDown') {
                e.preventDefault();
                if (suggestionIndex < currentSuggestions.length - 1) {
                    suggestionIndex++;
                    highlightSuggestion();
                }
            } else if (e.key === 'ArrowUp') {
                e.preventDefault();
                if (suggestionIndex > 0) {
                    suggestionIndex--;
                    highlightSuggestion();
                } else if (suggestionIndex === -1) {
                    suggestionIndex = currentSuggestions.length - 1;
                    highlightSuggestion();
                }
            } else if (e.key === 'Enter' && suggestionIndex >= 0) {
                e.preventDefault();
                if (currentSuggestions[suggestionIndex]) {
                    selectSuggestion(currentSuggestions[suggestionIndex]);
                }
            }
        });
    
        // Support pressing Enter key
        commandInput.addEventListener('keypress', (e) => {
            if (e.key === 'Enter') {
                e.preventDefault();
                if (isCommandRunning) {
                    // If command is running, Enter triggers stop
                    stopCommand();
                } else if (commandInput.value.trim() !== '') {
                    runBtn.click();
                } else {
                    showErrorMessage('Empty command — type something first');
                }
            }
        });
    
        // Ctrl+C support to stop command
        document.addEventListener('keydown', (e) => {
            if (e.ctrlKey && e.key === 'c') {
                if (isCommandRunning) {
                    e.preventDefault();
                    stopCommand();
                }
            }
        });
    
        // Initial focus
        commandInput.focus();
        
        // Welcome message in console
        console.log('Secure Linux Console Commander ready!');
        console.log('Type "help" to see allowed commands');
        console.log('Press Ctrl+C or click Stop to interrupt running commands');
    </script>
    
<?php require '_assets/includes/foot-include.php'; ?>