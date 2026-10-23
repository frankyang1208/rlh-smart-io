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

// -----------------------------------------------------------------------------
// Page detection
// -----------------------------------------------------------------------------
$page = $_SERVER['REQUEST_URI'];
$current_page = 0;

// Map of URL path => page id. Add new pages here.
$page_map = [
    '/tunnel-system-pairing.php'   => 9,
    '/network-eth0.php'            => 10,
    '/network-eth1.php'            => 11,
    '/network-details.php'         => 12,
    '/network-hostname.php'        => 13,
    '/web.php'                     => 14,
    '/access-control.php'          => 15,
    '/user.php'                    => 16,
    '/radius.php'                  => 17,
    '/date-time.php'               => 18,
    '/email-notifications.php'     => 19,
    '/modbus-tcp.php'              => 20,
    '/dnp.php'                     => 21,
    '/snmp-port.php'               => 22,
    '/snmp-view-config.php'        => 23,
    '/snmp-v2-config.php'          => 24,
    '/snmp-v3-user-config.php'     => 25,
    '/snmp-traps.php'              => 26,
    '/certificates.php'            => 27,
    '/configuration.php'           => 28,
    '/restart.php'                 => 29,
    '/upgrade-firmware.php'        => 30,
    '/mqtt-broker.php'             => 31,
    '/dds-config.php'              => 32,
    '/mqtt-pub.php'                => 33,
    '/connection-alarm-config.php' => 34,
    '/protocol-status.php'         => 35,
    '/web-console.php'             => 36,
    '/opcua-configuration.php'     => 37,
    '/manual.php'                  => 38,
];

// Dynamic analog input config URL (e.g. analog-input-config.php?ch=1)
if (preg_match('/analog-input-config\.php\?ch=(\d+)/', $page, $matches)) {
    $current_page = (int)$matches[1]; // 1-4
} elseif (isset($page_map[$page])) {
    $current_page = $page_map[$page];
}

// -----------------------------------------------------------------------------
// Menu-open booleans (declarative — used in the HTML below)
// -----------------------------------------------------------------------------
$config_open      = ($current_page >= 1 && $current_page <= 4) || in_array($current_page, [9, 33, 32, 37], true);
$analog_open      = ($current_page >= 1 && $current_page <= 4);
$mapping_open     = in_array($current_page, [9, 33, 32, 37], true);
$monitoring_open  = in_array($current_page, [34, 35], true);
$system_open      = ($current_page > 9);
$network_open     = in_array($current_page, [10, 11, 12, 13], true);
$web_open         = in_array($current_page, [14, 15, 16, 17], true);
$mqtt_open        = in_array($current_page, [31, 33], true);
$snmp_open        = in_array($current_page, [22, 23, 24, 25, 26], true);
$maintenance_open = in_array($current_page, [27, 28, 29, 30, 36], true);

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------

/**
 * Echo a check mark if the given page id matches the currently active page.
 * Used to highlight the active menu item.
 */
function check($id)
{
    global $current_page;
    if ($current_page == $id) {
        echo ' <i class="fa fa-fw fa-check"></i>';
    }
}

/**
 * Return the `show` class when the given condition is true, otherwise ''.
 * Used to keep a collapsible group open.
 */
function open_class($condition)
{
    return $condition ? 'show' : '';
}
?>

