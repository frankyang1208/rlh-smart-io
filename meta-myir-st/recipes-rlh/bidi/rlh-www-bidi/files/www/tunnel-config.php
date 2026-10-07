<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600;

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);
session_start();

setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}
if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Load all three config rows
$rowIO = mysqli_fetch_assoc(mysqli_query($con, "SELECT * FROM pair_io FOR UPDATE;"));
$rowI  = mysqli_fetch_assoc(mysqli_query($con, "SELECT * FROM pair_i  FOR UPDATE;"));
$rowO  = mysqli_fetch_assoc(mysqli_query($con, "SELECT * FROM pair_o  FOR UPDATE;"));

// --- Legacy (pair_io) values ---
$linkIO   = $rowIO['link'];
$modeIO   = isset($rowIO['mode']) ? (int)$rowIO['mode'] : 0;   // 0 = per-channel, 1 = legacy
$typeIO   = $rowIO['type'];
$pairipIO = $rowIO['pairip'];
$portIO   = $rowIO['port'];
$cryptoIO = $rowIO['crypto'];

// --- Input (pair_i) values ---
$linkI   = $rowI['link'];
$typeI   = $rowI['type'];
$pairipI = $rowI['pairip'];
$portI   = $rowI['port'];
$cryptoI = $rowI['crypto'];

// --- Output (pair_o) values ---
$linkO   = $rowO['link'];
$typeO   = $rowO['type'];
$pairipO = $rowO['pairip'];
$portO   = $rowO['port'];
$cryptoO = $rowO['crypto'];

// Derived flags
$legacyActive = ($modeIO == 1);

$checked1I = ($linkI   == 1) ? 'checked="checked"' : '';
$checked3I = ($cryptoI == 1) ? 'checked="checked"' : '';
$checked1O = ($linkO   == 1) ? 'checked="checked"' : '';
$checked3O = ($cryptoO == 1) ? 'checked="checked"' : '';
$checked1IO = ($linkIO   == 1) ? 'checked="checked"' : '';
$checked3IO = ($cryptoIO == 1) ? 'checked="checked"' : '';

// Safe port values for HTML min="1"
$portIO_safe = ($portIO > 0 && $portIO <= 65535) ? $portIO : 1;
$portI_safe  = ($portI  > 0 && $portI  <= 65535) ? $portI  : 1;
$portO_safe  = ($portO  > 0 && $portO  <= 65535) ? $portO  : 1;

