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

// ---------------------------------------------------------------------------
// Certificate flags — hardcoded (no longer read from the `certificate` table)
//
// Set each value to 1 (checkbox pre-checked) or 0 (unchecked).
// These only control the initial UI state of the checkboxes on this page.
// The Generate / Upload / Delete handlers must be updated separately if they
// still consult the DB for the same flags.
//
// Key names:
//   https         -> HTTPS (Server)
//   pairing       -> Pairing TLS (Input + Output)
//   dnp           -> DNP TLS (Outstation/Server)
//   radius        -> Web Access By Radius Client
//   wpa           -> 802.1x Supplicant (Client)
//   mqtt_pub      -> MQTT Publisher
//   mqtt_sub      -> MQTT Subscriber
//   broker        -> MQTT Broker
//   dds_pub       -> DDS Publisher
//   dds_sub       -> DDS Subscriber
//   opcua_client  -> OPC UA Client
//   opcua_server  -> OPC UA Server
// ---------------------------------------------------------------------------

$cert_flags_generate = [
    'https'        => 0,
    'pairing'      => 0,
    'dnp'          => 0,
    'radius'       => 0,
    'wpa'          => 0,
    'mqtt_pub'     => 0,
    'mqtt_sub'     => 0,
    'broker'       => 0,
    'dds_pub'      => 0,
    'dds_sub'      => 0,
    'opcua_client' => 0,
    'opcua_server' => 0,
];

$cert_flags_upload = [
    'https'        => 0,
    'pairing'      => 0,
    'dnp'          => 0,
    'radius'       => 0,
    'wpa'          => 0,
    'mqtt_pub'     => 0,
    'mqtt_sub'     => 0,
    'broker'       => 0,
    'dds_pub'      => 0,
    'dds_sub'      => 0,
    'opcua_client' => 0,
    'opcua_server' => 0,
];

$cert_flags_delete = [
    'https'        => 0,
    'pairing'      => 0,
    'dnp'          => 0,
    'radius'       => 0,
    'wpa'          => 0,
    'mqtt_pub'     => 0,
    'mqtt_sub'     => 0,
    'broker'       => 0,
    'dds_pub'      => 0,
    'dds_sub'      => 0,
    'opcua_client' => 0,
    'opcua_server' => 0,
];

// Helper: build the checked="checked" attribute for a given flag
function checked_attr(array $flags, string $key): string {
    return (!empty($flags[$key])) ? 'checked="checked"' : '';
}

/* Build checked="checked" strings — Generate */
$checked_g_https        = checked_attr($cert_flags_generate, 'https');
$checked_g_pairing      = checked_attr($cert_flags_generate, 'pairing');
$checked_g_dnp          = checked_attr($cert_flags_generate, 'dnp');
$checked_g_radius       = checked_attr($cert_flags_generate, 'radius');
$checked_g_wpa          = checked_attr($cert_flags_generate, 'wpa');
$checked_g_mqtt_pub     = checked_attr($cert_flags_generate, 'mqtt_pub');
$checked_g_mqtt_sub     = checked_attr($cert_flags_generate, 'mqtt_sub');
$checked_g_broker       = checked_attr($cert_flags_generate, 'broker');
$checked_g_dds_pub      = checked_attr($cert_flags_generate, 'dds_pub');
$checked_g_dds_sub      = checked_attr($cert_flags_generate, 'dds_sub');
$checked_g_opcua_client = checked_attr($cert_flags_generate, 'opcua_client');
$checked_g_opcua_server = checked_attr($cert_flags_generate, 'opcua_server');

/* Build checked="checked" strings — Upload */
$checked_u_https        = checked_attr($cert_flags_upload, 'https');
$checked_u_pairing      = checked_attr($cert_flags_upload, 'pairing');
$checked_u_dnp          = checked_attr($cert_flags_upload, 'dnp');
$checked_u_radius       = checked_attr($cert_flags_upload, 'radius');
$checked_u_wpa          = checked_attr($cert_flags_upload, 'wpa');
$checked_u_mqtt_pub     = checked_attr($cert_flags_upload, 'mqtt_pub');
$checked_u_mqtt_sub     = checked_attr($cert_flags_upload, 'mqtt_sub');
$checked_u_broker       = checked_attr($cert_flags_upload, 'broker');
$checked_u_dds_pub      = checked_attr($cert_flags_upload, 'dds_pub');
$checked_u_dds_sub      = checked_attr($cert_flags_upload, 'dds_sub');
$checked_u_opcua_client = checked_attr($cert_flags_upload, 'opcua_client');
$checked_u_opcua_server = checked_attr($cert_flags_upload, 'opcua_server');

