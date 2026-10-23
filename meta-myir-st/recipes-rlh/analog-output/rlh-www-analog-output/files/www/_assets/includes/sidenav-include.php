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
    '/tunnel-system-pairing.php'            => 25,
    '/network-eth0.php'                     => 26,
    '/network-eth1.php'                     => 27,
    '/network-details.php'                  => 28,
    '/network-hostname.php'                 => 29,
    '/web.php'                              => 30,
    '/access-control.php'                   => 31,
    '/user.php'                             => 32,
    '/radius.php'                           => 33,
    '/date-time.php'                        => 34,
    '/email-notifications.php'              => 35,
    '/modbus-tcp.php'                       => 36,
    '/dnp.php'                              => 37,
    '/snmp-port.php'                        => 38,
    '/snmp-view-config.php'                 => 39,
    '/snmp-v2-config.php'                   => 40,
    '/snmp-v3-user-config.php'              => 41,
    '/snmp-traps.php'                       => 42,
    '/snmp-traps-receiver.php'              => 43,
    '/certificates.php'                     => 44,
    '/configuration.php'                    => 45,
    '/restart.php'                          => 46,
    '/upgrade-firmware.php'                 => 47,
    '/mqtt-broker.php'                      => 48,
    '/mqtt-pub-sub.php'                     => 49,
    '/dds-config.php'                       => 50,
    // '/mqtt-pub.php'                      => 51, // deprecated / removed
    '/mqtt-sub.php'                         => 52,
    '/connection-alarm-config.php'          => 53,
    '/protocol-status.php'                  => 54,
    '/opcua-configuration.php'              => 55,
    '/conditional-logic-engine-config.php'  => 56,
    '/web-console.php'                      => 57,
    '/manual.php'                           => 58,
];

// Dynamic analog output config URL (e.g. analog-output-config.php?ch=1)
// Outputs start from page 13 — so ch=1 → 13, ch=2 → 14, ch=3 → 15, ch=4 → 16
if (preg_match('/analog-output-config\.php\?ch=(\d+)/', $page, $matches)) {
    $current_page = (int)$matches[1] + 12;
}
// Legacy per-channel files (13–16) kept for backward compatibility
elseif ($page == '/analog-output-config-1.php') { $current_page = 13; }
elseif ($page == '/analog-output-config-2.php') { $current_page = 14; }
elseif ($page == '/analog-output-config-3.php') { $current_page = 15; }
elseif ($page == '/analog-output-config-4.php') { $current_page = 16; }
elseif (isset($page_map[$page]))                { $current_page = $page_map[$page]; }

// -----------------------------------------------------------------------------
// Menu-open booleans (declarative — used in the HTML below)
// -----------------------------------------------------------------------------
$relay_group_open = ($current_page >= 13 && $current_page <= 16);
// $config_open      = true; // Configuration group is always open by default
$config_open = ($relay_group_open || $mapping_open || $current_page == 56);
$mapping_open     = in_array($current_page, [25, 50, 52, 55], true);
$monitoring_open  = in_array($current_page, [53, 54], true);

// System keeps itself open for any page > 24, except a few that belong to other groups
$system_open      = ($current_page > 24
                     && !in_array($current_page, [25, 50, 52, 53], true));

