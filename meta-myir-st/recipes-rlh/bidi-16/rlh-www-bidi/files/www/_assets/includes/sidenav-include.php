<?php
// start session
session_start();
$current_user = $_SESSION['id']; // we need to know who the user is to see if they are blocked from specific menu items below
// Read firmware version from /var/version
$firmware_version = 'Unknown'; // default fallback
if (file_exists('/var/version')) {
    $version_content = file_get_contents('/var/version');
    if ($version_content !== false) {
        $full_version = trim($version_content);
        
        // Extract YYYYMMDDHHMM timestamp from the version string
        if (preg_match('/(\d{12})/', $full_version, $matches)) {
            $firmware_version = $matches[1]; // Get just the timestamp
        } else {
            // If no timestamp found, use the full version as fallback
            $firmware_version = $full_version;
        }
    }
}
?>

<?php
// get the page we're on
$page = $_SERVER['REQUEST_URI'];
$current_page = 0;

// Check for dynamic input config URL first
if (preg_match('/input-config\.php\?ch=(\d+)/', $page, $matches)) {
    $current_page = (int)$matches[1];
}
// Check for dynamic output/relay config URL
else if (preg_match('/relay-config\.php\?ch=(\d+)/', $page, $matches)) {
    $current_page = (int)$matches[1] + 12; // Outputs start after inputs (1-12 inputs, 13-24 outputs)
}
// Then check for individual input files (for backward compatibility)
else if ($page == '/input-1.php') {
    $current_page = 1;
}
else if ($page == '/input-2.php') {
    $current_page = 2;
}
else if ($page == '/input-3.php') {
    $current_page = 3;
}
else if ($page == '/input-4.php') {
    $current_page = 4;
}
else if ($page == '/input-5.php') {
    $current_page = 5;
}
else if ($page == '/input-6.php') {
    $current_page = 6;
}
else if ($page == '/input-7.php') {
    $current_page = 7;
}
else if ($page == '/input-8.php') {
    $current_page = 8;
}
else if ($page == '/input-9.php') {
    $current_page = 9;
}
else if ($page == '/input-10.php') {
    $current_page = 10;
}
else if ($page == '/input-11.php') {
    $current_page = 11;
}
else if ($page == '/input-12.php') {
    $current_page = 12;
}
// Output/Relay files (13-24) - individual files for backward compatibility
else if ($page == '/output-1.php' || $page == '/relay-1.php') {
    $current_page = 13;
}
else if ($page == '/output-2.php' || $page == '/relay-2.php') {
    $current_page = 14;
}
else if ($page == '/output-3.php' || $page == '/relay-3.php') {
    $current_page = 15;
}
else if ($page == '/output-4.php' || $page == '/relay-4.php') {
    $current_page = 16;
}
else if ($page == '/output-5.php' || $page == '/relay-5.php') {
    $current_page = 17;
}
else if ($page == '/output-6.php' || $page == '/relay-6.php') {
    $current_page = 18;
}
else if ($page == '/output-7.php' || $page == '/relay-7.php') {
    $current_page = 19;
}
else if ($page == '/output-8.php' || $page == '/relay-8.php') {
    $current_page = 20;
}
else if ($page == '/output-9.php' || $page == '/relay-9.php') {
    $current_page = 21;
}
else if ($page == '/output-10.php' || $page == '/relay-10.php') {
    $current_page = 22;
}
else if ($page == '/output-11.php' || $page == '/relay-11.php') {
    $current_page = 23;
}
else if ($page == '/output-12.php' || $page == '/relay-12.php') {
    $current_page = 24;
}
else if ($page == '/tunnel-system-pairing.php') {
    $current_page = 25;
}
else if ($page == '/network-eth0.php') {
    $current_page = 26;
}
else if ($page == '/network-eth1.php') {
    $current_page = 27;
}
else if ($page == '/network-details.php') {
    $current_page = 28;
}
else if ($page == '/network-hostname.php') {
    $current_page = 29;
}
else if ($page == '/web.php') {
    $current_page = 30;
}
else if ($page == '/access-control.php') {
    $current_page = 31;
}
else if ($page == '/user.php') {
    $current_page = 32;
}
else if ($page == '/radius.php') {
    $current_page = 33;
}
else if ($page == '/date-time.php') {
    $current_page = 34;
}
else if ($page == '/email-notifications.php') {
    $current_page = 35;
}
else if ($page == '/modbus-tcp.php') {
    $current_page = 36;
}
else if ($page == '/dnp.php') {
    $current_page = 37;
}
else if ($page == '/snmp-port.php') {
    $current_page = 38;
}
else if ($page == '/snmp-view-config.php') {
    $current_page = 39;
}
else if ($page == '/snmp-v2-config.php') {
    $current_page = 40;
}
else if ($page == '/snmp-v3-user-config.php') {
    $current_page = 41;
}
else if ($page == '/snmp-traps.php') {
    $current_page = 42;
}
else if ($page == '/snmp-traps-receiver.php') {
    $current_page = 43;
}
else if ($page == '/certificates.php') {
    $current_page = 44;
}
else if ($page == '/configuration.php') {
    $current_page = 45;
}
else if ($page == '/restart.php') {
    $current_page = 46;
}
else if ($page == '/upgrade-firmware.php') {
    $current_page = 47;
}
else if ($page == '/mqtt-broker.php') {
    $current_page = 48;
}
else if ($page == '/mqtt-pub-sub.php') {
    $current_page = 49;
}
else if ($page == '/dds-config.php') {
    $current_page = 50;
}
else if ($page == '/mqtt-pub.php') {
    $current_page = 51;
}
else if ($page == '/mqtt-sub.php') {
    $current_page = 52;
}
else if ($page == '/connection-alarm-config.php') {
    $current_page = 53;
}
else if ($page == '/web-console.php') {
    $current_page = 55;
}
?>

