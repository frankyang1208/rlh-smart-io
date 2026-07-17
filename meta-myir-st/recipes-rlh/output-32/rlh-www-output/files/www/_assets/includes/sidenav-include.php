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

// Check for dynamic relay config URL first
if (preg_match('/relay-config\.php\?ch=(\d+)/', $page, $matches)) {
    $current_page = (int)$matches[1];
}
// Then check for individual output files (for backward compatibility)
else if ($page == '/output-1.php') {
    $current_page = 1;
}
else if ($page == '/output-2.php') {
    $current_page = 2;
}
else if ($page == '/output-3.php') {
    $current_page = 3;
}
else if ($page == '/output-4.php') {
    $current_page = 4;
}
else if ($page == '/output-5.php') {
    $current_page = 5;
}
else if ($page == '/output-6.php') {
    $current_page = 6;
}
else if ($page == '/output-7.php') {
    $current_page = 7;
}
else if ($page == '/output-8.php') {
    $current_page = 8;
}
else if ($page == '/output-9.php') {
    $current_page = 9;
}
else if ($page == '/output-10.php') {
    $current_page = 10;
}
else if ($page == '/output-11.php') {
    $current_page = 11;
}
else if ($page == '/output-12.php') {
    $current_page = 12;
}
else if ($page == '/output-13.php') {
    $current_page = 13;
}
else if ($page == '/output-14.php') {
    $current_page = 14;
}
else if ($page == '/output-15.php') {
    $current_page = 15;
}
else if ($page == '/output-16.php') {
    $current_page = 16;
}
else if ($page == '/output-17.php') {
    $current_page = 17;
}
else if ($page == '/output-18.php') {
    $current_page = 18;
}
else if ($page == '/output-19.php') {
    $current_page = 19;
}
else if ($page == '/output-20.php') {
    $current_page = 20;
}
else if ($page == '/output-21.php') {
    $current_page = 21;
}
else if ($page == '/output-22.php') {
    $current_page = 22;
}
else if ($page == '/output-23.php') {
    $current_page = 23;
}
else if ($page == '/output-24.php') {
    $current_page = 24;
}
else if ($page == '/output-25.php') {
    $current_page = 25;
}
else if ($page == '/output-26.php') {
    $current_page = 26;
}
else if ($page == '/output-27.php') {
    $current_page = 27;
}
else if ($page == '/output-28.php') {
    $current_page = 28;
}
else if ($page == '/output-29.php') {
    $current_page = 29;
}
else if ($page == '/output-30.php') {
    $current_page = 30;
}
else if ($page == '/output-31.php') {
    $current_page = 31;
}
else if ($page == '/output-32.php') {
    $current_page = 32;
}
else if ($page == '/system-pairing.php') {
    $current_page = 33;
}
else if ($page == '/network-eth0.php') {
    $current_page = 34;
}
else if ($page == '/network-eth1.php') {
    $current_page = 35;
}
else if ($page == '/network-details.php') {
    $current_page = 36;
}
else if ($page == '/network-hostname.php') {
    $current_page = 37;
}
else if ($page == '/web.php') {
    $current_page = 38;
}
else if ($page == '/access-control.php') {
    $current_page = 39;
}
else if ($page == '/user.php') {
    $current_page = 40;
}
else if ($page == '/radius.php') {
    $current_page = 41;
}
else if ($page == '/date-time.php') {
    $current_page = 42;
}
else if ($page == '/email-notifications.php') {
    $current_page = 43;
}
else if ($page == '/mqtt-broker.php') {
    $current_page = 44;
}
else if ($page == '/mqtt-sub.php') {
    $current_page = 45;
}
else if ($page == '/modbus-tcp.php') {
    $current_page = 46;
}
else if ($page == '/dnp.php') {
    $current_page = 47;
}
else if ($page == '/snmp-port.php') {
    $current_page = 48;
}
else if ($page == '/snmp-view-config.php') {
    $current_page = 49;
}
else if ($page == '/snmp-v2-config.php') {
    $current_page = 50;
}
else if ($page == '/snmp-v3-user-config.php') {
    $current_page = 51;
}
else if ($page == '/snmp-traps.php') {
    $current_page = 52;
}
else if ($page == '/snmp-traps-receiver.php') {
    $current_page = 53;
}
else if ($page == '/certificates.php') {
    $current_page = 54;
}
else if ($page == '/configuration.php') {
    $current_page = 55;
}
else if ($page == '/restart.php') {
    $current_page = 56;
}
else if ($page == '/upgrade-firmware.php') {
    $current_page = 57;
}
?>