$network_open     = in_array($current_page, [26, 27, 28, 29], true);
$web_open         = in_array($current_page, [30, 31, 32, 33], true);
$mqtt_open        = in_array($current_page, [48, 51, 52], true);
$snmp_open        = in_array($current_page, [38, 39, 40, 41, 42, 43], true);
$maintenance_open = in_array($current_page, [44, 45, 46, 47, 57, 58], true);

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
            <ul id="rlh_config"
                class="list-unstyled collapse <?php echo open_class($config_open); ?>"
                data-parent="#accordion"
                style="padding-left: 10px;">

                <!-- Relay Group 1: 1-4 -->
                <li>
                    <a href="#relay_group_1" data-toggle="collapse">
                        <i class="fa fa-fw fa-layer-group"></i> Analog Output 1-4
                    </a>
                    <ul id="relay_group_1"
                        class="list-unstyled collapse <?php echo open_class($relay_group_open); ?>"
                        style="padding-left: 20px;">
                        <?php for ($i = 1; $i <= 4; $i++):
                            $relay_page = $i + 12; // Relay 1 = page 13, Relay 2 = page 14, etc.
                        ?>
                        <li>
                            <a href="analog-output-config.php?ch=<?= $i ?>">
                                Analog Output <?= $i ?><?php check($relay_page); ?>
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
                    <ul id="mapping_config"
                        class="list-unstyled collapse <?php echo open_class($mapping_open); ?>"
                        style="padding-left: 20px;">
                        <li>
                            <a href="tunnel-system-pairing.php">
                                <i class="fa fa-fw fa-network-wired"></i> TCP/TLS Tunnel<?php check(25); ?>
                            </a>
                        </li>
                        <li>
                            <a href="mqtt-sub.php">
                                <i class="fa fa-fw fa-project-diagram"></i> MQTT Sub<?php check(52); ?>
                            </a>
                        </li>
                        <li>
                            <a href="dds-config.php">
                                <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span> DDS Sub<?php check(50); ?>
                            </a>
                        </li>
                        <li>
                            <a href="opcua-configuration.php">
                                <i class="fa fa-fw fa-industry"></i> OPCUA Client<?php check(55); ?>
                            </a>
                        </li>
                    </ul>
                </li>

                <li>
                    <a href="conditional-logic-engine-config.php">
                        <i class="fa fa-fw fa-share-alt"></i> Logic Engine<?php check(56); ?>
                    </a>
                </li>
            </ul>
        </li>

        <!-- ================================================================= -->
        <!-- Monitoring                                                        -->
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
                        <i class="fa fa-fw fa-bell"></i> Connection Alarm<?php check(53); ?>
                    </a>
                </li>
                <li>
                    <a href="protocol-status.php">
                        <i class="fa fa-fw fa-heartbeat"></i> Protocols Status<?php check(54); ?>
                    </a>
                </li>
            </ul>
        </li>

        <!-- ================================================================= -->
        <!-- System                                                            -->
        <!-- ================================================================= -->
        <li>
            <a href="#rlh_admin" data-toggle="collapse">
                <i class="fa fa-fw fa-users-cog"></i> System
            </a>
            <ul id="rlh_admin"
                class="list-unstyled collapse <?php echo open_class($system_open); ?>"
                data-parent="#accordion">

                <!-- Network -->
                <li>
                    <a href="#network_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-network-wired"></i> Network
                    </a>
                    <ul id="network_config"
                        class="list-unstyled collapse <?php echo open_class($network_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="network-details.php"><i class="fa fa-fw fa-caret-right"></i> Details<?php check(28); ?></a></li>
                        <li><a href="network-hostname.php"><i class="fa fa-fw fa-caret-right"></i> Hostname<?php check(29); ?></a></li>
                        <li><a href="network-eth0.php"><i class="fa fa-fw fa-caret-right"></i> Fiber Port<?php check(26); ?></a></li>
                        <li><a href="network-eth1.php"><i class="fa fa-fw fa-caret-right"></i> Copper Port<?php check(27); ?></a></li>
                    </ul>
                </li>

                <!-- Web -->
                <li>
                    <a href="#web_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-globe"></i> Web
                    </a>
                    <ul id="web_config"
                        class="list-unstyled collapse <?php echo open_class($web_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="web.php"><i class="fa fa-fw fa-caret-right"></i> HTTP/HTTPS<?php check(30); ?></a></li>
                        <li><a href="access-control.php"><i class="fa fa-fw fa-caret-right"></i> Access Method<?php check(31); ?></a></li>
                        <li><a href="user.php"><i class="fa fa-fw fa-caret-right"></i> Local User<?php check(32); ?></a></li>
                        <li><a href="radius.php"><i class="fa fa-fw fa-caret-right"></i> Radius Centralized<?php check(33); ?></a></li>
                    </ul>
                </li>

                <!-- Simple System items -->
                <li><a href="date-time.php"><i class="fa fa-fw fa-clock"></i> Date &amp; Time<?php check(34); ?></a></li>
                <li><a href="email-notifications.php"><i class="fa fa-fw fa-envelope"></i> Email Notifications<?php check(35); ?></a></li>
                <li><a href="modbus-tcp.php"><i class="fa fa-fw fa-plug"></i> Modbus TCP<?php check(36); ?></a></li>
                <li><a href="dnp.php"><i class="fa fa-fw fa-bolt"></i> DNP TCP<?php check(37); ?></a></li>

                <!-- MQTT -->
                <li>
                    <a href="#mqtt_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-project-diagram"></i> MQTT
                    </a>
                    <ul id="mqtt_config"
                        class="list-unstyled collapse <?php echo open_class($mqtt_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="mqtt-broker.php"><i class="fa fa-fw fa-caret-right"></i> Broker<?php check(48); ?></a></li>
                        <li><a href="mqtt-sub.php"><i class="fa fa-fw fa-caret-right"></i> Subscriber<?php check(52); ?></a></li>
                    </ul>
                </li>

                <!-- OPC UA / DDS / Logic (flat items) -->
                <li><a href="opcua-configuration.php"><i class="fa fa-fw fa-industry"></i> OPCUA Client<?php check(55); ?></a></li>
                <li>
                    <a href="dds-config.php">
                        <span class="protocol-icon" style="font-size: 1em; display: inline-block; width: 1.25em; text-align: center;">📊</span> DDS Sub<?php check(50); ?>
                    </a>
                </li>
                <li>
                    <a href="conditional-logic-engine-config.php">
                        <i class="fa fa-fw fa-share-alt"></i> Logic Engine<?php check(56); ?>
                    </a>
                </li>

                <!-- SNMP -->
                <li>
                    <a href="#snmp_config" data-toggle="collapse">
                        <i class="fa fa-fw fa-bug"></i> SNMP
                    </a>
                    <ul id="snmp_config"
                        class="list-unstyled collapse <?php echo open_class($snmp_open); ?>"
                        data-parent="#rlh_admin">
                        <li><a href="snmp-port.php"><i class="fa fa-fw fa-caret-right"></i> SNMP Enable<?php check(38); ?></a></li>
                        <li><a href="snmp-view-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMP View Config<?php check(39); ?></a></li>
                        <li><a href="snmp-v2-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv1/v2c Config<?php check(40); ?></a></li>
                        <li><a href="snmp-v3-user-config.php"><i class="fa fa-fw fa-caret-right"></i> SNMPv3 User Config<?php check(41); ?></a></li>
                        <li><a href="snmp-traps.php"><i class="fa fa-fw fa-caret-right"></i> Trap Notifications<?php check(42); ?></a></li>
                        <li><a href="snmp-traps-receiver.php"><i class="fa fa-fw fa-caret-right"></i> Traps Receiver<?php check(43); ?></a></li>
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
                        <li><a href="configuration.php"><i class="fa fa-fw fa-download"></i> Backup and Export<?php check(45); ?></a></li>
                        <li><a href="certificates.php"><i class="fa fa-fw fa-certificate"></i> Certificates<?php check(44); ?></a></li>
                        <li><a href="upgrade-firmware.php"><i class="fa fa-upload"></i> Upgrade Firmware<?php check(47); ?></a></li>
                    </ul>
                </li>
            </ul>
        </li>

        <!-- ================================================================= -->
        <!-- Logs / Console / Manual / Restart                                 -->
        <!-- ================================================================= -->
        <li><a href="event-log.php"><i class="fa fa-fw fa-file-alt"></i> Event Log</a></li>
        <li><a href="web-console.php"><i class="fa fa-fw fa-terminal"></i> Linux Console<?php check(57); ?></a></li>
        <li><a href="restart.php"><i class="fa fa-fw fa-power-off"></i> Restart Device<?php check(46); ?></a></li>
        <li><a href="manual.php"><i class="fa fa-fw fa-book"></i> User Manual<?php check(58); ?></a></li>
        <li><a href="manual.php?page=faq.html"><i class="fa fa-fw fa-question-circle"></i> FAQ</a></li>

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