<div id="accordion" class="sidebar sidebar-dark bg-dark">
    <ul class="list-unstyled">
        <li><a href="overview.php"><i class="fa fa-fw fa-tachometer-alt"></i> Overview</a></li>
        
        <?php if ( $current_user == 1 ): // we only want this block to show for the admin ?>
        
        <!-- Configuration Section with Grouped Inputs, Outputs, Mapping, and Connection Alarm -->
        <li>
            <a href="#rlh_config" data-toggle="collapse">
                <i class="fa fa-fw fa-cog"></i> Configuration
            </a>
            <ul id="rlh_config" class="list-unstyled collapse show" data-parent="#accordion" style="padding-left: 10px;">
                
                <!-- Input Group 1: 1-6 -->
                <li>
                    <a href="#input_group_1" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Inputs 1-6
                    </a>
                    <ul id="input_group_1" class="list-unstyled collapse <?php echo ($current_page >= 1 && $current_page <= 6) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 1; $i <= 6; $i++): ?>
                        <li>
                            <a href="input-config.php?ch=<?= $i ?>">
                                Input <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Input Group 2: 7-12 -->
                <li>
                    <a href="#input_group_2" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Inputs 7-12
                    </a>
                    <ul id="input_group_2" class="list-unstyled collapse <?php echo ($current_page >= 7 && $current_page <= 12) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 7; $i <= 12; $i++): ?>
                        <li>
                            <a href="input-config.php?ch=<?= $i ?>">
                                Input <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Relay Group 1: 1-6 (Outputs 13-18 in page numbering) -->
                <li style="margin-top: 8px;">
                    <a href="#relay_group_1" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 1-6
                    </a>
                    <ul id="relay_group_1" class="list-unstyled collapse <?php echo ($current_page >= 13 && $current_page <= 18) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 1; $i <= 6; $i++): 
                            $relay_page = $i + 12; // Relay 1 = page 13, Relay 2 = page 14, etc.
                        ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $relay_page): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Relay Group 2: 7-12 (Outputs 19-24 in page numbering) -->
                <li>
                    <a href="#relay_group_2" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 7-12
                    </a>
                    <ul id="relay_group_2" class="list-unstyled collapse <?php echo ($current_page >= 19 && $current_page <= 24) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 7; $i <= 12; $i++): 
                            $relay_page = $i + 12; // Relay 7 = page 19, Relay 8 = page 20, etc.
                        ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $relay_page): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Separator line -->
                <li><hr style="margin: 8px 0; border-color: #444;"></li>
                
                <!-- Mapping Input(s) Section -->
                <li>
                    <a href="#mapping_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-link"></i> Mapping Input(s)
                    </a>
                    <ul id="mapping_config" class="list-unstyled collapse <?php echo (in_array($current_page, [25, 50, 52])) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <li>
                            <a href="tunnel-system-pairing.php">
                                <i class="fa fa-fw fa-network-wired"></i> TCP/TLS
                                <?php if ($current_page == 25): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <li>
                            <a href="mqtt-sub.php">
                                <i class="fa fa-fw fa-comment-dots"></i> MQTT
                                <?php if ($current_page == 52): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <li>
                            <a href="dds-config.php">
                                <i class="fa fa-fw fa-share-alt"></i> DDS
                                <?php if ($current_page == 50): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                    </ul>
                </li>
                
                <!-- Connection Alarm - Same level as Mapping Input(s) -->
                <li>
                    <a href="connection-alarm-config.php">
                        <i class="fa fa-fw fa-bell"></i> Connection Alarm
                        <?php if ($current_page == 53): ?>
                            <i class="fa fa-fw fa-check"></i>
                        <?php endif; ?>
                    </a>
                </li>
            </ul>
        </li>
        
        <li><a href="event-log.php"><i class="fa fa-fw fa-file-alt"></i> Event Log</a></li>

        <li>
            <a href="#rlh_admin" data-toggle="collapse">
                <i class="fa fa-fw fa-users-cog"></i> Admin
            </a>
            <ul id="rlh_admin" class="list-unstyled collapse
                                      <?php
                                            // Keep Admin open for all pages > 24 (Configuration pages) and page 50 (DDS)
                                            if ($current_page > 24 && $current_page != 25 && $current_page != 50 && $current_page != 52 && $current_page != 53) {
                                                echo 'show';
                                            }
                                       ?>
                                      " data-parent="#accordion">
                
                <li>
                    <a href="#network_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-network-wired"></i> Network
                    </a>
                    <ul id="network_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [26, 27, 28, 29])) {
                                echo 'show'; // Keep Network sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                    
                        <li><a href="network-details.php">&nbsp;&nbsp;&nbsp;- Details 
                            <?php
                                if ($current_page == 28) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-hostname.php">&nbsp;&nbsp;&nbsp;- Hostname 
                            <?php
                                if ($current_page == 29) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-eth0.php">&nbsp;&nbsp;&nbsp;- Fiber Port
                            <?php
                                if ($current_page == 26) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-eth1.php">&nbsp;&nbsp;&nbsp;- Copper Port 
                            <?php
                                if ($current_page == 27) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                    </ul>
                </li>

                <li>
                    <a href="#web_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-globe"></i> Web
                    </a>
                    <ul id="web_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [30, 31, 32, 33])) {
                                echo 'show'; // keep Web sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="web.php">&nbsp;&nbsp;&nbsp;- HTTP/HTTPS
                            <?php
                                if ($current_page == 30) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="access-control.php">&nbsp;&nbsp;&nbsp;- Access Method
                            <?php
                                if ($current_page == 31) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        <li><a href="user.php">&nbsp;&nbsp;&nbsp;- Local User
                            <?php
                                if ($current_page == 32) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                        
                        <li><a href="radius.php">&nbsp;&nbsp;&nbsp;- Radius Centralized
                            <?php
                                if ($current_page == 33) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                    </ul>
                </li>
                
                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i> Date &amp; Time
                    <?php
                        if ($current_page == 34) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i> Email Notifications
                    <?php
                        if ($current_page == 35) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i> Modbus TCP
                    <?php
                        if ($current_page == 36) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i> DNP TCP
                    <?php
                        if ($current_page == 37) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <!-- MQTT Collapsible Section Start -->
                <li>
                    <a href="#mqtt_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-project-diagram"></i> MQTT
                    </a>
                    <ul id="mqtt_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [48, 51])) {
                                echo 'show'; // keep MQTT sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="mqtt-broker.php"> &nbsp;&nbsp;&nbsp;- Broker
                            <?php
                                if ($current_page == 48) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="mqtt-pub.php"> &nbsp;&nbsp;&nbsp;- Publisher
                            <?php
                                if ($current_page == 51) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    </ul>
                </li>
                
                <li>
                    <a href="#snmp_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-bug"></i> SNMP
                    </a>
                    <ul id="snmp_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [38, 39, 40, 41, 42, 43])) {
                                echo 'show'; // Keep SNMP sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="snmp-port.php">&nbsp;&nbsp;&nbsp;- SNMP Enable
                            <?php
                                if ($current_page == 38) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-view-config.php">&nbsp;&nbsp;&nbsp;- SNMP View Config
                            <?php
                                if ($current_page == 39) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v2-config.php">&nbsp;&nbsp;&nbsp;- SNMPv1/v2c Config
                            <?php
                                if ($current_page == 40) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v3-user-config.php">&nbsp;&nbsp;&nbsp;- SNMPv3 User Config
                            <?php
                                if ($current_page == 41) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-traps.php">&nbsp;&nbsp;&nbsp;- Trap Notifications
                            <?php
                                if ($current_page == 42) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        
                        <li><a href="snmp-traps-receiver.php">&nbsp;&nbsp;&nbsp;- Traps Receiver
                            <?php
                                if ($current_page == 43) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                    </ul>
                </li>

                <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i> Certificates
                    <?php
                        if ($current_page == 44) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li>
                    <a href="#maintenance_menu" data-toggle="collapse">
                        <i class="fa fa-fw fa-wrench"></i> Maintenance
                    </a>
                    <ul id="maintenance_menu" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [45, 46, 47])) {
                                echo 'show'; // Keep Maintenance sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="configuration.php">&nbsp;&nbsp;&nbsp;- Configuration
                            <?php
                                if ($current_page == 45) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="restart.php">&nbsp;&nbsp;&nbsp;- Restart Device
                            <?php
                                if ($current_page == 46) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        
                         <li><a href="upgrade-firmware.php">&nbsp;&nbsp;&nbsp;- Upgrade Firmware
                            <?php
                                if ($current_page == 47) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                    </ul>
                    
                    <li><a href="web-console.php"><i class="fa fa-fw fa-terminal"></i> Linux Console
                           <?php
                               if ($current_page == 55) {
                                   echo ' <i class="fa fa-fw fa-check"></i>';}
                           ?>
                        </a>
                    </li>
                </li>

            </ul>
        </li>
        
        <?php endif; ?>
        
        <li class="text_in_sidenav copyright">&copy; <?php echo date('Y'); ?> RLH Industries, Inc.</li>
        <li class="text_in_sidenav grouped extra_indent">Version: <?php echo htmlspecialchars($firmware_version); ?></li>
        
    </ul>
</div>

<style>
/* Additional styling for better hierarchy */
.sidebar ul ul {
    padding-left: 10px;
}

.sidebar ul ul ul {
    padding-left: 20px;
}

.sidebar .fa-layer-group {
    color: #6c757d;
    font-size: 0.9em;
}

.sidebar a[data-toggle="collapse"] .fa-layer-group {
    transition: transform 0.2s;
}

.sidebar a[data-toggle="collapse"]:hover .fa-layer-group {
    transform: scale(1.1);
}

/* Indentation for config groups */
#rlh_config > li > ul {
    border-left: 1px dashed #444;
    margin-left: 5px;
}

/* Separator line styling */
#rlh_config hr {
    margin: 8px 0;
    border-color: #444;
}
</style>