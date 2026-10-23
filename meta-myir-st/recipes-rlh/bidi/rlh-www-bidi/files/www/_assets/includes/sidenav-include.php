<?php
// start session
session_start();
$current_user = $_SESSION['id'];

// Read firmware version from /var/version
$firmware_version = 'Unknown';
if (file_exists('/var/version')) {
    $version_content = file_get_contents('/var/version');
    if ($version_content !== false) {
        $full_version = trim($version_content);
        if (preg_match('/(\d{12})/', $full_version, $matches)) {
            $firmware_version = $matches[1];
        } else {
            $firmware_version = $full_version;
        }
    }
}

// get the page we're on
$page = $_SERVER['REQUEST_URI'];
$current_page = 0;

// Input config pages: input-config.php?ch=1..4 -> 1..4
if (preg_match('#^/input-config\.php\?ch=([1-4])$#', $page, $m)) {
    $current_page = (int)$m[1];
}
// Output config pages: output-config.php?ch=1..4 -> 5..8
else if (preg_match('#^/output-config\.php\?ch=([1-4])$#', $page, $m)) {
    $current_page = (int)$m[1] + 4;
}

// ---- Existing mappings below (UNCHANGED) ----
else if ($page == '/input-1.php')                           { $current_page = 1;  }
else if ($page == '/input-2.php')                           { $current_page = 2;  }
else if ($page == '/input-3.php')                           { $current_page = 3;  }
else if ($page == '/input-4.php')                           { $current_page = 4;  }
else if ($page == '/output-1.php')                          { $current_page = 5;  }
else if ($page == '/output-2.php')                          { $current_page = 6;  }
else if ($page == '/output-3.php')                          { $current_page = 7;  }
else if ($page == '/output-4.php')                          { $current_page = 8;  }
else if ($page == '/tunnel-config.php')                     { $current_page = 25; }
else if ($page == '/network-eth0.php')                      { $current_page = 27; }
else if ($page == '/network-eth1.php')                      { $current_page = 28; }
else if ($page == '/network-details.php')                   { $current_page = 29; }
else if ($page == '/network-hostname.php')                  { $current_page = 30; }
else if ($page == '/web.php')                               { $current_page = 31; }
else if ($page == '/access-control.php')                    { $current_page = 32; }
else if ($page == '/user.php')                              { $current_page = 33; }
else if ($page == '/radius.php')                            { $current_page = 34; }
else if ($page == '/date-time.php')                         { $current_page = 35; }
else if ($page == '/email-notifications.php')               { $current_page = 36; }
else if ($page == '/modbus-tcp.php')                        { $current_page = 37; }
else if ($page == '/dnp.php')                               { $current_page = 38; }
else if ($page == '/snmp-port.php')                         { $current_page = 39; }
else if ($page == '/snmp-view-config.php')                  { $current_page = 40; }
else if ($page == '/snmp-v2-config.php')                    { $current_page = 41; }
else if ($page == '/snmp-v3-user-config.php')               { $current_page = 42; }
else if ($page == '/snmp-traps.php')                        { $current_page = 43; }
else if ($page == '/snmp-traps-receiver.php')               { $current_page = 44; }
else if ($page == '/certificates.php')                      { $current_page = 45; }
else if ($page == '/configuration.php')                     { $current_page = 46; }
else if ($page == '/restart.php')                           { $current_page = 47; }
else if ($page == '/upgrade-firmware.php')                  { $current_page = 48; }
else if ($page == '/mqtt-broker.php')                       { $current_page = 49; }
else if ($page == '/mqtt-pub.php')                          { $current_page = 50; }
else if ($page == '/dds-input-config.php')                  { $current_page = 51; }
else if ($page == '/opcua-server-config.php')               { $current_page = 52; }
else if ($page == '/mqtt-sub.php')                          { $current_page = 53; }
else if ($page == '/dds-output-config.php')                 { $current_page = 54; }
else if ($page == '/opcua-client-config.php')               { $current_page = 55; }
else if ($page == '/connection-alarm-config.php')           { $current_page = 56; }
else if ($page == '/protocol-status.php')                   { $current_page = 57; }
else if ($page == '/web-console.php')                       { $current_page = 58; }
else if ($page == '/manual.php')                            { $current_page = 59; }
else if ($page == '/conditional-logic-engine-config.php')   { $current_page = 60; }