/* Build checked="checked" strings — Delete */
$checked_d_https        = checked_attr($cert_flags_delete, 'https');
$checked_d_pairing      = checked_attr($cert_flags_delete, 'pairing');
$checked_d_dnp          = checked_attr($cert_flags_delete, 'dnp');
$checked_d_radius       = checked_attr($cert_flags_delete, 'radius');
$checked_d_wpa          = checked_attr($cert_flags_delete, 'wpa');
$checked_d_mqtt_pub     = checked_attr($cert_flags_delete, 'mqtt_pub');
$checked_d_mqtt_sub     = checked_attr($cert_flags_delete, 'mqtt_sub');
$checked_d_broker       = checked_attr($cert_flags_delete, 'broker');
$checked_d_dds_pub      = checked_attr($cert_flags_delete, 'dds_pub');
$checked_d_dds_sub      = checked_attr($cert_flags_delete, 'dds_sub');
$checked_d_opcua_client = checked_attr($cert_flags_delete, 'opcua_client');
$checked_d_opcua_server = checked_attr($cert_flags_delete, 'opcua_server');
?>

<?php require '_assets/includes/head-include.php'; ?>

<script>
    function showPopup(message) { alert(message); }

    function submitForm(form) {
        var formData = new FormData(form);
        var xhr = new XMLHttpRequest();
        xhr.open("POST", form.action, true);
        xhr.onload = function () {
            if (xhr.status === 200) {
                var response = JSON.parse(xhr.responseText);
                if (response.message) {
                    showPopup(response.message);
                } else {
                    response.forEach(function (item) {
                        showPopup("File " + item.filename + ": " + item.message);
                    });
                }
            } else {
                showPopup("Upload failed. Server error.");
            }
        };
        xhr.onerror = function () { showPopup("Upload failed. Network error."); };
        xhr.send(formData);
        return false;
    }

    function submitSelfForm(form) {
        var formData = new FormData(form);
        var xhr = new XMLHttpRequest();
        xhr.open("POST", form.action, true);
        xhr.onload = function () {
            if (xhr.status === 200) {
                var response = JSON.parse(xhr.responseText);
                showPopup(response.message);
            } else {
                showPopup("Self-signed certificate failed to generate. Server error.");
            }
        };
        xhr.onerror = function () { showPopup("Self-signed certificate failed to generate. Network error."); };
        xhr.send(formData);
        return false;
    }

    function submitDeleteForm(form) {
        var formData = new FormData(form);
        var xhr = new XMLHttpRequest();
        xhr.open("POST", form.action, true);
        xhr.onload = function () {
            if (xhr.status === 200) {
                var response = JSON.parse(xhr.responseText);
                showPopup(response.message);
            } else {
                showPopup("Request to delete certificate failed. Server error.");
            }
        };
        xhr.onerror = function () { showPopup("Request to delete certificate failed. Server error."); };
        xhr.send(formData);
        return false;
    }

    function checkMqttGenerate() {
        var mp = document.getElementById('mqtt_pub_g');
        var ms = document.getElementById('mqtt_sub_g');
        var br = document.getElementById('broker_g');
        var n  = document.getElementById('mqttNoteGenerate');
        if (n) n.style.display =
            (mp && mp.checked) || (ms && ms.checked) || (br && br.checked) ? 'block' : 'none';
    }
    function checkMqttUpload() {
        var mp = document.getElementById('mqtt_pub_u');
        var ms = document.getElementById('mqtt_sub_u');
        var br = document.getElementById('broker_u');
        var n  = document.getElementById('mqttNoteUpload');
        if (n) n.style.display =
            (mp && mp.checked) || (ms && ms.checked) || (br && br.checked) ? 'block' : 'none';
    }
    function checkMqttDelete() {
        var mp = document.getElementById('mqtt_pub_d');
        var ms = document.getElementById('mqtt_sub_d');
        var br = document.getElementById('broker_d');
        var n  = document.getElementById('mqttNoteDelete');
        if (n) n.style.display =
            (mp && mp.checked) || (ms && ms.checked) || (br && br.checked) ? 'block' : 'none';
    }

    document.addEventListener('DOMContentLoaded', function () {
        var cf = document.getElementById('cert_file');
        if (cf) {
            cf.addEventListener('change', function () {
                var fileList = document.getElementById('fileList');
                fileList.innerHTML = '';
                Array.from(this.files).forEach(function (file) {
                    var d = document.createElement('div');
                    d.textContent = file.name;
                    fileList.appendChild(d);
                });
            });
        }
        ['mqtt_pub_g','mqtt_sub_g','broker_g'].forEach(function(id){
            var el = document.getElementById(id);
            if (el) el.addEventListener('change', checkMqttGenerate);
        });
        ['mqtt_pub_u','mqtt_sub_u','broker_u'].forEach(function(id){
            var el = document.getElementById(id);
            if (el) el.addEventListener('change', checkMqttUpload);
        });
        ['mqtt_pub_d','mqtt_sub_d','broker_d'].forEach(function(id){
            var el = document.getElementById(id);
            if (el) el.addEventListener('change', checkMqttDelete);
        });
        checkMqttGenerate();
        checkMqttUpload();
        checkMqttDelete();
    });
