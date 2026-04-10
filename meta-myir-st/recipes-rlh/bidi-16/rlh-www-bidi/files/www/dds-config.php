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
    die('Failed to connect: ' . mysqli_connect_error());
}

// Fetch config
$query = "SELECT * FROM dds_config WHERE id = 1";
$result = mysqli_query($con, $query);
$row = mysqli_fetch_assoc($result);

// Global
$dds_enable = $row['enable'] ?? 0;
$domain_id = $row['domain_id'] ?? 42;

// Shared DDS
$topic = $row['topic'] ?? 'device/relay/1/state';
$reliability = $row['reliability'] ?? 'RELIABLE';
$durability = $row['durability'] ?? 'TRANSIENT_LOCAL';
$deadline = $row['deadline'] ?? 100;
// $data_type = $row['data_type'] ?? 'boolean';

// Participants
$pub_participant = $row['pub_participant'] ?? 'Publisher1';
$sub_participant = $row['sub_participant'] ?? 'Subscriber1';

// Publisher
// $pub_default_payload = $row['pub_default_payload'] ?? 'false';
$pub_publish_rate = $row['pub_publish_rate'] ?? 1;

// Transport
$transport = $row['transport'] ?? 'RTPS_UDP';

// Helpers
function selected($value, $current) { 
    return $value === $current ? 'selected="selected"' : ''; 
}
$checked = ($dds_enable == 1) ? 'checked="checked"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Data Distribution Service Config</title>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    <div class="content p-4">
        <h2 class="mb-4">DDS ( Data Distribution Service) Configuration</h2>

        <div id="error_message_dds" class="error_message">
            <p><?php echo $_SESSION['error_message_dds'] ?? ''; unset($_SESSION['error_message_dds']); ?></p>
        </div>
        <div id="success_message_dds" class="success_message">
            <p><?php echo $_SESSION['success_message_dds'] ?? ''; unset($_SESSION['success_message_dds']); ?></p>
        </div>

        <div class="mb-4">
            <div class="card-body">
                <form action="_assets/admin/admin-dds.php" method="post">

                    <!-- Enable -->
                    <div class="form-group row mb-3">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" name="dds_enable" value="1" <?php echo $checked; ?>>
                                <label class="form-check-label">Enable DDS</label>
                            </div>
                        </div>
                    </div>

                    <div id="ddsConfig" style="display: <?php echo ($dds_enable ? 'block' : 'none'); ?>;">

                        <!-- Core -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">DDS Core Settings</div>
                            <div class="card-body">

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Domain ID:</label>
                                    <div class="col-sm-10">
                                        <input type="number" class="form-control" name="domain_id" value="<?php echo $domain_id; ?>">
                                    </div>
                                </div>

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Topic:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="topic" value="<?php echo htmlspecialchars($topic); ?>">
                                    </div>
                                </div>
                                <!-- Remove this block entirely -->
                                <!--
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Data Type:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" name="data_type" id="pub_data_type">
                                            <option value="boolean" <?php echo selected('boolean', $data_type); ?>>Boolean</option>
                                            <option value="int" <?php echo selected('int', $data_type); ?>>Integer</option>
                                            <option value="string" <?php echo selected('string', $data_type); ?>>String</option>
                                        </select>
                                    </div>
                                </div>
                                -->

                            </div>
                        </div>
                        <!--
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">QoS Settings</div>
                            <div class="card-body">

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Reliability:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" name="reliability">
                                            <option value="BEST_EFFORT" <?php echo selected('BEST_EFFORT', $reliability); ?>>BEST EFFORT</option>
                                            <option value="RELIABLE" <?php echo selected('RELIABLE', $reliability); ?>>RELIABLE</option>
                                        </select>
                                    </div>
                                </div>

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Durability:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" name="durability">
                                            <option value="VOLATILE" <?php echo selected('VOLATILE', $durability); ?>>VOLATILE</option>
                                            <option value="TRANSIENT_LOCAL" <?php echo selected('TRANSIENT_LOCAL', $durability); ?>>TRANSIENT LOCAL</option>
                                        </select>
                                    </div>
                                </div>

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Deadline (ms):</label>
                                    <div class="col-sm-10">
                                        <input type="number" class="form-control" name="deadline" value="<?php echo $deadline; ?>">
                                    </div>
                                </div>

                            </div>
                        </div>
                        -->

                        <!-- Participants -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">Participants</div>
                            <div class="card-body">

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Publisher:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="pub_participant" value="<?php echo htmlspecialchars($pub_participant); ?>">
                                    </div>
                                </div>

                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Subscriber:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="sub_participant" value="<?php echo htmlspecialchars($sub_participant); ?>">
                                    </div>
                                </div>

                            </div>
                        </div>

                        <!-- Publisher -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">Publisher Settings</div>
                            <div class="card-body">
                                <!--
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Default Payload:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="pub_default_payload" id="pub_default_payload" value="<?php echo htmlspecialchars($pub_default_payload); ?>">
                                        <small class="form-text text-muted payload-hint" id="payload_hint"></small>
                                    </div>
                                </div>
                                -->
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Publish Rate (Hz):</label>
                                    <div class="col-sm-10">
                                        <input type="number" class="form-control" name="pub_publish_rate" value="<?php echo $pub_publish_rate; ?>">
                                    </div>
                                </div>

                            </div>
                        </div>

                        <!-- Transport -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">Transport</div>
                            <div class="card-body">
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Protocol:</label>
                                    <div class="col-sm-10">
                                        <select class="form-control default_select" id="transport" name="transport">
                                            <option value="RTPS_UDP" <?php echo selected('RTPS_UDP', $transport); ?>>RTPS (UDP)</option>
                                            <option value="RTPS_SECURE" <?php echo selected('RTPS_SECURE', $transport); ?>>RTPS + Security</option>
                                            <!--
                                            <option value="TCP" <?php echo selected('TCP', $transport); ?>>TCP</option>
                                            <option value="TCP_TLS" <?php echo selected('TCP_TLS', $transport); ?>>TCP + TLS</option>
                                            -->
                                        </select>
                                        <div id="tls_msg" class="alert alert-info mt-2" style="display:none;">
                                            TLS selected: ensure certificates are configured properly.
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>

                    </div>

                    <div class="card-footer bg-white">
                        <button type="submit" name="submit" class="btn btn-primary btn-lg">Save</button>
                    </div>

                </form>
            </div>
        </div>
    </div>
</div>

<script>
const enableCheckbox = document.querySelector('[name="dds_enable"]');
const configDiv = document.getElementById('ddsConfig');
const transportSelect = document.getElementById('transport');
const tlsMsgDiv = document.getElementById('tls_msg');

enableCheckbox.addEventListener('change', () => {
    configDiv.style.display = enableCheckbox.checked ? 'block' : 'none';
});

function updateTransportInfo() {
    tlsMsgDiv.style.display = (transportSelect.value === 'TCP_TLS') ? 'block' : 'none';
}
transportSelect.addEventListener('change', updateTransportInfo);
updateTransportInfo();
</script>

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>