// ---- Group membership (used for expand/collapse state) ----
$input_group_pages   = [1, 2, 3, 4];
$output_group_pages  = [5, 6, 7, 8];

// Mapping Protocols: shared tunnel + all input/output protocol pages
$mapping_pages       = [25, 50, 51, 52, 53, 54, 55];
$mapping_input_pages = [50, 51, 52];      // MQTT Pub, DDS Pub, OPC UA Server
$mapping_output_pages= [53, 54, 55];      // MQTT Sub, DDS Sub, OPC UA Client

$monitoring_pages    = [56, 57];

// The Configuration section is open when any of its children are active
$config_open = (
    in_array($current_page, $input_group_pages)    ||
    in_array($current_page, $output_group_pages)   ||
    in_array($current_page, $mapping_pages)  ||
    in_array($current_page, [60])    
);

// in_array($current_page, $monitoring_pages)

$network_pages   = [27, 28, 29, 30];
$web_pages       = [31, 32, 33, 34];
$mqtt_sys_pages  = [49, 50, 53];                  // MQTT Broker lives under System
$dds_sys_pages   = [51, 54];                  // DDS lives under System
$opcua_sys_pages = [52, 55];                  // OPCUA lives under System
$snmp_pages      = [39, 40, 41, 42, 43, 44];
$maint_pages     = [45, 46, 48];

$system_open = (
    in_array($current_page, $network_pages)  ||
    in_array($current_page, $web_pages)      ||
    in_array($current_page, $mqtt_sys_pages) ||
    in_array($current_page, $snmp_pages)     ||
    in_array($current_page, $maint_pages)    ||
    in_array($current_page, [35, 36, 37, 38, 47, 58]) // date, email, modbus, dnp, restart, web-console
);
?>