</script>

<?php
function checkCertificates($paths, $message) {
    foreach ($paths as $path) {
        if (!file_exists($path)) {
            return "<span style='color: red;'>⚠️ $message are not present</span>";
        }
    }
    return "<span style='color: green;'>✅ $message are present</span>";
}

function checkOpcuaServerTrustlist() {
    $dir = '/etc/ssl/opcua/certs/server/trustlist/';
    if (!is_dir($dir) || !is_readable($dir)) {
        return "<span style='color: red;'>⚠️ OPC UA Server trustlist directory not accessible</span>";
    }
    $ders = glob($dir . '*.der');
    if (empty($ders)) {
        return "<span style='color: red;'>⚠️ OPC UA Server trustlist has no valid .der certificates</span>";
    }
    $valid = 0;
    foreach ($ders as $f) {
        if (is_file($f) && is_readable($f) && filesize($f) > 0) $valid++;
    }
    return $valid > 0
        ? "<span style='color: green;'>✅ OPC UA Server trustlist has {$valid} valid .der certificate(s)</span>"
        : "<span style='color: red;'>⚠️ OPC UA Server trustlist has no valid .der certificates</span>";
}

/* ---- Combined Pairing: INPUT + OUTPUT share one cert set ---- */
$pairing_presence = checkCertificates(
    [
        '/etc/ssl/input/certs/client.crt',
        '/etc/ssl/input/certs/client.key',
        '/etc/ssl/input/certs/ca.crt',
        '/etc/ssl/output/certs/server.crt',
        '/etc/ssl/output/certs/server.key',
        '/etc/ssl/output/certs/ca.crt'
    ],
    'Pairing (Input + Output) certificates'
);

$https_presence = checkCertificates(
    ['/etc/nginx/certs/ca.crt', '/etc/nginx/certs/server.crt', '/etc/nginx/certs/server.key'],
    'HTTPS server certificates'
);

$dnp_presence = checkCertificates(
    ['/etc/ssl/dnp/certs/ca.crt', '/etc/ssl/dnp/certs/server.crt', '/etc/ssl/dnp/certs/server.key'],
    'DNP Outstation (server) certificates'
);

$radius_presence = checkCertificates(
    ['/etc/ssl/radius/certs/ca.crt', '/etc/ssl/radius/certs/client.crt', '/etc/ssl/radius/certs/client.key'],
    'Radius Client certificates'
);