?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>TCP/TLS Tunnel Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">TCP/TLS Tunnel Configuration
                <a href="manual.php?page=tunnel.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>

            <div class="alert alert-info mb-4" role="alert" style="border-left: 4px solid #17a2b8;">
                <p class="mb-2">TCP/TLS Tunnel allows secure communication between local and remote input/output units for coordinated control and monitoring.</p>
                <p class="mb-0 mt-2"><small class="text-muted">Configure operation mode, endpoints, and encryption settings below.</small></p>
            </div>

            <?php if (!empty($_SESSION['error_message'])): ?>
            <div class="error_message"><p><?php echo $_SESSION['error_message']; unset($_SESSION['error_message']); ?></p></div>
            <?php endif; ?>
            <?php if (!empty($_SESSION['success_message'])): ?>
            <div class="success_message"><p><?php echo $_SESSION['success_message']; unset($_SESSION['success_message']); ?></p></div>
            <?php endif; ?>

            <form action="_assets/admin/admin-tunnel-config.php" method="post" novalidate id="tunnel_config_form">

                <!-- ============================================================
                     TOP-LEVEL MODE SELECTOR
                     ============================================================ -->
                <div class="card mb-4">
                    <div class="card-header bg-white"><strong>TCP/TLS Pairing Mode</strong></div>
                    <div class="card-body">

                        <div class="form-check mb-2">
                            <input class="form-check-input" type="radio" name="top_mode"
                                   id="top_mode_perchannel" value="perchannel"
                                   <?php echo !$legacyActive ? 'checked' : ''; ?>>
                            <label class="form-check-label" for="top_mode_perchannel">
                                <strong>Per-channel:</strong> Configure INPUT and OUTPUT independently
                                (each can be Client or Server).
                            </label>
                        </div>

                        <div class="form-check mb-0">
                            <input class="form-check-input" type="radio" name="top_mode"
                                   id="top_mode_legacy" value="legacy"
                                   <?php echo $legacyActive ? 'checked' : ''; ?>>
                            <label class="form-check-label" for="top_mode_legacy">
                                <strong>Legacy: Single Smart IO Pairing</strong>
                            </label>
                            <small id="legacyModeHelp" class="form-text text-muted d-block mt-1" style="max-width: 900px;">
                                Applies to all INPUT and OUTPUT channels. Uses legacy two-device
                                communication with automatic Client/Server role selection.
                            </small>
                        </div>

                    </div>
                </div>

                <!-- ============================================================
                     LEGACY SHARED FIELDS
                     ============================================================ -->
                <div id="legacy_shared_wrapper" style="display: none;">
                    <div class="card mb-4">
                        <div class="card-header bg-white">
                            <strong>Legacy Shared Settings</strong>
                            <small class="text-muted d-block">Applied to both INPUT and OUTPUT.</small>
                        </div>
                        <div class="card-body">

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="legacy_enable"
                                               name="legacy_enable" <?php echo $checked1IO; ?>>
                                        <label class="form-check-label">
                                            Enable Legacy TCP/TLS Tunnel Communication
                                        </label>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Pairing Mode:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select" id="io_mode" name="io_mode">
                                        <option value="0" <?php echo ($typeIO == 0) ? 'selected' : ''; ?>>
                                            Client: Pair with Single Remote Unit
                                        </option>
                                        <option value="1" <?php echo ($typeIO == 1) ? 'selected' : ''; ?>>
                                            Server: Pair with Single Remote Units
                                        </option>
                                    </select>
                                </div>
                            </div>

                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label" for="legacy_remote_ip">Remote IP:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="legacy_remote_ip"
                                           name="legacy_remote_ip"
                                           value="<?php echo htmlspecialchars($pairipIO); ?>" maxlength="50">
                                    <small class="form-text text-muted">
                                        IP address of the paired remote unit.
                                    </small>
                                </div>
                            </div>

                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label" for="legacy_remote_port">Remote Port:</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="legacy_remote_port"
                                           name="legacy_remote_port"
                                           value="<?php echo $portIO_safe; ?>" min="1" max="65535">
                                    <small class="form-text text-muted">
                                        Remote unit's listening port (1–65535).
                                    </small>
                                </div>
                            </div>

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="legacy_enable_tls"
                                               name="legacy_enable_tls" <?php echo $checked3IO; ?>>
                                        <label class="form-check-label">Enable TLS Encryption</label>
                                        <div class="alert alert-warning alert-dismissible mt-2" style="max-width: 600px;">
                                            Using previously saved certificates or upload new ones if needed.
                                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                        </div>
                                    </div>
                                </div>
                            </div>

                        </div>
                    </div>
                </div><!-- /legacy_shared_wrapper -->

                <!-- ============================================================
                     PER-CHANNEL SETTINGS
                     ============================================================ -->
                <div id="perchannel_wrapper" style="display: none;">

                    <!-- Info banner explaining the port model -->
                    <div class="alert alert-secondary mb-4" role="alert"
                         style="border-left: 4px solid #6c757d;">
                        <strong><i class="fas fa-info-circle mr-1"></i> Port rules for Input and Output channels</strong>
                        <p class="mb-2 mt-1">
                            Input and Output are <strong>separate applications</strong>. A TCP/TLS port on
                            this device can only be used by one application at a time. Whether they can
                            share a port depends on their roles:
                        </p>
                        <ul class="mb-0 pl-3">
                            <li>
                                <strong>Pairing with different remote devices:</strong> use
                                <strong>different ports</strong>. Each side listens on its own port.
                            </li>
                            <li>
                                <strong>Both sides configured as Server:</strong> use
                                <strong>different ports</strong>. Two listeners cannot share the same port.
                            </li>
                            <li>
                                <strong>Pairing with the same remote device</strong> and only one side
                                listens (one Client, one Server): the ports
                                <strong>may be the same</strong>.
                            </li>
                            <li>
                                <strong>Local loopback pairing</strong> (Input remote IP =
                                <code>127.0.0.1</code>, Output is Server): set
                                <strong>both ports to the same value</strong>.
                            </li>
                        </ul>
                    </div>

                    <!-- INPUT CHANNEL -->
                    <div class="card mb-4">
                        <div class="card-header bg-white">
                            <strong>Input Channels</strong>
                            <small class="text-muted d-block">
                                Endpoint for incoming sensor / input-unit connections.
                            </small>
                        </div>
                        <div class="card-body">

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="input_enable"
                                               name="input_enable" <?php echo $checked1I; ?>>
                                        <label class="form-check-label">
                                            Enable Input Channels TCP/TLS Tunnel Communication
                                        </label>
                                    </div>
                                </div>
                            </div>

                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Pairing Mode:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select"
                                            id="input_mode" name="input_mode">
                                        <option value="0" <?php echo ($typeI == 0) ? 'selected' : ''; ?>>
                                            Client: Pair with Single Remote Unit
                                        </option>
                                        <option value="1" <?php echo ($typeI == 1) ? 'selected' : ''; ?>>
                                            Server: Pair with Multiple Remote Units
                                        </option>
                                    </select>
                                </div>
                            </div>

                            <div class="form-group row input-client-field">
                                <label class="col-sm-2 col-form-label" for="input_remote_ip">Remote IP:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="input_remote_ip"
                                           name="input_remote_ip"
                                           value="<?php echo htmlspecialchars($pairipI); ?>" maxlength="50">
                                    <small class="form-text text-muted">
                                        Client Mode: IP address of the remote unit.
                                        Use <code>127.0.0.1</code> to pair with the Output channel
                                        on this same device.
                                    </small>
                                </div>
                            </div>

                            <div class="form-group row input-server-field" id="input_listen_ip">
                                <label class="col-sm-2 col-form-label">Accept IP List:</label>
                                <div class="col-sm-10">
                                    <div class="d-flex mb-2">
                                        <input type="text" class="form-control mr-2" id="inputIpInput"
                                               placeholder="Enter IP Address" style="width:auto;flex:1;">
                                        <button type="button" class="btn btn-primary"
                                                onclick="addIp('input')">Add IP</button>
                                    </div>
                                    <div id="inputIpListContainer"></div>
                                    <small class="form-text text-muted">Server Mode: Add IP addresses of allowed remote units.</small>
                                </div>
                            </div>

                            <!-- INPUT PORT -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label" for="input_remote_port"
                                       id="inputPortLabel">Input Remote Port:</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="input_remote_port"
                                           name="input_remote_port"
                                           value="<?php echo $portI_safe; ?>" min="1" max="65535">
                                    <small class="form-text text-muted">
                                        <i class="fas fa-link"></i>
                                        For <strong>local loopback pairing</strong>
                                        (Input remote IP = <code>127.0.0.1</code>), set this
                                        <strong>equal to the Output port</strong>. For pairing with
                                        different remote devices, use a <strong>different port</strong>
                                        from the Output side.
                                    </small>
                                </div>
                            </div>

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="input_enable_tls"
                                               name="input_enable_tls" <?php echo $checked3I; ?>>
                                        <label class="form-check-label">Enable TLS Encryption</label>
                                        <div class="alert alert-warning alert-dismissible mt-2" style="max-width: 600px;">
                                            Using previously saved certificates or upload new ones if needed.
                                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                        </div>
                                    </div>
                                </div>
                            </div>

                        </div>
                    </div>

                    <!-- OUTPUT CHANNEL -->
                    <div class="card mb-4">
                        <div class="card-header bg-white">
                            <strong>Output Channels</strong>
                            <small class="text-muted d-block">
                                Endpoint for outgoing relay / output-unit connections.
                            </small>
                        </div>
                        <div class="card-body">

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="output_enable"
                                               name="output_enable" <?php echo $checked1O; ?>>
                                        <label class="form-check-label">
                                            Enable Output Channels TCP/TLS Tunnel Communication
                                        </label>
                                    </div>
                                </div>
                            </div>

                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label">Pairing Mode:</label>
                                <div class="col-sm-10">
                                    <select class="form-control default_select"
                                            id="output_mode" name="output_mode">
                                        <option value="0" <?php echo ($typeO == 0) ? 'selected' : ''; ?>>
                                            Client: Pair with Single Remote Unit
                                        </option>
                                        <option value="1" <?php echo ($typeO == 1) ? 'selected' : ''; ?>>
                                            Server: Pair with Multiple Remote Units
                                        </option>
                                    </select>
                                </div>
                            </div>

                            <div class="form-group row output-client-field">
                                <label class="col-sm-2 col-form-label" for="output_remote_ip">Remote IP:</label>
                                <div class="col-sm-10">
                                    <input type="text" class="form-control" id="output_remote_ip"
                                           name="output_remote_ip"
                                           value="<?php echo htmlspecialchars($pairipO); ?>" maxlength="50">
                                    <small class="form-text text-muted">
                                        Client Mode: IP address of the remote unit.
                                        Use <code>127.0.0.1</code> to pair with the Input channel
                                        on this same device.
                                    </small>
                                </div>
                            </div>

                            <div class="form-group row output-server-field" id="output_listen_ip">
                                <label class="col-sm-2 col-form-label">Accept IP List:</label>
                                <div class="col-sm-10">
                                    <div class="d-flex mb-2">
                                        <input type="text" class="form-control mr-2" id="outputIpInput"
                                               placeholder="Enter IP Address" style="width:auto;flex:1;">
                                        <button type="button" class="btn btn-primary"
                                                onclick="addIp('output')">Add IP</button>
                                    </div>
                                    <div id="outputIpListContainer"></div>
                                    <small class="form-text text-muted">Server Mode: Add IP addresses of allowed remote units.</small>
                                </div>
                            </div>

                            <!-- OUTPUT PORT -->
                            <div class="form-group row">
                                <label class="col-sm-2 col-form-label" for="output_remote_port"
                                       id="outputPortLabel">Output Remote Port:</label>
                                <div class="col-sm-10">
                                    <input type="number" class="form-control" id="output_remote_port"
                                           name="output_remote_port"
                                           value="<?php echo $portO_safe; ?>" min="1" max="65535">
                                    <small class="form-text text-muted">
                                        <i class="fas fa-link"></i>
                                        For <strong>local loopback pairing</strong>
                                        (Input remote IP = <code>127.0.0.1</code>), set this
                                        <strong>equal to the Input port</strong>. For pairing with
                                        different remote devices, use a <strong>different port</strong>
                                        from the Input side.
                                    </small>

                                    <!-- Live hint shown by JS -->
                                    <div id="portRelationHint" class="mt-2" style="display:none;"></div>
                                </div>
                            </div>

                            <div class="form-group row mb-0">
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10">
                                    <div class="form-check">
                                        <input class="form-check-input" type="checkbox" id="output_enable_tls"
                                               name="output_enable_tls" <?php echo $checked3O; ?>>
                                        <label class="form-check-label">Enable TLS Encryption</label>
                                        <div class="alert alert-warning alert-dismissible mt-2" style="max-width: 600px;">
                                            Using previously saved certificates or upload new ones if needed.
                                            <button type="button" class="close" data-dismiss="alert" aria-label="Close"><span aria-hidden="true">×</span></button>
                                        </div>
                                    </div>
                                </div>
                            </div>

                        </div>
                    </div>

                </div><!-- /perchannel_wrapper -->

                <div class="card-footer bg-white">
                    <button type="submit" class="btn btn-primary btn-lg" name="submit">Save</button>
                </div>

            </form>
        </div>
    </div>