<div id="accordion" class="sidebar sidebar-dark bg-dark">
    <ul class="list-unstyled">
        <li><a href="overview.php"><i class="fa fa-fw fa-tachometer-alt"></i> Overview</a></li>

        <?php if ( $current_user == 1 ): ?>

        <!-- ===================================================== -->
        <!-- Configuration -->
        <!-- ===================================================== -->
        <li>
            <a href="#rlh_config" data-toggle="collapse"
               class="<?php echo $config_open ? '' : 'collapsed'; ?>"
               aria-expanded="<?php echo $config_open ? 'true' : 'false'; ?>"
               aria-controls="rlh_config">
                <i class="fa fa-fw fa-cog"></i> Configuration
            </a>
            <ul id="rlh_config" class="list-unstyled collapse <?php echo $config_open ? 'show' : ''; ?>">

                <!-- Inputs 1-4 -->
                <li>
                    <a href="#input_group_1" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $input_group_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $input_group_pages) ? 'true' : 'false'; ?>"
                       aria-controls="input_group_1">
                        <i class="fa fa-fw fa-layer-group"></i> Inputs 1-4
                    </a>
                    <ul id="input_group_1" class="list-unstyled collapse <?php echo in_array($current_page, $input_group_pages) ? 'show' : ''; ?>">
                        <?php for ($i = 1; $i <= 4; $i++): ?>
                        <li>
                            <a href="input-config.php?ch=<?= $i ?>">
                                Input <?= $i ?>
                                <?php if ($current_page == $i) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>

                <li><hr class="sidebar-divider"></li>

                <!-- Outputs 1-4 -->
                <li>
                    <a href="#output_group_1" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $output_group_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $output_group_pages) ? 'true' : 'false'; ?>"
                       aria-controls="output_group_1">
                        <i class="fa fa-fw fa-layer-group"></i> Outputs 1-4
                    </a>
                    <ul id="output_group_1" class="list-unstyled collapse <?php echo in_array($current_page, $output_group_pages) ? 'show' : ''; ?>">
                        <?php for ($i = 1; $i <= 4; $i++): ?>
                        <li>
                            <a href="output-config.php?ch=<?= $i ?>">
                                Output <?= $i ?>
                                <?php if ($current_page == $i + 4) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>

                <li><hr class="sidebar-divider"></li>

                <!-- ===================================================== -->
                <!-- Input/Output Mapping Protocols -->
                <!-- ===================================================== -->
                <li>
                    <a href="#mapping_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $mapping_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $mapping_pages) ? 'true' : 'false'; ?>"
                       aria-controls="mapping_config">
                        <i class="fa fa-fw fa-link"></i> Mapping Protocols
                    </a>
                    <ul id="mapping_config" class="list-unstyled collapse <?php echo in_array($current_page, $mapping_pages) ? 'show' : ''; ?>">

                        <!-- Shared tunnel -->
                        <li class="sidebar-subheader">Input/Output</li>
                        <li>
                            <a href="tunnel-config.php" title="TCP/TLS Tunnel">
                                <i class="fa fa-fw fa-network-wired"></i>
                                TCP/TLS Tunnel
                                <?php if ($current_page == 25) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>

                        <li class="sidebar-subheader">Input</li>

                        <li>
                            <a href="mqtt-pub.php" title="MQTT Publisher">
                                <i class="fa fa-fw fa-project-diagram"></i>
                                MQTT Pub
                                <?php if ($current_page == 50) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <li>
                            <a href="dds-input-config.php" title="DDS Publisher">
                                <i class="fa fa-fw fa-chart-line"></i>
                                DDS Pub
                                <?php if ($current_page == 51) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <li>
                            <a href="opcua-server-config.php" title="OPC UA Server">
                                <i class="fa fa-fw fa-industry"></i>
                                OPC UA Server
                                <?php if ($current_page == 52) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>

                        <li class="sidebar-subheader">Output</li>

                        <li>
                            <a href="mqtt-sub.php" title="MQTT Subscriber">
                                <i class="fa fa-fw fa-project-diagram"></i>
                                MQTT Sub
                                <?php if ($current_page == 53) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <li>
                            <a href="dds-output-config.php" title="DDS Subscriber">
                                <i class="fa fa-fw fa-chart-line"></i>
                                DDS Sub
                                <?php if ($current_page == 54) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <li>
                            <a href="opcua-client-config.php" title="OPC UA Client">
                                <i class="fa fa-fw fa-industry"></i>
                                OPC UA Client
                                <?php if ($current_page == 55) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                    </ul>
                </li>

                <li><hr class="sidebar-divider"></li>
                <li>
                    <a href="conditional-logic-engine-config.php" title="CLE">
                        <i class="fa fa-fw fa-share-alt"></i>
                        Output Logic Engine
                        <?php if ($current_page == 60) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                    </a>
                </li>
                <!--
                <li><hr class="sidebar-divider"></li>
                -->
                <!-- Monitoring
                <li>
                    <a href="#monitoring_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $monitoring_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $monitoring_pages) ? 'true' : 'false'; ?>"
                       aria-controls="monitoring_config">
                        <i class="fa fa-fw fa-chart-line"></i> Monitoring
                    </a>
                    <ul id="monitoring_config" class="list-unstyled collapse <?php echo in_array($current_page, $monitoring_pages) ? 'show' : ''; ?>">
                        <li>
                            <a href="connection-alarm-config.php">
                                <i class="fa fa-fw fa-bell"></i> Connection Alarm
                                <?php if ($current_page == 56) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                        <li>
                            <a href="protocol-status.php">
                                <i class="fa fa-fw fa-heartbeat"></i> Protocol Status
                                <?php if ($current_page == 57) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                            </a>
                        </li>
                    </ul>
                </li>
                -->
            </ul>
        </li>
        
        <!-- Monitoring -->
        <li>
            <a href="#monitoring_config" data-toggle="collapse"
               class="<?php echo in_array($current_page, $monitoring_pages) ? '' : 'collapsed'; ?>"
               aria-expanded="<?php echo in_array($current_page, $monitoring_pages) ? 'true' : 'false'; ?>"
               aria-controls="monitoring_config">
                <i class="fa fa-fw fa-chart-line"></i> Connection Monitoring
            </a>
            <ul id="monitoring_config" class="list-unstyled collapse <?php echo in_array($current_page, $monitoring_pages) ? 'show' : ''; ?>">
                <li>
                    <a href="connection-alarm-config.php">
                        <i class="fa fa-fw fa-bell"></i> Connection Alarm
                        <?php if ($current_page == 56) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                    </a>
                </li>
                <li>
                    <a href="protocol-status.php">
                        <i class="fa fa-fw fa-heartbeat"></i> Protocol Status
                        <?php if ($current_page == 57) echo ' <i class="fa fa-fw fa-check"></i>'; ?>
                    </a>
                </li>
            </ul>
        </li>

        <!-- ===================================================== -->
        <!-- System -->
        <!-- ===================================================== -->
        <li>
            <a href="#rlh_admin" data-toggle="collapse"
               class="<?php echo $system_open ? '' : 'collapsed'; ?>"
               aria-expanded="<?php echo $system_open ? 'true' : 'false'; ?>"
               aria-controls="rlh_admin">
                <i class="fa fa-fw fa-server"></i> System
            </a>
            <ul id="rlh_admin" class="list-unstyled collapse <?php echo $system_open ? 'show' : ''; ?>">

                <!-- Network -->
                <li>
                    <a href="#network_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $network_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $network_pages) ? 'true' : 'false'; ?>"
                       aria-controls="network_config">
                        <i class="fa fa-fw fa-network-wired"></i> Network
                    </a>
                    <ul id="network_config" class="list-unstyled collapse <?php echo in_array($current_page, $network_pages) ? 'show' : ''; ?>">
                        <li><a href="network-details.php"><i class="fa fa-fw fa-caret-right"></i> Details
                            <?php if ($current_page == 29) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="network-hostname.php"><i class="fa fa-fw fa-caret-right"></i> Hostname
                            <?php if ($current_page == 30) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="network-eth0.php"><i class="fa fa-fw fa-caret-right"></i> Fiber Port
                            <?php if ($current_page == 27) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="network-eth1.php"><i class="fa fa-fw fa-caret-right"></i> Copper Port
                            <?php if ($current_page == 28) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                    </ul>
                </li>

                <!-- Web -->
                <li>
                    <a href="#web_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $web_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $web_pages) ? 'true' : 'false'; ?>"
                       aria-controls="web_config">
                        <i class="fa fa-fw fa-globe"></i> Web
                    </a>
                    <ul id="web_config" class="list-unstyled collapse <?php echo in_array($current_page, $web_pages) ? 'show' : ''; ?>">
                        <li><a href="web.php"><i class="fa fa-fw fa-caret-right"></i> HTTP/HTTPS
                            <?php if ($current_page == 31) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="access-control.php"><i class="fa fa-fw fa-caret-right"></i> Access Method
                            <?php if ($current_page == 32) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="user.php"><i class="fa fa-fw fa-caret-right"></i> Local User
                            <?php if ($current_page == 33) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="radius.php"><i class="fa fa-fw fa-caret-right"></i> Radius Centralized
                            <?php if ($current_page == 34) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                    </ul>
                </li>

                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i> Date &amp; Time
                    <?php if ($current_page == 35) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>

                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i> Email Notifications
                    <?php if ($current_page == 36) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>

                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i> Modbus TCP
                    <?php if ($current_page == 37) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>

                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i> DNP TCP
                    <?php if ($current_page == 38) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                
                <li><a href="conditional-logic-engine-config.php"><i class="fa fa-fw fa-share-alt"></i> Output Logic Engine
                        <?php if ($current_page == 60) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                
                <!-- MQTT (Broker only — Publisher lives under Mapping Protocols) -->
                <li>
                    <a href="#mqtt_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $mqtt_sys_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $mqtt_sys_pages) ? 'true' : 'false'; ?>"
                       aria-controls="mqtt_config">
                        <i class="fa fa-fw fa-project-diagram"></i> MQTT
                    </a>
                    <ul id="mqtt_config" class="list-unstyled collapse <?php echo in_array($current_page, $mqtt_sys_pages) ? 'show' : ''; ?>">
                        <li><a href="mqtt-broker.php"><i class="fa fa-fw fa-caret-right"></i> Broker
                            <?php if ($current_page == 49) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="mqtt-pub.php"><i class="fa fa-fw fa-caret-right"></i> MQTT Publisher
                            <?php if ($current_page == 50) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="mqtt-sub.php"><i class="fa fa-fw fa-caret-right"></i> MQTT Subscriber
                            <?php if ($current_page == 53) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li> 
                    </ul>
                    
                </li>
                
                
                <!-- DDS  -->
                <li>
                    <a href="#dds_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $dds_sys_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $dds_sys_pages) ? 'true' : 'false'; ?>"
                       aria-controls="dds_config">
                       <i class="fa fa-fw fa-chart-line"></i> DDS
                    </a>
                    <ul id="dds_config" class="list-unstyled collapse <?php echo in_array($current_page, $dds_sys_pages) ? 'show' : ''; ?>">
                        <li><a href="dds-input-config.php"><i class="fa fa-fw fa-caret-right"></i> DDS Publisher
                            <?php if ($current_page == 51) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="dds-output-config.php"><i class="fa fa-fw fa-caret-right"></i> DDS Subscriber
                            <?php if ($current_page == 54) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li> 
                    </ul>
                    
                </li>
                
                <!-- OPCUA  -->
                <li>
                    <a href="#opcua_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $opcua_sys_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $opcua_sys_pages) ? 'true' : 'false'; ?>"
                       aria-controls="opcua_config">
                        <i class="fa fa-fw fa-industry"></i> OPCUA
                    </a>
                    <ul id="opcua_config" class="list-unstyled collapse <?php echo in_array($current_page, $opcua_sys_pages) ? 'show' : ''; ?>">
                        <li><a href="opcua-server-config.php"><i class="fa fa-fw fa-caret-right"></i> OPCUA Server
                            <?php if ($current_page == 52) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="opcua-client-config.php"><i class="fa fa-fw fa-caret-right"></i> OPCUA Client
                            <?php if ($current_page == 55) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li> 
                    </ul>
                    
                </li>

                <!-- SNMP -->
                <li>
                    <a href="#snmp_config" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $snmp_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $snmp_pages) ? 'true' : 'false'; ?>"
                       aria-controls="snmp_config">
                        <i class="fa fa-fw fa-bug"></i> SNMP
                    </a>
                    <ul id="snmp_config" class="list-unstyled collapse <?php echo in_array($current_page, $snmp_pages) ? 'show' : ''; ?>">
                        <li><a href="snmp-port.php"><i class="fa fa-fw fa-caret-right"></i> SNMP Enable
                            <?php if ($current_page == 39) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="snmp-view-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMP View Config
                            <?php if ($current_page == 40) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="snmp-v2-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv1/v2c Config
                            <?php if ($current_page == 41) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="snmp-v3-user-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv3 User Config
                            <?php if ($current_page == 42) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="snmp-traps.php"><i class="fa fa-fw fa-caret-right"></i> Trap Notifications
                            <?php if ($current_page == 43) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="snmp-traps-receiver.php"><i class="fa fa-fw fa-caret-right"></i> Trap Receiver
                            <?php if ($current_page == 44) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>    
                    </ul>
                </li> 

                <!-- Maintenance -->
                <li>
                    <a href="#maintenance_menu" data-toggle="collapse"
                       class="<?php echo in_array($current_page, $maint_pages) ? '' : 'collapsed'; ?>"
                       aria-expanded="<?php echo in_array($current_page, $maint_pages) ? 'true' : 'false'; ?>"
                       aria-controls="maintenance_menu">
                        <i class="fa fa-fw fa-wrench"></i> Maintenance
                    </a>
                    <ul id="maintenance_menu" class="list-unstyled collapse <?php echo in_array($current_page, $maint_pages) ? 'show' : ''; ?>">
                        <li><a href="configuration.php"><i class="fa fa-fw fa-download"></i> Backup and Export
                            <?php if ($current_page == 46) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i> Certificates
                            <?php if ($current_page == 45) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                        <li><a href="upgrade-firmware.php"><i class="fa fa-fw fa-upload"></i> Upgrade Firmware
                            <?php if ($current_page == 48) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
                    </ul>
                </li>
            </ul>
        </li>

        <!-- Top-level links -->
        <li><a href="event-log.php"><i class="fa fa-fw fa-file-alt"></i> Event Log</a></li>
        <li><a href="web-console.php"><i class="fa fa-fw fa-terminal"></i> Linux Console
            <?php if ($current_page == 58) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
        <li><a href="restart.php"><i class="fa fa-fw fa-power-off"></i> Restart Device
            <?php if ($current_page == 47) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
        <li><a href="manual.php"><i class="fa fa-fw fa-book"></i> User Manual
            <?php if ($current_page == 59) echo ' <i class="fa fa-fw fa-check"></i>'; ?></a></li>
        <li><a href="manual.php?page=faq.html"><i class="fa fa-fw fa-question-circle"></i> FAQ</a></li>

        <?php endif; ?>

        <li class="text_in_sidenav copyright">&copy; <?php echo date('Y'); ?> RLH Industries, Inc.</li>
        <li class="text_in_sidenav grouped extra_indent">Version: <?php echo htmlspecialchars($firmware_version); ?></li>
    </ul>