$wpa_presence_client = checkCertificates(
    ['/etc/ssl/supplicant/certs/client.crt', '/etc/ssl/supplicant/certs/client.key', '/etc/ssl/supplicant/certs/ca.crt'],
    '802.1x Supplicant certificates'
);

$mqtt_sub_ca_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/sub/ca.crt'],
    'MQTT Subscriber CA certificate'
);

$mqtt_pub_ca_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/pub/ca.crt'],
    'MQTT Publisher CA certificate'
);

$mqtt_broker_presence = checkCertificates(
    ['/etc/ssl/mqtt/certs/broker/broker-server.crt', '/etc/ssl/mqtt/certs/broker/server.key', '/etc/ssl/mqtt/certs/broker/ca.crt'],
    'MQTT Broker certificates'
);

$dds_pub_presence = checkCertificates(
    [
        '/etc/ssl/dds/certs/pub/identity_ca_cert.pem',
        '/etc/ssl/dds/certs/pub/permissions_ca_cert.pem',
        '/etc/ssl/dds/certs/pub/publisher_part_cert.pem',
        '/etc/ssl/dds/certs/pub/publisher_part_private_key.pem',
        '/etc/ssl/dds/certs/pub/governance_signed.p7s',
        '/etc/ssl/dds/certs/pub/permissions_publisher_signed.p7s'
    ],
    'DDS Publisher artifacts'
);

$dds_sub_presence = checkCertificates(
    [
        '/etc/ssl/dds/certs/sub/identity_ca_cert.pem',
        '/etc/ssl/dds/certs/sub/permissions_ca_cert.pem',
        '/etc/ssl/dds/certs/sub/subscriber_part_cert.pem',
        '/etc/ssl/dds/certs/sub/subscriber_part_private_key.pem',
        '/etc/ssl/dds/certs/sub/governance_signed.p7s',
        '/etc/ssl/dds/certs/sub/permissions_subscriber_signed.p7s'
    ],
    'DDS Subscriber artifacts'
);

$opcua_server_presence = checkCertificates(
    [
       '/etc/ssl/opcua/certs/server/server_cert.der', 
       '/etc/ssl/opcua/certs/server/server_key.der'
    ],
    'OPC UA Server certificates (server_cert.der / server_key.der)'
);

$opcua_client_presence = checkCertificates(
    [
        '/etc/ssl/opcua/certs/client/client_cert.der', 
        '/etc/ssl/opcua/certs/client/client_key.der'
    ],
    'OPC UA Client certificates (client_cert.der / client_key.der)'
);

$opcua_client_trustlist_presence = checkCertificates(
    ['/etc/ssl/opcua/certs/client/trustlist/server_cert.der'], 
    'OPCUA Client Trustlist: server_cert.der'
);