<div id="accordion" class="sidebar sidebar-dark bg-dark">
    <ul class="list-unstyled">
        <li><a href="overview.php"><i class="fa fa-fw fa-tachometer-alt"></i> Overview</a></li>

        <?php if ($current_user == 1): // we only want this block to show for the admin ?>

        <!-- ================================================================= -->
        <!-- Configuration                                                     -->
        <!-- ================================================================= -->
        <li>
            <a href="#rlh_config" data-toggle="collapse">
                <i class="fa fa-fw fa-cog"></i> Configuration
            </a>
            <ul id="rlh_config" class="list-unstyled collapse <?php echo open_class($config_open); ?>"
                data-parent="#accordion" style="padding-left: 10px;">

                <!-- Analog Input Group 1-4 -->
                <li>
                    <a href="#analog_group_1" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Analog Inputs 1-4
                    </a>
                    <ul id="analog_group_1"
                        class="list-unstyled collapse <?php echo open_class($analog_open); ?>"
                        style="padding-left: 20px;">
                        <?php for ($i = 1; $i <= 4; $i++): ?>
                        <li>
                            <a href="analog-input-config.php?ch=<?= $i ?>">
                                Analog Input <?= $i ?><?php check($i); ?>
                            </a>
                        </li>
                        <?php endfor; ?>
                    </ul>
                </li>

                <!-- Separator line -->
                <li><hr style="margin: 8px 0; border-color: #444;"></li>

                <!-- Mapping Protocols -->
                <li>
                    <a href="#mapping_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-link"></i> Mapping Protocols
                    </a>
                    <ul id="mapping_config"
                        class="list-unstyled collapse <?php echo open_class($mapping_open); ?>"
                        style="padding-left: 20px;">
                        <li>
                            <a href="tunnel-system-pairing.php">
                                <i class="fa fa-fw fa-network-wired"></i> TCP/TLS Tunnel<?php check(9); ?>
                            </a>
                        </li>
                        <li>
                            <a href="mqtt-pub.php">
                                <i class="fa fa-fw fa-project-diagram"></i> MQTT Pub<?php check(33); ?>
                            </a>
                        </li>
                        <li>
                            <a href="dds-config.php">
                                <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span> DDS Pub<?php check(32); ?>
                            </a>
                        </li>
                        <li>
                            <a href="opcua-configuration.php">
                                <i class="fa fa-fw fa-industry"></i> OPCUA Server<?php check(37); ?>
                            </a>
                        </li>
                    </ul>
                </li>
            </ul>
        </li>

        <!-- ================================================================= -->
        <!-- Connection Monitoring                                             -->
        <!-- ================================================================= -->
        <li>
            <a href="#monitoring_config" data-toggle="collapse">
                <i class="fa fa-fw fa-chart-line"></i> Connection Monitoring
            </a>
            <ul id="monitoring_config"
                class="list-unstyled collapse <?php echo open_class($monitoring_open); ?>"
                style="padding-left: 20px;">
                <li>
                    <a href="connection-alarm-config.php">
                        <i class="fa fa-fw fa-bell"></i> Connection Alarm<?php check(34); ?>
                    </a>
                </li>
                <li>
                    <a href="protocol-status.php">
                        <i class="fa fa-fw fa-heartbeat"></i> Protocol Status<?php check(35); ?>
                    </a>
                </li>
            </ul>
        </li>

        <!-- ================================================================= -->
        <!-- System                                                            -->
        <!-- ================================================================= -->
        <li>
            <a href="#rlh_admin" data-toggle="collapse">
                <i class="fa fa-fw fa-server"></i> System
            </a>
            <ul id="rlh_admin" class="list-unstyled collapse <?php echo open_class($system_open); ?>"
                data-parent="#accordion">

                <!-- Network -->
                <li>
                    <a href="#network_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-network-wired"></i> Network
                    </a>
                    <ul id="network_config" class="list-unstyled collapse <?php echo open_class($network_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="network-details.php"><i class="fa fa-fw fa-caret-right"></i> Details<?php check(12); ?></a></li>
                        <li><a href="network-hostname.php"><i class="fa fa-fw fa-caret-right"></i> Hostname<?php check(13); ?></a></li>
                        <li><a href="network-eth0.php"><i class="fa fa-fw fa-caret-right"></i> Fiber Port<?php check(10); ?></a></li>
                        <li><a href="network-eth1.php"><i class="fa fa-fw fa-caret-right"></i> Copper Port<?php check(11); ?></a></li>
                    </ul>
                </li>

                <!-- Web -->
                <li>
                    <a href="#web_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-globe"></i> Web
                    </a>
                    <ul id="web_config" class="list-unstyled collapse <?php echo open_class($web_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="web.php"><i class="fa fa-fw fa-caret-right"></i> HTTP/HTTPS<?php check(14); ?></a></li>
                        <li><a href="access-control.php"><i class="fa fa-fw fa-caret-right"></i> Access Method<?php check(15); ?></a></li>
                        <li><a href="user.php"><i class="fa fa-fw fa-caret-right"></i> Local User<?php check(16); ?></a></li>
                        <li><a href="radius.php"><i class="fa fa-fw fa-caret-right"></i> Radius Centralized<?php check(17); ?></a></li>
                    </ul>
                </li>

                <!-- Simple System items -->
                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i> Date &amp; Time<?php check(18); ?></a></li>
                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i> Email Notifications<?php check(19); ?></a></li>
                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i> Modbus TCP<?php check(20); ?></a></li>
                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i> DNP TCP<?php check(21); ?></a></li>

                <!-- MQTT -->
                <li>
                    <a href="#mqtt_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-project-diagram"></i> MQTT
                    </a>
                    <ul id="mqtt_config" class="list-unstyled collapse <?php echo open_class($mqtt_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="mqtt-broker.php"><i class="fa fa-fw fa-caret-right"></i> Broker<?php check(31); ?></a></li>
                        <li><a href="mqtt-pub.php"><i class="fa fa-fw fa-caret-right"></i> Publisher<?php check(33); ?></a></li>
                    </ul>
                </li>

                <!-- DDS Pub / OPCUA Server (flat items) -->
                <li>
                    <a href="dds-config.php">
                        <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span> DDS Pub<?php check(32); ?>
                    </a>
                </li>
                <li>
                    <a href="opcua-configuration.php">
                        <i class="fa fa-fw fa-industry"></i> OPCUA Server<?php check(37); ?>
                    </a>
                </li>

                <!-- SNMP -->
                <li>
                    <a href="#snmp_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-bug"></i> SNMP
                    </a>
                    <ul id="snmp_config" class="list-unstyled collapse <?php echo open_class($snmp_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="snmp-port.php"><i class="fa fa-fw fa-caret-right"></i> SNMP Enable<?php check(22); ?></a></li>
                        <li><a href="snmp-view-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMP View Config<?php check(23); ?></a></li>
                        <li><a href="snmp-v2-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv1/v2c Config<?php check(24); ?></a></li>
                        <li><a href="snmp-v3-user-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv3 User Config<?php check(25); ?></a></li>
                        <li><a href="snmp-traps.php"><i class="fa fa-fw fa-caret-right"></i> Trap Notifications<?php check(26); ?></a></li>
                    </ul>
                </li>

                <!-- Maintenance -->
                <li>
                    <a href="#maintenance_menu" data-toggle="collapse">
                        <i class="fa fa-fw fa-wrench"></i> Maintenance
                    </a>
                    <ul id="maintenance_menu"
                        class="list-unstyled collapse <?php echo open_class($maintenance_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="configuration.php"><i class="fa fa-fw fa-download"></i> Backup and Export<?php check(28); ?></a></li>
                        <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i> Certificates<?php check(27); ?></a></li>
                        <li><a href="upgrade-firmware.php"><i class="fa fa-upload"></i> Upgrade Firmware<?php check(30); ?></a></li>
                    </ul>
                </li>
            </ul>
        </li>
        <!-- ================================================================= -->
        <!-- Logs / Console / Restart / Manual                                 -->
        <!-- ================================================================= -->
        <li><a href="event-log.php"><i class="fa fa-fw fa-file-alt"></i> Event Log</a></li>
        <li><a href="web-console.php"><i class="fa fa-fw fa-terminal"></i> &nbsp;Linux Console</a></li>

        <li><a href="restart.php"><i class="fa fa-fw fa-power-off"></i> Restart Device<?php check(29); ?></a></li>
        <li>
            <a href="manual.php">
                <i class="fa fa-fw fa-book"></i> User Manual<?php check(38); ?>
            </a>
        </li>
        <li><a href="manual.php?page=faq.html" class="<?php echo $doc_page == 'faq.html' ? 'active' : ''; ?>"><i class="fa fa-question-circle"></i> &nbsp;FAQ</a></li>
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