</div>

<style>
/* ---- Sidebar indentation ---- */
.sidebar ul ul    { padding-left: 10px; }
.sidebar ul ul ul { padding-left: 20px; }

/* ---- Icon behaviour ---- */
.sidebar .fa-layer-group { color: #6c757d; font-size: 0.9em; }
.sidebar a[data-toggle="collapse"] .fa-layer-group { transition: transform 0.2s; }
.sidebar a[data-toggle="collapse"]:hover .fa-layer-group { transform: scale(1.1); }

/* ---- Dividers inside Configuration ---- */
#rlh_config > li > hr.sidebar-divider {
    margin: 8px 0;
    border-color: #444;
}

/* ---- Sub-headers within Mapping Protocols (Input / Output) ---- */
.sidebar .sidebar-subheader {
    display: block;
    font-size: 0.72em;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.8px;
    color: #9aa4b2 !important;          /* explicit light-grey, visible on dark bg */
    opacity: 1;                          /* was 0.55 — remove the fading */
    padding: 8px 8px 4px 8px;
    margin-top: 8px;
    margin-bottom: 2px;
    border-bottom: 1px solid #3a3f47;    /* subtle underline */
    list-style: none;                    /* in case your theme adds bullets */
    text-shadow: none;
}

/* Slightly tighter first subheader (right after the tunnel item) */
.sidebar .sidebar-subheader:first-of-type {
    margin-top: 12px;
}

/* ---- Link hover / active ---- */
.sidebar a {
    display: block;
    padding: 4px 6px;
    border-radius: 4px;
    color: inherit;
    text-decoration: none;
    transition: background 0.15s ease, color 0.15s ease;
}
.sidebar a:hover { background: rgba(255,255,255,0.06); color: #ffffff; }
.sidebar a .fa-check { color: #28a745; font-size: 0.8em; margin-left: 4px; }

/* ---- Muted Input/Output tags inside mapping ---- */
.sidebar a .text-muted.small { font-size: 0.72em; opacity: 0.7; }
</style>