<div id="accordion" class="sidebar sidebar-dark bg-dark">
    <ul class="list-unstyled">
        <li><a href="overview.php"><i class="fa fa-fw fa-tachometer-alt"></i> Overview</a></li>
        
        <?php if ( $current_user == 1 ): // we only want this block to show for the admin ?>
        
        <!-- Configuration Section with Grouped Relays -->
        <li>
            <a href="#rlh_config" data-toggle="collapse">
                <i class="fa fa-fw fa-cog"></i> Configuration
            </a>
            <ul id="rlh_config" class="list-unstyled collapse show" data-parent="#accordion" style="padding-left: 10px;">
                
                <!-- Relay Group 1: 1-8 -->
                <li>
                    <a href="#relay_group_1" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 1-8
                    </a>
                    <ul id="relay_group_1" class="list-unstyled collapse <?php echo ($current_page >= 1 && $current_page <= 8) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 1; $i <= 8; $i++): ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Relay Group 2: 9-16 -->
                <li>
                    <a href="#relay_group_2" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 9-16
                    </a>
                    <ul id="relay_group_2" class="list-unstyled collapse <?php echo ($current_page >= 9 && $current_page <= 16) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 9; $i <= 16; $i++): ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Relay Group 3: 17-24 -->
                <li>
                    <a href="#relay_group_3" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 17-24
                    </a>
                    <ul id="relay_group_3" class="list-unstyled collapse <?php echo ($current_page >= 17 && $current_page <= 24) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 17; $i <= 24; $i++): ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                
                <!-- Relay Group 4: 25-32 -->
                <!--
                <li>
                    <a href="#relay_group_4" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Relays 25-32
                    </a>
                    <ul id="relay_group_4" class="list-unstyled collapse <?php echo ($current_page >= 25 && $current_page <= 32) ? 'show' : ''; ?>" style="padding-left: 20px;">
                        <?php for ($i = 25; $i <= 32; $i++): ?>
                        <li>
                            <a href="relay-config.php?ch=<?= $i ?>">
                                Relay <?= $i ?>
                                <?php if ($current_page == $i): ?>
                                    <i class="fa fa-fw fa-check"></i>
                                <?php endif; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>
                -->
                <!-- System Pairing with separator -->
                <li style="margin-top: 8px; border-top: 1px solid #444; padding-top: 8px;">
                    <a href="system-pairing.php">
                        <i class="fa fa-fw fa-link"></i> System Pairing
                        <?php if ($current_page == 33): ?>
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
                                            if ($current_page > 33) {
                                                echo 'show'; // keep the accordion open
                                            }
                                       ?>
                                      " data-parent="#accordion">
                <li>
                    <a href="#network_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-network-wired"></i> Network
                    </a>
                    <ul id="network_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [34, 35, 36, 37])) {
                                echo 'show'; // Keep Network sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                    
                        <li><a href="network-details.php">&nbsp;&nbsp;&nbsp;- Details 
                            <?php
                                if ($current_page == 36) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-hostname.php">&nbsp;&nbsp;&nbsp;- Hostname 
                            <?php
                                if ($current_page == 37) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-eth0.php">&nbsp;&nbsp;&nbsp;- Fiber Port 
                            <?php
                                if ($current_page == 34) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    
                        <li><a href="network-eth1.php">&nbsp;&nbsp;&nbsp;- Copper Port 
                            <?php
                                if ($current_page == 35) {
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
                            if (in_array($current_page, [38, 39, 40, 41])) {
                                echo 'show'; // keep Web sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="web.php">&nbsp;&nbsp;&nbsp;- HTTP/HTTPS
                            <?php
                                if ($current_page == 38) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="access-control.php">&nbsp;&nbsp;&nbsp;- Access Method
                            <?php
                                if ($current_page == 39) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        <li><a href="user.php">&nbsp;&nbsp;&nbsp;- Local User
                            <?php
                                if ($current_page == 40) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                        
                        <li><a href="radius.php">&nbsp;&nbsp;&nbsp;- Radius Centralized
                            <?php
                                if ($current_page == 41) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                    </ul>
                </li>
                
                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i>Date &amp; Time
                    <?php
                        if ($current_page == 42) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i>Email Notifications
                    <?php
                        if ($current_page == 43) {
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
                            if (in_array($current_page, [44, 45])) {
                                echo 'show'; // keep MQTT sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="mqtt-broker.php"> &nbsp;&nbsp;&nbsp;- Broker
                            <?php
                                if ($current_page == 44) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="mqtt-sub.php"> &nbsp;&nbsp;&nbsp;- Subscriber
                            <?php
                                if ($current_page == 45) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    </ul>
                </li>
                <!-- MQTT Collapsible Section End -->
                
                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i>Modbus TCP
                    <?php
                        if ($current_page == 46) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i>DNP TCP
                    <?php
                        if ($current_page == 47) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li>
                    <a href="#snmp_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-bug"></i> SNMP
                    </a>
                    <ul id="snmp_config" class="list-unstyled collapse
                        <?php
                            if (in_array($current_page, [48, 49, 50, 51, 52, 53])) {
                                echo 'show'; // Keep SNMP sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="snmp-port.php">&nbsp;&nbsp;&nbsp;- SNMP Enable
                            <?php
                                if ($current_page == 48) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-view-config.php">&nbsp;&nbsp;&nbsp;- SNMP View Config
                            <?php
                                if ($current_page == 49) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v2-config.php">&nbsp;&nbsp;&nbsp;- SNMPv1/v2c Config
                            <?php
                                if ($current_page == 50) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v3-user-config.php">&nbsp;&nbsp;&nbsp;- SNMPv3 User Config
                            <?php
                                if ($current_page == 51) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-traps.php">&nbsp;&nbsp;&nbsp;- Trap Notifications
                            <?php
                                if ($current_page == 52) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        
                        <li><a href="snmp-traps-receiver.php">&nbsp;&nbsp;&nbsp;- Traps Receiver
                            <?php
                                if ($current_page == 53) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                        </a></li>
                    </ul>
                </li>
                
                <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i>Certificates
                    <?php
                        if ($current_page == 54) {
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
                            if (in_array($current_page, [55, 56, 57])) {
                                echo 'show'; // Keep Maintenance sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="configuration.php">&nbsp;&nbsp;&nbsp;- Backup and Export
                            <?php
                                if ($current_page == 55) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="restart.php">&nbsp;&nbsp;&nbsp;- Restart Device
                            <?php
                                if ($current_page == 56) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        <li><a href="upgrade-firmware.php">&nbsp;&nbsp;&nbsp;- Firmware Upgrade
                            <?php
                                if ($current_page == 57) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                    </ul>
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

/* Indentation for relay groups */
#rlh_config > li > ul {
    border-left: 1px dashed #444;
    margin-left: 5px;
}
</style>