$opcua_server_trustlist_presence = checkOpcuaServerTrustlist();
?>

    <title>Certs Management</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Certs Management
                <a href="manual.php?page=certificate.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>

            <div id="success_message" class="success_message">
                <p><?php
                    $m = $_SESSION['success_message_self'] ?? '';
                    echo $m;
                    unset($_SESSION['success_message_self']);
                ?></p>
            </div>
            <div id="success_message_upload" class="success_message">
                <p><?php
                    $m = $_SESSION['success_message_upload'] ?? '';
                    echo $m;
                    unset($_SESSION['success_message_upload']);
                ?></p>
            </div>

            <!-- ==================== STATUS ==================== -->
            <div class="card mb-4 p-3">
                <h3 class="font-weight-bold">Certificate Files Status:</h3>
                <ul class="list-unstyled ml-3">
                    <li><?php echo $https_presence; ?></li>
                    <li><?php echo $pairing_presence; ?></li>
                    <li><?php echo $dnp_presence; ?></li>
                    <li><?php echo $radius_presence; ?></li>
                    <li><?php echo $wpa_presence_client; ?></li>
                    <li><?php echo $mqtt_pub_ca_presence; ?></li>
                    <li><?php echo $mqtt_sub_ca_presence; ?></li>
                    <li><?php echo $mqtt_broker_presence; ?></li>
                    <li><?php echo $dds_pub_presence; ?></li>
                    <li><?php echo $dds_sub_presence; ?></li>
                    <li><?php echo $opcua_server_presence; ?></li>
                    <li><?php echo $opcua_server_trustlist_presence; ?></li>
                    <li><?php echo $opcua_client_presence; ?></li>
                    <li><?php echo $opcua_client_trustlist_presence; ?></li>
                </ul>
            </div>

            <!-- ==================== DOWNLOAD ==================== -->
            <div class="card mb-4 top_margin">
                <div><b><h3>Download Certificates</h3></b></div>
                <div class="card-footer bg-white">
                    <form method="post" action="_assets/admin/admin-download-certs.php">
                        <div>
                            <button type="submit" class="btn btn-primary btn-lg">Download</button>
                        </div>
                    </form>
                </div>
            </div>

            <!-- ==================== GENERATE ==================== -->
            <div class="card mb-4 top_margin">
                <div><b><h3>Self-signed Certificate Generate</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-self-signed.php" method="post"
                          onsubmit="return submitSelfForm(this);">

                        <div>
                            <input type="submit" class="btn btn-primary btn-lg" value="Generate" name="selfgenerate">
                        </div>
                        <br>

                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server_g" name="https_server" <?php echo $checked_g_https; ?>>
                            <label class="form-check-label" for="https_server_g">HTTPS (Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="pairing_g" name="input_tls_client" <?php echo $checked_g_pairing; ?>>
                            <label class="form-check-label" for="pairing_g">
                                Pairing TLS — <em>applies to both INPUT and OUTPUT channels</em>
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server_g" name="dnp_tls_server" <?php echo $checked_g_dnp; ?>>
                            <label class="form-check-label" for="dnp_tls_server_g">DNP TLS (Outstation/Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client_g" name="radius_auth_client" <?php echo $checked_g_radius; ?>>
                            <label class="form-check-label" for="radius_auth_client_g">Web Access By Radius Client</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant_g" name="wpa_supplicant" <?php echo $checked_g_wpa; ?>>
                            <label class="form-check-label" for="wpa_supplicant_g">802.1x Supplicant (Client)</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_pub_g" name="mqtt_pub" <?php echo $checked_g_mqtt_pub; ?>>
                            <label class="form-check-label" for="mqtt_pub_g">MQTT Publisher (ca.crt)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_sub_g" name="mqtt_sub" <?php echo $checked_g_mqtt_sub; ?>>
                            <label class="form-check-label" for="mqtt_sub_g">MQTT Subscriber (ca.crt)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker_g" name="broker" <?php echo $checked_g_broker; ?>>
                            <label class="form-check-label" for="broker_g">MQTT Broker (Server &amp; ca.crt)</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub_g" name="dds_pub" <?php echo $checked_g_dds_pub; ?>>
                            <label class="form-check-label" for="dds_pub_g">DDS Publisher</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_sub_g" name="dds_sub" <?php echo $checked_g_dds_sub; ?>>
                            <label class="form-check-label" for="dds_sub_g">DDS Subscriber</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server_g" name="opcua_server" <?php echo $checked_g_opcua_server; ?>>
                            <label class="form-check-label" for="opcua_server_g">
                                OPC UA Server (server_cert.der / server_key.der)
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_client_g" name="opcua_client" <?php echo $checked_g_opcua_client; ?>>
                            <label class="form-check-label" for="opcua_client_g">
                                OPC UA Client (client_cert.der / client_key.der)
                            </label>
                        </div>

                        <br>
                        <div id="mqttNoteGenerate" class="alert alert-info alert-dismissible"
                             style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong>
                            MQTT Publisher, MQTT Subscriber and MQTT Broker share the same CA certificate
                            (<code>ca.crt</code>). Generating the CA for one will update it for the others.
                            <button type="button" class="close" data-dismiss="alert"><span>&times;</span></button>
                        </div>
                        <div class="alert alert-warning alert-dismissible" style="max-width: 800px;">
                            Generating a new self-signed set will <strong>replace</strong> the existing
                            certificates. It may take a few seconds.
                            <button type="button" class="close" data-dismiss="alert"><span>&times;</span></button>
                        </div>
                    </form>
                </div>
            </div>

            <!-- ==================== UPLOAD ==================== -->
            <div class="card mb-4 top_margin">
                <div><b><h3>Certificate File Upload</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-upload-cert.php" method="post"
                          enctype="multipart/form-data" onsubmit="return submitForm(this);">

                        <input type="file" name="cert_file[]" id="cert_file"
                               accept=".p7s,.xml,.crt,.key,.pem,.smime,.der" multiple>
                        <div id="fileList"></div>

                        <div class="top_margin">
                            <input type="submit" class="btn btn-primary btn-lg" value="Upload" name="uploadgenerate">
                        </div>
                        <br>

                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server_u" name="https_server1" <?php echo $checked_u_https; ?>>
                            <label class="form-check-label" for="https_server_u">HTTPS (Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="pairing_u" name="input_tls_client1" <?php echo $checked_u_pairing; ?>>
                            <label class="form-check-label" for="pairing_u">
                                Pairing TLS — <em>applies to both INPUT and OUTPUT channels</em>
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server_u" name="dnp_tls_server1" <?php echo $checked_u_dnp; ?>>
                            <label class="form-check-label" for="dnp_tls_server_u">DNP TLS (Outstation/Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client_u" name="radius_auth_client1" <?php echo $checked_u_radius; ?>>
                            <label class="form-check-label" for="radius_auth_client_u">Web Access By Radius Client</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant_u" name="wpa_supplicant1" <?php echo $checked_u_wpa; ?>>
                            <label class="form-check-label" for="wpa_supplicant_u">802.1x Supplicant (Client)</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_pub_u" name="mqtt_pub1" <?php echo $checked_u_mqtt_pub; ?>>
                            <label class="form-check-label" for="mqtt_pub_u">MQTT Publisher (ca.crt)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_sub_u" name="mqtt_sub1" <?php echo $checked_u_mqtt_sub; ?>>
                            <label class="form-check-label" for="mqtt_sub_u">MQTT Subscriber (ca.crt)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker_u" name="broker1" <?php echo $checked_u_broker; ?>>
                            <label class="form-check-label" for="broker_u">MQTT Broker (Server &amp; ca.crt)</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub_u" name="dds_pub1" <?php echo $checked_u_dds_pub; ?>>
                            <label class="form-check-label" for="dds_pub_u">DDS Publisher</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_sub_u" name="dds_sub1" <?php echo $checked_u_dds_sub; ?>>
                            <label class="form-check-label" for="dds_sub_u">DDS Subscriber</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server_u" name="opcua_server1" <?php echo $checked_u_opcua_server; ?>>
                            <label class="form-check-label" for="opcua_server_u">OPC UA Server</label>
                            <small class="text-muted d-block ml-4">
                                <i class="fas fa-info-circle"></i> Upload <code>client_*.der</code>
                                files to the trustlist directory
                            </small>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_client_u" name="opcua_client1" <?php echo $checked_u_opcua_client; ?>>
                            <label class="form-check-label" for="opcua_client_u">OPC UA Client</label>
                        </div>

                        <br>
                        <div id="mqttNoteUpload" class="alert alert-info alert-dismissible"
                             style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong>
                            MQTT Publisher, MQTT Subscriber and MQTT Broker share the same CA
                            (<code>ca.crt</code>). Uploading one will affect the others.
                            <button type="button" class="close" data-dismiss="alert"><span>&times;</span></button>
                        </div>
                        <div class="alert alert-warning alert-dismissible" style="max-width: 800px;">
                            <strong>Allowed file names:</strong>
                            <ul class="mb-0 mt-2">
                                <li><strong>Certificate/Key:</strong> ca.key, ca.crt, server.key, server.crt, client.key, client.crt</li>
                                <li><strong>PEM:</strong> ca.pem, client.pem, server.pem</li>
                                <li><strong>DER (OPC UA):</strong> client_*.der, server_cert.der, server_key.der</li>
                                <li><strong>DDS (OpenDDS Security):</strong>
                                    <ul>
                                        <li> identity_ca_cert.pem, permissions_ca_cert.pem  </li>
                                        <li> publisher_part_cert.pem, publisher_part_private_key.pem  </li>
                                        <li> subscriber_part_cert.pem, subscriber_part_private_key.pem </li>
                                        <li> governance_signed.p7s </li>
                                        <li> permissions_publisher_signed.p7s </li>
                                        <li> permissions_subscriber_signed.p7s </li>
                                    </ul>
                                </li>
                            </ul>
                            After uploading, the previous files will be replaced.
                            <button type="button" class="close" data-dismiss="alert"><span>&times;</span></button>
                        </div>
                    </form>
                    <br>
                </div>
            </div>

            <!-- ==================== DELETE ==================== -->
            <div class="card mb-4 top_margin">
                <div><b><h3>Certificate Files Delete</h3></b></div>
                <div class="card-footer bg-white">
                    <form action="_assets/admin/admin-delete-certs.php" method="post"
                          onsubmit="return submitDeleteForm(this);">
                        <div class="top_margin">
                            <input type="submit" class="btn btn-primary btn-lg" value="Delete" name="deletecerts">
                        </div>
                        <br>

                        <div class="col-sm-10">
                            <input type="checkbox" id="https_server_d" name="https_server2" <?php echo $checked_d_https; ?>>
                            <label class="form-check-label" for="https_server_d">HTTPS (Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="pairing_d" name="input_tls_client2" <?php echo $checked_d_pairing; ?>>
                            <label class="form-check-label" for="pairing_d">
                                Pairing TLS — <em>applies to both INPUT and OUTPUT channels</em>
                            </label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dnp_tls_server_d" name="dnp_tls_server2" <?php echo $checked_d_dnp; ?>>
                            <label class="form-check-label" for="dnp_tls_server_d">DNP TLS (Outstation/Server)</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="radius_auth_client_d" name="radius_auth_client2" <?php echo $checked_d_radius; ?>>
                            <label class="form-check-label" for="radius_auth_client_d">Web Access By Radius Client</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="wpa_supplicant_d" name="wpa_supplicant2" <?php echo $checked_d_wpa; ?>>
                            <label class="form-check-label" for="wpa_supplicant_d">802.1x Supplicant (Client)</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_pub_d" name="mqtt_pub2" <?php echo $checked_d_mqtt_pub; ?>>
                            <label class="form-check-label" for="mqtt_pub_d">MQTT Publisher</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="mqtt_sub_d" name="mqtt_sub2" <?php echo $checked_d_mqtt_sub; ?>>
                            <label class="form-check-label" for="mqtt_sub_d">MQTT Subscriber</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="broker_d" name="broker2" <?php echo $checked_d_broker; ?>>
                            <label class="form-check-label" for="broker_d">MQTT Broker</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_pub_d" name="dds_pub2" <?php echo $checked_d_dds_pub; ?>>
                            <label class="form-check-label" for="dds_pub_d">DDS Publisher</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="dds_sub_d" name="dds_sub2" <?php echo $checked_d_dds_sub; ?>>
                            <label class="form-check-label" for="dds_sub_d">DDS Subscriber</label>
                        </div>

                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_server_d" name="opcua_server2" <?php echo $checked_d_opcua_server; ?>>
                            <label class="form-check-label" for="opcua_server_d">OPC UA Server</label>
                        </div>
                        <div class="col-sm-10">
                            <input type="checkbox" id="opcua_client_d" name="opcua_client2" <?php echo $checked_d_opcua_client; ?>>
                            <label class="form-check-label" for="opcua_client_d">OPC UA Client</label>
                        </div>

                        <br>
                        <div id="mqttNoteDelete" class="alert alert-info alert-dismissible"
                             style="max-width: 800px; display: none;">
                            <strong><i class="fas fa-info-circle"></i> MQTT Note:</strong>
                            MQTT Publisher, MQTT Subscriber and MQTT Broker share the same CA.
                            Deleting it for one will remove it for all three.
                            <button type="button" class="close" data-dismiss="alert"><span>&times;</span></button>
                        </div>
                    </form>
                </div>
            </div>

            <?php require '_assets/includes/success-failure-modal-include.php'; ?>
        </div>
    </div>

<?php require '_assets/includes/foot-include.php'; ?>