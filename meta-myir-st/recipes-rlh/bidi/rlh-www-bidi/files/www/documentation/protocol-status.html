<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Protocol Status — Smart BIDI IO</title>

    <!-- Main Styles -->
    <link rel="stylesheet" href="assets/css/style.css">

    <!-- Professional spacing and clean design -->
    <style>
        .doc-content-wrapper {
            max-width: 1100px;
            margin: 0 auto;
            padding: 2rem 2.5rem;
        }
        .doc-content-wrapper p {
            margin-bottom: 1.5rem;
            line-height: 1.8;
            color: #2c3a4a;
        }
        .doc-content-wrapper .section-block {
            margin-bottom: 2.5rem;
        }
        .doc-content-wrapper h3 {
            font-size: 1.2rem;
            font-weight: 600;
            color: #1e2a36;
            margin: 0 0 0.8rem 0;
        }
        .doc-content-wrapper h4 {
            font-size: 1.05rem;
            font-weight: 600;
            color: #1e2a36;
            margin: 1.8rem 0 0.6rem 0;
        }
        .doc-content-wrapper ul,
        .doc-content-wrapper ol {
            margin-bottom: 1.5rem;
            padding-left: 1.8rem;
            color: #2c3a4a;
        }
        .doc-content-wrapper ul li,
        .doc-content-wrapper ol li {
            margin-bottom: 0.3rem;
            line-height: 1.7;
        }
        .doc-content-wrapper .chapter-header {
            display: flex;
            align-items: center;
            gap: 14px;
            margin-bottom: 1.8rem;
        }
        .doc-content-wrapper .chapter-number-badge {
            background: #2c3a4a;
            color: white;
            padding: 4px 16px;
            border-radius: 30px;
            font-size: 0.75rem;
            font-weight: 600;
            letter-spacing: 0.5px;
            text-transform: uppercase;
        }
        .doc-content-wrapper .chapter-header h2 {
            margin: 0;
            font-size: 1.6rem;
            font-weight: 500;
            color: #1e2a36;
        }
        .doc-content-wrapper .chapter > p:first-of-type {
            font-size: 1.05rem;
            margin-bottom: 2rem;
        }
        .doc-content-wrapper .info-box {
            background: #f0f7ff;
            border-left: 4px solid #2a5a7a;
            padding: 1rem 1.5rem;
            margin: 1.5rem 0;
            border-radius: 4px;
        }
        .doc-content-wrapper .info-box h4 {
            margin-top: 0;
            margin-bottom: 0.4rem;
            color: #1a3a5a;
        }
        .doc-content-wrapper .info-box ul {
            margin-bottom: 0;
        }
        .doc-content-wrapper .warn-box {
            background: #fff8e6;
            border-left: 4px solid #e6a700;
            padding: 1rem 1.5rem;
            margin: 1.5rem 0;
            border-radius: 4px;
        }
        .doc-content-wrapper .warn-box h4 {
            margin-top: 0;
            margin-bottom: 0.4rem;
            color: #8a6d00;
        }
        .doc-content-wrapper .warn-box ul {
            margin-bottom: 0;
        }
        .doc-content-wrapper .config-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 0.92rem;
            margin: 0.5rem 0 1.5rem 0;
        }
        .doc-content-wrapper .config-table thead th {
            background: #2c3e50;
            color: white;
            font-weight: 600;
            padding: 10px 14px;
            text-align: left;
            font-size: 0.8rem;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        .doc-content-wrapper .config-table tbody td {
            padding: 8px 14px;
            border-bottom: 1px solid #e9ecef;
            color: #495057;
        }
        .doc-content-wrapper .config-table tbody tr:nth-child(even) {
            background-color: #f8f9fa;
        }
        .doc-content-wrapper .config-table tbody tr:hover {
            background-color: #e3f2fd;
        }
        .doc-content-wrapper .quick-nav {
            background: #f8fafc;
            border: 1px solid #dce0e6;
            border-radius: 8px;
            padding: 1.2rem 2rem;
            margin-top: 2rem;
        }
        .doc-content-wrapper .quick-nav h4 {
            margin-top: 0;
            margin-bottom: 0.4rem;
        }
        .doc-content-wrapper .quick-nav a {
            color: #2a5a7a;
            text-decoration: none;
            font-weight: 500;
        }
        .doc-content-wrapper .quick-nav a:hover {
            text-decoration: underline;
        }
        .step-list {
            padding-left: 1.8rem;
            margin-bottom: 1.5rem;
        }
        .step-list li {
            margin-bottom: 0.3rem;
            line-height: 1.7;
        }
        .status-indicator {
            display: inline-block;
            padding: 2px 12px;
            border-radius: 20px;
            font-size: 0.8rem;
            font-weight: 600;
        }
        .status-indicator.connected {
            background: #d4edda;
            color: #155724;
        }
        .status-indicator.inactive {
            background: #e9ecef;
            color: #6c757d;
        }
        .status-indicator.disconnected {
            background: #f8d7da;
            color: #721c24;
        }
        .status-indicator.stale {
            background: #fff3cd;
            color: #856404;
        }
        .status-indicator.online {
            background: #d4edda;
            color: #155724;
        }
        .badge {
            display: inline-block;
            padding: 2px 10px;
            border-radius: 12px;
            font-size: 0.75rem;
            font-weight: 600;
        }
        .badge-online {
            background: #d4edda;
            color: #155724;
        }
        .badge-stale {
            background: #fff3cd;
            color: #856404;
        }
        .badge-offline {
            background: #f8d7da;
            color: #721c24;
        }
        .badge-server {
            background: #cce5ff;
            color: #004085;
        }
        .badge-client {
            background: #e8d4ff;
            color: #5a2a8a;
        }
        .badge-tcp {
            background: #d1ecf1;
            color: #0c5460;
        }
        .badge-tls {
            background: #d4d4ff;
            color: #3a3a8a;
        }
        .led {
            display: inline-block;
            width: 10px;
            height: 10px;
            border-radius: 50%;
            margin-right: 6px;
        }
        .led-online {
            background: #28a745;
        }
        .led-stale {
            background: #ffc107;
        }
        .led-offline {
            background: #dc3545;
        }
        .input-dot {
            display: inline-block;
            width: 16px;
            height: 16px;
            border-radius: 50%;
            margin: 0 2px;
        }
        .input-dot.active {
            background: #28a745;
        }
        .input-dot.inactive {
            background: #dc3545;
            opacity: 0.5;
        }
        .input-label {
            font-family: monospace;
            font-size: 0.7rem;
            text-align: center;
        }
        .input-group {
            display: inline-flex;
            flex-direction: column;
            align-items: center;
            margin: 2px 4px;
        }
    </style>
</head>
<body>

    <!-- ============================================================
    MAIN CONTENT (No header/sidebar/footer - loaded via PHP)
    ============================================================ -->
    <div class="doc-content-wrapper">

        <!-- ============================================================
        PROTOCOL STATUS
        ============================================================ -->
        <section class="chapter" id="chapter-protocol-status">
            <div class="chapter-header">
                <span class="chapter-number-badge">Chapter 24</span>
                <h2>Protocol Status Monitor</h2>
            </div>

            <p>
                The <strong>Protocol Status</strong> page provides a real-time overview of all active
                communication links between this BIDI device and connected INPUT devices, OUTPUT devices, 
                or other protocol publishers. This monitor helps administrators quickly assess the health of
                all active connections and identify any communication issues.
            </p>

            <!-- ============================================================
            OVERVIEW
            ============================================================ -->
            <div class="section-block">
                <h2>Overview</h2>
                <p>
                    The Protocol Status monitor displays connection information for four protocol types:
                </p>
                <ul>
                    <li><strong>MQTT Publishers</strong> — Shows all MQTT publishers that are sending messages
                        in the GPIO Control format (with <code>from</code>, <code>status</code>, and <code>mask</code>).
                        These are typically RLH Smart Input devices or other compatible devices.</li>
                    <li><strong>DDS Publishers</strong> — Shows all DDS publishers that are connected to the
                        DDS domain and publishing data (includes channel bitmask details).</li>
                    <li><strong>DDS Subscribers</strong> — Shows the status of DDS subscribers listening for
                        incoming data on the domain.</li>
                    <li><strong>TCP/TLS Tunnel Connections</strong> — Shows active TCP/TLS tunnel connections, 
                        split into <strong>INPUT Endpoints</strong> and <strong>OUTPUT Endpoints</strong>.</li>
                    <li><strong>OPC UA Clients</strong> — Shows the clients currently connected to the on-board
                        OPC UA Server.</li>
                </ul>
                <p>
                    Each section provides a table with detailed information about each connection, including
                    status, channel configuration, and active input indicators.
                </p>
            </div>

            <!-- ============================================================
            MQTT PUBLISHERS
            ============================================================ -->
            <div class="section-block">
                <h2>MQTT Publishers</h2>
                <p>
                    This section displays all MQTT publishers that are currently sending messages in the
                    <strong>GPIO Control format</strong> (containing <code>from</code>, <code>status</code>,
                    and <code>mask</code> fields). These publishers are typically RLH Smart Input devices
                    or any external device that emits the same message format.
                </p>
                <p>
                    <strong>Note:</strong> MQTT messages in other formats (e.g., general JSON data) are
                    saved for the Conditional Logic Engine but are <strong>not</strong> tracked as
                    publishers in this table. Only messages with the GPIO Control format are monitored
                    for connection status.
                </p>

                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 15%;">Column</th>
                            <th style="width: 85%;">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td><strong>Publisher Name</strong></td>
                            <td>The IP address or identifier from the <code>from</code> field of the message.</td>
                        </tr>
                        <tr>
                            <td><strong>Status</strong></td>
                            <td>
                                <span class="badge badge-online">Online</span> — Publisher is actively sending messages<br>
                                <span class="badge badge-stale">Stale</span> — No messages received for 30+ seconds
                            </td>
                        </tr>
                        <tr>
                            <td><strong>Topic</strong></td>
                            <td>The MQTT topic the publisher is sending messages to.</td>
                        </tr>
                        <tr>
                            <td><strong>Channels</strong></td>
                            <td>Number of input channels this publisher is reporting. A progress bar shows the percentage of active (ON) channels.</td>
                        </tr>
                        <tr>
                            <td><strong>Active Inputs</strong></td>
                            <td>Visual representation of each input channel's current state: <span class="input-dot active"></span> for active (ON / 1) and <span class="input-dot inactive"></span> for inactive (OFF / 0). Channel numbers are shown below each dot.</td>
                        </tr>
                        <tr>
                            <td><strong>Last Seen</strong></td>
                            <td>Date and time when the last message was received from this publisher.</td>
                        </tr>
                        <tr>
                            <td><strong>First Seen</strong></td>
                            <td>Date and time when the publisher was first discovered.</td>
                        </tr>
                    </tbody>
                </table>
            </div>

            <!-- ============================================================
            DDS PUBLISHERS & SUBSCRIBERS
            ============================================================ -->
            <div class="section-block">
                <h2>DDS Publishers &amp; Subscribers</h2>
                <p>
                    The DDS (Data Distribution Service) section is split into two tables:
                </p>

                <h4>1. DDS Publishers</h4>
                <p>
                    Displays all DDS publishers that are connected to the DDS domain and publishing data. 
                    Like MQTT, the table includes detailed bitmask information to show active inputs.
                </p>

                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 15%;">Column</th>
                            <th style="width: 85%;">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td><strong>Publisher Name</strong></td>
                            <td>The unique identifier of the DDS publisher.</td>
                        </tr>
                        <tr>
                            <td><strong>Status</strong></td>
                            <td>
                                <span class="badge badge-online">Online</span> — Publisher is actively publishing data<br>
                                <span class="badge badge-stale">Stale</span> — No data received for 30+ seconds
                            </td>
                        </tr>
                        <tr>
                            <td><strong>Domain</strong></td>
                            <td>The DDS domain ID this publisher belongs to.</td>
                        </tr>
                        <tr>
                            <td><strong>Topic</strong></td>
                            <td>The DDS topic the publisher is publishing to.</td>
                        </tr>
                        <tr>
                            <td><strong>Channels &amp; Active Inputs</strong></td>
                            <td>Similar to MQTT, displays the channel count, a progress bar, and the green/red dot visualization for the active inputs.</td>
                        </tr>
                    </tbody>
                </table>

                <h4>2. DDS Subscribers</h4>
                <p>
                    Displays the status of the DDS Subscribers running on this BIDI device (e.g., listening to external INPUT devices).
                </p>
                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 20%;">Column</th>
                            <th style="width: 80%;">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td><strong>Subscriber Name</strong></td>
                            <td>The identifier of the subscriber.</td>
                        </tr>
                        <tr>
                            <td><strong>Status</strong></td>
                            <td><span class="badge badge-online">Online</span> or <span class="badge badge-stale">Stale</span></td>
                        </tr>
                        <tr>
                            <td><strong>Domain ID &amp; Topic</strong></td>
                            <td>The DDS domain and topic being monitored.</td>
                        </tr>
                        <tr>
                            <td><strong>Last/First Seen</strong></td>
                            <td>Timestamps for the most recent and initial connections.</td>
                        </tr>
                    </tbody>
                </table>
            </div>

            <!-- ============================================================
            TCP/TLS TUNNEL CONNECTIONS
            ============================================================ -->
            <div class="section-block">
                <h2>TCP/TLS Tunnel Connections</h2>
                <p>
                    This section displays all active TCP/TLS tunnel connections. Because this is a BIDI device, 
                    the table is explicitly split into <strong>INPUT Endpoints</strong> (where the BIDI device is receiving data) 
                    and <strong>OUTPUT Endpoints</strong> (where the BIDI device is controlling outputs based on the tunnel).
                </p>

                <div class="info-box">
                    <h4>INPUT vs. OUTPUT Endpoints</h4>
                    <ul>
                        <li><strong>INPUT Endpoints:</strong> Shows remote devices sending data to this BIDI device. These rows <strong>do not</strong> show the "Active Channels" column, because they are the source of the data.</li>
                        <li><strong>OUTPUT Endpoints:</strong> Shows connections driving the BIDI device's relays. These rows <strong>do</strong> include the "Active Channels" column, showing the exact bitmask states mapping to the 4 outputs.</li>
                    </ul>
                </div>

                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 15%;">Column</th>
                            <th style="width: 85%;">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td><strong>IP Address</strong></td>
                            <td>The IP address of the remote device connected via the tunnel.</td>
                        </tr>
                        <tr>
                            <td><strong>Port</strong></td>
                            <td>The port number used for the tunnel connection.</td>
                        </tr>
                        <tr>
                            <td><strong>Role</strong></td>
                            <td>
                                <span class="badge badge-server">Server</span> — The BIDI device is listening for connections.<br>
                                <span class="badge badge-client">Client</span> — The BIDI device initiated the connection.
                            </td>
                        </tr>
                        <tr>
                            <td><strong>Type</strong></td>
                            <td>
                                <span class="badge badge-tcp">TCP</span> — Unencrypted connection<br>
                                <span class="badge badge-tls">TLS</span> — Encrypted connection (secure)
                            </td>
                        </tr>
                        <tr>
                            <td><strong>Active Channels</strong></td>
                            <td><em>(Only for OUTPUT endpoints)</em> Shows the mapped channels and their current ON/OFF state using the green/red dot visualization.</td>
                        </tr>
                        <tr>
                            <td><strong>Last/First Seen</strong></td>
                            <td>Timestamps for the most recent and initial connections.</td>
                        </tr>
                    </tbody>
                </table>
            </div>

            <!-- ============================================================
            OPC UA CLIENTS
            ============================================================ -->
            <div class="section-block">
                <h2>OPC UA Clients</h2>
                <p>
                    This section lists the OPC UA client applications that are connected to the on-board 
                    OPC UA Server. This is useful for monitoring SCADA systems, HMIs, or other external tools 
                    reading the device's data.
                </p>

                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 20%;">Column</th>
                            <th style="width: 80%;">Description</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td><strong>Application</strong></td>
                            <td>The name of the client application (e.g., "UaExpert", "MyHMI") extracted from the session.</td>
                        </tr>
                        <tr>
                            <td><strong>Status</strong></td>
                            <td>
                                <span class="badge badge-online">Online</span> — Client is actively connected.<br>
                                <span class="badge badge-offline">Offline</span> — Client disconnected gracefully or timed out.
                            </td>
                        </tr>
                        <tr>
                            <td><strong>First/Last Seen</strong></td>
                            <td>Timestamps for when the client first connected and its last known activity.</td>
                        </tr>
                    </tbody>
                </table>
            </div>

            <!-- ============================================================
            ACTIVE INPUTS VISUALIZATION
            ============================================================ -->
            <div class="section-block">
                <h2>Understanding the Active Inputs Display</h2>
                <p>
                    For MQTT, DDS, and TCP/TLS OUTPUT connections, the <strong>Active Inputs</strong> column provides a
                    visual indication of the current state of all mapped channels. This is derived from the <code>status</code> bitmask sent by
                    the remote device.
                </p>
                <p>
                    The display consists of a series of dots, each representing one mapped channel:
                </p>
                <ul>
                    <li><span class="input-dot active"></span> <strong>Green dot</strong> — The input/channel is active (ON / 1).</li>
                    <li><span class="input-dot inactive"></span> <strong>Red (dim) dot</strong> — The input/channel is inactive (OFF / 0).</li>
                </ul>
                <p>
                    Below each dot, the channel number is displayed (e.g., 01, 02, …). The <strong>Channels</strong> column also shows a progress bar indicating the
                    percentage of active channels relative to the total mapped channels.
                </p>
            </div>

            <!-- ============================================================
            AUTO-REFRESH FEATURE
            ============================================================ -->
            <div class="section-block">
                <h2>Auto-Refresh Feature</h2>
                <p>
                    The Protocol Status page includes an auto‑refresh feature to keep the data up‑to‑date:
                </p>
                <ul>
                    <li><strong>Auto-Refresh Toggle:</strong> Enabled by default, refreshes the page every 5 seconds.</li>
                    <li><strong>Manual Refresh:</strong> Click the <strong>Refresh</strong> button to manually update the data.</li>
                    <li><strong>Real-time Updates:</strong> Status indicators and bitmasks change dynamically as connections come and go.</li>
                </ul>
            </div>

            <!-- ============================================================
            TROUBLESHOOTING
            ============================================================ -->
            <div class="section-block">
                <h2>Troubleshooting</h2>

                <table class="config-table">
                    <thead>
                        <tr>
                            <th style="width: 25%;">Issue</th>
                            <th style="width: 35%;">Possible Cause</th>
                            <th style="width: 40%;">Solution</th>
                        </tr>
                    </thead>
                    <tbody>
                        <tr>
                            <td>No MQTT publishers shown</td>
                            <td>No publishers are sending messages in the GPIO Control format</td>
                            <td>Check that input devices are configured to publish correctly and that the MQTT subscriber is connected to the broker.</td>
                        </tr>
                        <tr>
                            <td>MQTT publisher shows "Stale"</td>
                            <td>No message received for 30+ seconds</td>
                            <td>Check the publisher's network connectivity and ensure it is still sending messages.</td>
                        </tr>
                        <tr>
                            <td>No DDS publishers/subscribers</td>
                            <td>DDS not enabled or no devices on the domain</td>
                            <td>Ensure DDS is enabled and that external devices are publishing to the same domain.</td>
                        </tr>
                        <tr>
                            <td>No TCP/TLS tunnels shown</td>
                            <td>Tunnel not enabled or no remote connections</td>
                            <td>Enable TCP/TLS Tunnel and ensure remote devices are connecting correctly.</td>
                        </tr>
                        <tr>
                            <td>Active inputs not updating</td>
                            <td>Data not being received from the remote device</td>
                            <td>Check the remote device's configuration and network connectivity.</td>
                        </tr>
                    </tbody>
                </table>
            </div>

            <!-- ============================================================
            QUICK REFERENCE
            ============================================================ -->
            <div class="section-block">
                <h2>Quick Reference</h2>

                <div style="background: #f8f9fa; border-radius: 8px; padding: 20px; margin-top: 12px;">
                    <h4 style="font-size: 1rem; color: #1a2a3a; margin-bottom: 8px;">Navigation</h4>
                    <ul>
                        <li><strong>Path:</strong> <code>Configuration</code> → <code>Protocol Status</code></li>
                    </ul>

                    <h4 style="font-size: 1rem; color: #1a2a3a; margin-bottom: 8px;">Protocol Summary</h4>
                    <table class="config-table" style="margin: 0 0 12px 0;">
                        <tbody>
                            <tr><td style="width: 25%;"><strong>MQTT Publishers</strong></td><td>Shows publishers sending GPIO Control format messages</td></tr>
                            <tr><td><strong>DDS Publishers</strong></td><td>Shows active DDS publishers with bitmask details</td></tr>
                            <tr><td><strong>DDS Subscribers</strong></td><td>Shows active DDS subscribers</td></tr>
                            <tr><td><strong>TCP/TLS Tunnels</strong></td><td>Shows Input and Output endpoint connections</td></tr>
                            <tr><td><strong>OPC UA Clients</strong></td><td>Shows SCADA/HMI clients connected to the server</td></tr>
                        </tbody>
                    </table>

                    <h4 style="font-size: 1rem; color: #1a2a3a; margin-bottom: 8px;">Status Indicators</h4>
                    <table class="config-table" style="margin: 0;">
                        <tbody>
                            <tr><td style="width: 30%;"><span class="badge badge-online">Online</span></td><td>Protocol is active and communicating</td></tr>
                            <tr><td><span class="badge badge-stale">Stale</span></td><td>No data received for 30+ seconds</td></tr>
                            <tr><td><span class="input-dot active"></span> Green dot</td><td>Channel is active (ON / 1)</td></tr>
                            <tr><td><span class="input-dot inactive"></span> Red (dim) dot</td><td>Channel is inactive (OFF / 0)</td></tr>
                        </tbody>
                    </table>
                </div>
            </div>

            <!-- ============================================================
            RELATED TOPICS
            ============================================================ -->
            <div class="quick-nav">
                <h4>Related Topics</h4>
                <a href="manual.php?page=connection-alarm.html">Connection Alarm</a>
                &nbsp;&nbsp;|&nbsp;&nbsp;
                <a href="manual.php?page=mqtt-sub.html">MQTT Subscriber</a>
                &nbsp;&nbsp;|&nbsp;&nbsp;
                <a href="manual.php?page=dds-sub.html">DDS Subscriber</a>
                &nbsp;&nbsp;|&nbsp;&nbsp;
                <a href="manual.php?page=tunnel.html">TCP/TLS Tunnel</a>
                &nbsp;&nbsp;|&nbsp;&nbsp;
                <a href="manual.php?page=opcua-client.html">OPC UA Client</a>
            </div>

        </section>

    </div>

</body>
</html>