<script>
    // ---------------------------------------------------------------------------
    // Element references
    // ---------------------------------------------------------------------------
    const topModeRadios     = document.querySelectorAll('input[name="top_mode"]');
    const legacyWrapper     = document.getElementById('legacy_shared_wrapper');
    const perChannelWrapper = document.getElementById('perchannel_wrapper');

    const inputMode   = document.getElementById('input_mode');
    const outputMode  = document.getElementById('output_mode');

    const inputPortEl   = document.getElementById('input_remote_port');
    const outputPortEl  = document.getElementById('output_remote_port');
    const inputIpEl     = document.getElementById('input_remote_ip');
    const outputIpEl    = document.getElementById('output_remote_ip');
    const hintEl        = document.getElementById('portRelationHint');

    // ---------------------------------------------------------------------------
    // Top-level mode (per-channel vs legacy)
    // ---------------------------------------------------------------------------
    function getTopMode() {
        for (const r of topModeRadios) if (r.checked) return r.value;
        return 'perchannel';
    }

    function toggleTopMode() {
        const mode = getTopMode();
        const isLegacy = (mode === 'legacy');

        legacyWrapper.style.display     = isLegacy ? 'block' : 'none';
        perChannelWrapper.style.display = isLegacy ? 'none'  : 'block';

        // Disable the hidden half so HTML5 validation skips it
        // and it is not included in the POST body.
        document.querySelectorAll('#legacy_shared_wrapper input')
            .forEach(el => { el.disabled = !isLegacy; });

        document.querySelectorAll('#perchannel_wrapper input, #perchannel_wrapper select')
            .forEach(el => { el.disabled = isLegacy; });

        updatePortRelationHint();
    }

    // ---------------------------------------------------------------------------
    // Per-channel mode (client vs server)
    // ---------------------------------------------------------------------------
    function toggleChannel(channel) {
        const select = document.getElementById(channel + '_mode');
        if (!select) return;
        const mode = select.value;

        document.querySelectorAll('.' + channel + '-client-field').forEach(el => {
            el.style.display = (mode === '0') ? 'flex' : 'none';
        });
        document.querySelectorAll('.' + channel + '-server-field').forEach(el => {
            el.style.display = (mode === '1') ? 'flex' : 'none';
        });

        // Disable the hidden client-side IP field when in Server mode
        const ipInput = document.getElementById(channel + '_remote_ip');
        if (ipInput) ipInput.disabled = (mode === '1');

        // Dynamic label: Input/Output Remote Port  →  Input/Output Listen Port
        const portLabel = document.getElementById(channel + 'PortLabel');
        if (portLabel) {
            const prefix = (channel === 'input') ? 'Input' : 'Output';
            portLabel.textContent = (mode === '1')
                ? prefix + ' Listen Port:'
                : prefix + ' Remote Port:';
        }

        if (mode === '1') loadExistingIPs(channel);

        updatePortRelationHint();
    }

    // ---------------------------------------------------------------------------
    // Live port-relation hint
    //
    // Rules implemented:
    //   1. Input and Output are separate apps — a port can only be listened on
    //      by one process.
    //   2. Different remote devices  → different ports.
    //   3. Same remote device, both Servers → different ports (conflict).
    //   4. Same remote device, one Client + one Server → ports may be equal.
    //   5. Local loopback pairing (Input IP = 127.0.0.1, Output Server) → same port.
    // ---------------------------------------------------------------------------
    function updatePortRelationHint() {
        if (!hintEl || !inputPortEl || !outputPortEl) return;

        // Hide if the per-channel section is hidden or fields are disabled
        if (inputPortEl.disabled || outputPortEl.disabled) {
            hintEl.style.display = 'none';
            return;
        }

        const pi = parseInt(inputPortEl.value, 10);
        const po = parseInt(outputPortEl.value, 10);

        if (!Number.isFinite(pi) || !Number.isFinite(po)) {
            hintEl.style.display = 'none';
            return;
        }

        // '0' = Client, '1' = Server
        const inMode  = inputMode  ? inputMode.value  : '0';
        const outMode = outputMode ? outputMode.value : '0';

        const inIp  = inputIpEl  ? inputIpEl.value.trim()  : '';
        const outIp = outputIpEl ? outputIpEl.value.trim() : '';

        // "Same peer" is true when:
        //   - both sides dial an identical non-empty IP, OR
        //   - the Input side dials loopback (127.0.0.1) to reach the local Output, OR
        //   - the Output side dials loopback to reach the local Input.
        const samePeer =
            (inIp && outIp && inIp === outIp) ||
            (inMode  === '0' && inIp  === '127.0.0.1') ||
            (outMode === '0' && outIp === '127.0.0.1');

        let cls  = '';
        let html = '';

        if (pi === po) {
            if (inMode === '1' && outMode === '1') {
                // Rule 3: two listeners on one port — hard conflict
                cls  = 'alert alert-danger py-2 mb-0';
                html = '<i class="fas fa-exclamation-triangle"></i> '
                     + '<strong>Invalid:</strong> both sides are Servers and both want to listen '
                     + 'on port ' + pi + '. Two listeners cannot share one port. '
                     + 'Change one side to Client, or use a different port on one side.';
            } else if (samePeer) {
                // Rules 4 / 5: same peer, one listener → expected configuration
                cls  = 'alert alert-success py-2 mb-0';
                html = '<i class="fas fa-check-circle"></i> '
                     + '<strong>Same port (' + pi + '):</strong> correct — Input and Output '
                     + 'pair with the same remote device and only one side listens, so sharing '
                     + 'the port is valid.';
            } else {
                // Same port, different peers — allowed, but verify
                cls  = 'alert alert-info py-2 mb-0';
                html = '<i class="fas fa-info-circle"></i> '
                     + '<strong>Same port (' + pi + '):</strong> this is allowed only if both '
                     + 'channels connect to the same remote device and only one side is a Server. '
                     + 'If they connect to different devices, use different ports.';
            }
        } else {
            // Different ports
            if (samePeer && ((inMode === '0') !== (outMode === '0'))) {
                // Rule 4/5 mismatch: same peer, one listener, but the ports differ.
                cls  = 'alert alert-warning py-2 mb-0';
                html = '<i class="fas fa-exclamation-triangle"></i> '
                     + '<strong>Different ports (' + pi + ' vs ' + po + '):</strong> '
                     + 'Input and Output appear to pair with the same device. '
                     + 'If so, set both ports to the same value. '
                     + 'Use different ports only when pairing with different devices.';
            } else {
                // Rule 2 or 3: different peers, or both Servers → expected
                cls  = 'alert alert-secondary py-2 mb-0';
                html = '<i class="fas fa-info-circle"></i> '
                     + '<strong>Different ports (' + pi + ' vs ' + po + '):</strong> '
                     + 'this is the correct configuration when Input and Output pair with '
                     + 'different remote devices, or when both sides are Servers.';
            }
        }

        hintEl.className = cls;
        hintEl.innerHTML = html;
        hintEl.style.display = 'block';
    }

    // ---------------------------------------------------------------------------
    // IP list management
    // ---------------------------------------------------------------------------
    function loadExistingIPs(channel) {
        const container = document.getElementById(channel + 'IpListContainer');
        if (!container) return;

        const endpoint = (channel === 'input')
            ? 'get-existing-input-listen-ips.php'
            : 'get-existing-output-listen-ips.php';

        fetch(endpoint)
            .then(r => r.json())
            .then(data => {
                container.innerHTML = '';

                if (!data.length) {
                    container.innerHTML = '<div class="text-muted">No IP addresses added yet.</div>';
                    return;
                }

                data.sort((a, b) => {
                    const aw = a.ip_address === '0.0.0.0' ? 0 : 1;
                    const bw = b.ip_address === '0.0.0.0' ? 0 : 1;
                    return aw - bw || a.id - b.id;
                });

                data.forEach(ip => {
                    const isWildcard = (ip.ip_address === '0.0.0.0');
                    const div = document.createElement('div');
                    div.className = 'd-flex align-items-center mb-2 ip-row'
                                  + (isWildcard ? ' ip-wildcard' : '');
                    div.innerHTML = `
                        <span class="mr-2 p-1 ip-address">${escapeHtml(ip.ip_address)}</span>
                        ${isWildcard ? '<span class="badge badge-warning mr-2">Allow All</span>' : ''}
                        <button type="button" class="btn btn-sm btn-outline-danger"
                                onclick="removeIp('${channel}', ${ip.id}, this)">Remove</button>
                        <input type="hidden" name="${channel}_allowed_ips[]"
                               value="${escapeHtml(ip.ip_address)}">
                    `;
                    container.appendChild(div);
                });
            })
            .catch(err => console.error('Error loading IPs:', err));
    }

    function escapeHtml(str) {
        if (!str) return '';
        return str.replace(/[&<>]/g, m => ({'&':'&amp;','<':'&lt;','>':'&gt;'}[m]));
    }

    function addIp(channel) {
        const input = document.getElementById(channel + 'IpInput');
        const ip = input.value.trim();
        if (!ip) { alert('Please enter an IP address'); return; }
        const pattern = /^(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$/;
        if (!pattern.test(ip)) { alert('Please enter a valid IPv4 address'); return; }

        const endpoint = (channel === 'input')
            ? 'add-input-listen-ip.php'
            : 'add-output-listen-ip.php';

        const fd = new FormData();
        fd.append('ip', ip);
        fetch(endpoint, { method:'POST', body: fd })
            .then(r => r.json())
            .then(d => {
                if (d.success) { loadExistingIPs(channel); input.value = ''; }
                else alert('Error: ' + (d.message || 'Failed to add IP'));
            })
            .catch(() => alert('Network error.'));
    }

    function removeIp(channel, ipId, btn) {
        if (!confirm('Are you sure you want to remove this IP?')) return;
        const endpoint = (channel === 'input')
            ? 'delete-input-listen-ip.php'
            : 'delete-output-listen-ip.php';
        const fd = new FormData();
        fd.append('ip_id', ipId);
        fetch(endpoint, { method:'POST', body: fd })
            .then(r => r.json())
            .then(d => {
                if (d.success) {
                    btn.parentElement.remove();
                    const c = document.getElementById(channel + 'IpListContainer');
                    if (c && c.children.length === 0)
                        c.innerHTML = '<div class="text-muted">No IP addresses added yet.</div>';
                } else alert('Error: ' + (d.message || 'Failed to remove IP'));
            })
            .catch(() => alert('Network error.'));
    }

    // ---------------------------------------------------------------------------
    // Wire up events
    // ---------------------------------------------------------------------------
    topModeRadios.forEach(r => r.addEventListener('change', toggleTopMode));
    if (inputMode)  inputMode.addEventListener('change',  () => toggleChannel('input'));
    if (outputMode) outputMode.addEventListener('change', () => toggleChannel('output'));

    if (inputPortEl)  {
        inputPortEl.addEventListener('input',  updatePortRelationHint);
        inputPortEl.addEventListener('change', updatePortRelationHint);
    }
    if (outputPortEl) {
        outputPortEl.addEventListener('input',  updatePortRelationHint);
        outputPortEl.addEventListener('change', updatePortRelationHint);
    }
    if (inputIpEl)  {
        inputIpEl.addEventListener('input',  updatePortRelationHint);
        inputIpEl.addEventListener('change', updatePortRelationHint);
    }
    if (outputIpEl) {
        outputIpEl.addEventListener('input',  updatePortRelationHint);
        outputIpEl.addEventListener('change', updatePortRelationHint);
    }

    document.addEventListener('DOMContentLoaded', () => {
        toggleTopMode();
        toggleChannel('input');
        toggleChannel('output');
        updatePortRelationHint();
    });
</script>

<style>
    .error_message p   { background:#f8d7da;color:#721c24;padding:12px;border-radius:4px;border-left:4px solid #dc3545;margin-bottom:20px; }
    .success_message p { background:#d4edda;color:#155724;padding:12px;border-radius:4px;border-left:4px solid #28a745;margin-bottom:20px; }
    #inputIpListContainer .d-flex, #outputIpListContainer .d-flex {
        background:#f8f9fa;padding:6px 10px;border-radius:4px;border:1px solid #e9ecef;
    }
    #legacyModeHelp {
        margin-top:6px;padding:6px 10px;background:#f8f9fa;
        border-left:3px solid #6c757d;border-radius:4px;line-height:1.4;
    }
    .mr-2 { margin-right:8px; }
    .mb-2 { margin-bottom:8px; }

    .ip-row.ip-wildcard {
        background: #fff8e1 !important;
        border-color: #ffe08a !important;
    }
    .ip-row.ip-wildcard .ip-address {
        font-weight: 600;
        letter-spacing: 0.5px;
    }
    .badge.badge-warning {
        background-color: #ffc107;
        color: #4a3200;
        font-size: 0.7rem;
        padding: 0.35em 0.55em;
        border-radius: 0.25rem;
        white-space: nowrap;
    }

    /* ---- Accept IP List container: keep it tidy ---- */
    #inputIpListContainer,
    #outputIpListContainer {
        max-width: 420px;
        max-height: 260px;
        overflow-y: auto;
        padding: 4px;
        border: 1px solid #dee2e6;
        border-radius: 4px;
        background: #fff;
    }

    #inputIpListContainer .ip-row,
    #outputIpListContainer .ip-row {
        padding: 6px 10px;
        border-radius: 4px;
        border: 1px solid #e9ecef;
        background: #f8f9fa;
    }

    #inputIpListContainer .ip-row.ip-wildcard,
    #outputIpListContainer .ip-row.ip-wildcard {
        background: #fff8e1 !important;
        border-color: #ffe08a !important;
    }

    #inputIpListContainer .ip-address,
    #outputIpListContainer .ip-address {
        flex: 1;
        font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
        font-size: 0.9em;
    }

    /* ---- Port fields: compact so they don't look shared ---- */
    #input_remote_port,
    #output_remote_port {
        max-width: 220px;
    }

    /* Section headers */
    .card-header strong {
        font-size: 1.05rem;
    }

    /* Make the relation hint a little tighter */
    #portRelationHint {
        max-width: 720px;
        font-size: 0.9rem;
    }
    #portRelationHint.alert-danger,
    #portRelationHint.alert-success,
    #portRelationHint.alert-info,
    #portRelationHint.alert-warning,
    #portRelationHint.alert-secondary {
        border-left-width: 4px;
    }
</style>

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>