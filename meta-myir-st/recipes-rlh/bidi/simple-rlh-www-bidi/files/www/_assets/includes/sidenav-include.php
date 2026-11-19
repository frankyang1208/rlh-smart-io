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
if ($page == '/input-1.php') {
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
else if ($page == '/output-1.php') {
    $current_page = 5;
}
else if ($page == '/output-2.php') {
    $current_page = 6;
}
else if ($page == '/output-3.php') {
    $current_page = 7;
}
else if ($page == '/output-4.php') {
    $current_page = 8;
}
else if ($page == '/system-pairing.php') {
    $current_page = 9;
}
else if ($page == '/network-eth0.php') {
    $current_page = 10;
}
else if ($page == '/network-eth1.php') {
    $current_page = 11;
}
else if ($page == '/web.php') {
    $current_page = 12;
}
else if ($page == '/date-time.php') {
    $current_page = 13;
}
else if ($page == '/user.php') {
    $current_page = 14;
}
else if ($page == '/email-notifications.php') {
    $current_page = 15;
}
else if ($page == '/modbus-tcp.php') {
    $current_page = 16;
}
else if ($page == '/dnp.php') {
    $current_page = 17;
}
else if ($page == '/snmp-port.php') {
    $current_page = 18;
}
else if ($page == '/snmp-v2-config.php') {
    $current_page = 19;
}
else if ($page == '/snmp-v3-user-config.php') {
    $current_page = 20;
}
else if ($page == '/snmp-view-config.php') {
    $current_page = 21;
}
else if ($page == '/snmp-traps.php') {
    $current_page = 22;
}
else if ($page == '/radius.php') {
    $current_page = 23;
}
else if ($page == '/certificates.php') {
    $current_page = 25;
}
else if ($page == '/configuration.php') {
    $current_page = 26;
}
else if ($page == '/restart.php') {
    $current_page = 27;
}
else if ($page == '/access-control.php') {
    $current_page = 28;
}
else if ($page == '/network-hostname.php') {
    $current_page = 29;
}
else if ($page == '/snmp-traps-receiver.php') {
    $current_page = 30;
}
else if ($page == '/network-details.php') {
    $current_page = 31;
}
else if ($page == '/mqtt-pub-sub.php') {
    $current_page = 32;
}
else if ($page == '/mqtt-broker.php') {
    $current_page = 33;
}
else if ($page == '/upgrade-firmware.php') {
    $current_page = 34;
}
else if ($page == '/web-console.php') {
    $current_page = 35;
}
else if ($page == '/event-log.php') {
    $current_page = 36;
}
?>

<div id="accordion" class="sidebar sidebar-dark bg-dark">
    <ul class="list-unstyled">
        <li><a href="overview.php"><i class="fa fa-fw fa-tachometer-alt"></i> Overview</a></li>
        
        <!-- <li><a href="testing.php"><i class="fa fa-fw fa-check"></i> Testing</a></li> ONLY FOR TESTING -->
        
        
        <?php if ( $current_user == 1 ): // we only want this block to show for the admin ?>
        <li>
            <a href="#rlh_config" data-toggle="collapse">
                <i class="fa fa-fw fa-cog"></i> Configuration
            </a>
            <ul id="rlh_config" class="list-unstyled collapse
                                       <?php
                                            if ($current_page < 10) {
                                                echo 'show'; // keep the accordion open
                                            }
                                       ?>
                                       " data-parent="#accordion">
                <li><a href="input-1.php">Input 1
                    <?php
                        if ($current_page == 1) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="input-2.php">Input 2
                    <?php
                        if ($current_page == 2) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="input-3.php">Input 3
                    <?php
                        if ($current_page == 3) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="input-4.php">Input 4
                    <?php
                        if ($current_page == 4) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="output-1.php">Relay 1
                    <?php
                        if ($current_page == 5) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="output-2.php">Relay 2
                    <?php
                        if ($current_page == 6) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="output-3.php">Relay 3
                    <?php
                        if ($current_page == 7) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="output-4.php">Relay 4
                    <?php
                        if ($current_page == 8) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="system-pairing.php">System Pairing
                    <?php
                        if ($current_page == 9) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
            </ul>
        </li>
        
        <li><a href="event-log.php"><i class="fa fa-fw fa-file-alt"></i> Event Log
            <?php
                if ($current_page == 36) {
                    echo ' <i class="fa fa-fw fa-check"></i>';}
            ?>
        </a></li>

        <li>
            <a href="#rlh_admin" data-toggle="collapse">
                <i class="fa fa-fw fa-users-cog"></i> Admin
            </a>
            <ul id="rlh_admin" class="list-unstyled collapse
                                      <?php
                                            if ($current_page > 9 && $current_page < 35) {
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
                            if ($current_page == 29 || $current_page == 31 || $current_page == 10 || $current_page == 11) {
                                echo 'show'; // Keep Network sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                    
                        <li><a href="network-details.php">&nbsp;&nbsp;&nbsp;- Details 
                            <?php
                                if ($current_page == 31) {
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
                                if ($current_page == 10) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                       
                    
                        <li><a href="network-eth1.php">&nbsp;&nbsp;&nbsp;- Copper Port 
                            <?php
                                if ($current_page == 11) {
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
                            if ($current_page == 12 || $current_page == 28 || $current_page == 14 || $current_page == 23) {
                                echo 'show'; // keep Web sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="web.php">&nbsp;&nbsp;&nbsp;- HTTP/HTTPS
                            <?php
                                if ($current_page == 12) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="access-control.php">&nbsp;&nbsp;&nbsp;- Access Method
                            <?php
                                if ($current_page == 28) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        <li><a href="user.php">&nbsp;&nbsp;&nbsp;- Local User
                            <?php
                                if ($current_page == 14) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                        
                        <li><a href="radius.php">&nbsp;&nbsp;&nbsp;- Radius Centralized
                            <?php
                                if ($current_page == 23) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                    </ul>
                </li>
                
                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i> Date &amp; Time
                    <?php
                        if ($current_page == 13) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                
                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i> Email Notifications
                    <?php
                        if ($current_page == 15) {
                            echo ' <i class="fa fa-fw fa-check"></i>';}
                    ?>
                    </a>
                </li>
                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i> Modbus TCP
                    <?php
                        if ($current_page == 16) {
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
                            if ($current_page == 32 || $current_page == 33) {
                                echo 'show'; // keep MQTT sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                        <li><a href="mqtt-broker.php"> &nbsp;&nbsp;&nbsp;- Broker
                            <?php
                                if ($current_page == 33) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="mqtt-pub-sub.php"> &nbsp;&nbsp;&nbsp;- Pub & Sub
                            <?php
                                if ($current_page == 32) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                    </ul>
                </li>
                <!-- MQTT Collapsible Section End -->
                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i> DNP TCP
                    <?php
                        if ($current_page == 17) {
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
                            if (in_array($current_page, [18, 19, 20, 21, 22, 30])) {
                                echo 'show'; // Keep SNMP sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="snmp-port.php">&nbsp;&nbsp;&nbsp;- SNMP Enable
                            <?php
                                if ($current_page == 18) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-view-config.php">&nbsp;&nbsp;&nbsp;- SNMP View Config
                            <?php
                                if ($current_page == 21) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v2-config.php">&nbsp;&nbsp;&nbsp;- SNMPv1/v2c Config
                            <?php
                                if ($current_page == 19) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-v3-user-config.php">&nbsp;&nbsp;&nbsp;- SNMPv3 User Config
                            <?php
                                if ($current_page == 20) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="snmp-traps.php">&nbsp;&nbsp;&nbsp;- Trap Notifications
                            <?php
                                if ($current_page == 22) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        <li><a href="snmp-traps-receiver.php">&nbsp;&nbsp;&nbsp;- Traps Receiver
                            <?php
                                if ($current_page == 30) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';}
                            ?>
                            </a>
                        </li>
                    </ul>
                </li>
                
                <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i> Certificates
                    <?php
                        if ($current_page == 25) {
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
                            if (in_array($current_page, [26, 27, 34])) {
                                echo 'show'; // Keep Maintenance sub-menu open
                            }
                        ?>
                    " data-parent="#rlh_admin">
                
                        <li><a href="configuration.php">&nbsp;&nbsp;&nbsp;- Backup & Export
                            <?php
                                if ($current_page == 26) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                        <li><a href="restart.php">&nbsp;&nbsp;&nbsp;- Restart Device
                            <?php
                                if ($current_page == 27) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                        
                        <li><a href="upgrade-firmware.php">&nbsp;&nbsp;&nbsp;- Upgrade Firmware
                            <?php
                                if ($current_page == 34) {
                                    echo ' <i class="fa fa-fw fa-check"></i>';
                                }
                            ?>
                        </a></li>
                
                    </ul>
                </li>
            </ul>
        </li>
        <li><a href="web-console.php"><i class="fa fa-fw fa-terminal"></i> &nbsp;Linux Console
            <?php
                if ($current_page == 35) {
                    echo ' <i class="fa fa-fw fa-check"></i>';
                }
            ?>
        </a></li>
        <li><a href="manual.php"><i class="fa fa-fw fa-book"></i> &nbsp;User Manual</a></li>
        <li><a href="manual.php?page=faq.html" class="<?php echo $doc_page == 'faq.html' ? 'active' : ''; ?>"><i class="fa fa-question-circle"></i> &nbsp;FAQ</a></li>
        <?php endif; ?>
        
        <li class="text_in_sidenav copyright">&copy; <?php echo date('Y'); ?> RLH Industries, Inc.</li>
        
        <li class="text_in_sidenav grouped extra_indent">Version: <?php echo htmlspecialchars($firmware_version); ?></li>
        
    </ul>
</div>
