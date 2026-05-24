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
$topic = $row['topic'] ?? 'device/relay/1/state';
$pub_participant = $row['pub_participant'] ?? 'Publisher1';
$sub_participant = $row['sub_participant'] ?? 'Subscriber1';
$pub_publish_rate = $row['pub_publish_rate'] ?? 1;
$transport = $row['transport'] ?? 'RTPS_UDP';

// Get online publisher count for badge
$publisher_count_query = "SELECT COUNT(*) as count FROM dds_publisher_status WHERE status = 'online'";
$publisher_count_result = mysqli_query($con, $publisher_count_query);
$publisher_count = mysqli_fetch_assoc($publisher_count_result)['count'] ?? 0;

// Function to check if DDS security certificates exist
function checkDDSSecurityCerts() {
    $publisher_certs = [
        '/etc/ssl/dds/certs/identity_ca_cert.pem',
        '/etc/ssl/dds/certs/permissions_ca_cert.pem',
        '/etc/ssl/dds/certs/publisher_part_cert.pem',
        '/etc/ssl/dds/certs/publisher_part_private_key.pem',
        '/etc/ssl/dds/certs/governance_signed.p7s',
        '/etc/ssl/dds/certs/permissions_publisher_signed.p7s'
    ];
    
    $subscriber_certs = [
        '/etc/ssl/dds/certs/identity_ca_cert.pem',
        '/etc/ssl/dds/certs/permissions_ca_cert.pem',
        '/etc/ssl/dds/certs/subscriber_part_cert.pem',
        '/etc/ssl/dds/certs/subscriber_part_private_key.pem',
        '/etc/ssl/dds/certs/governance_signed.p7s',
        '/etc/ssl/dds/certs/permissions_subscriber_signed.p7s'
    ];
    
    $missing_publisher = [];
    $missing_subscriber = [];
    
    foreach ($publisher_certs as $cert) {
        if (!file_exists($cert)) {
            $missing_publisher[] = basename($cert);
        }
    }
    
    foreach ($subscriber_certs as $cert) {
        if (!file_exists($cert)) {
            $missing_subscriber[] = basename($cert);
        }
    }
    
    return [
        'publisher_missing' => $missing_publisher,
        'subscriber_missing' => $missing_subscriber,
        'all_present' => (empty($missing_publisher) && empty($missing_subscriber))
    ];
}

// Check security certs status
$security_certs_status = checkDDSSecurityCerts();

function selected($value, $current) { 
    return $value === $current ? 'selected="selected"' : ''; 
}
$checked = ($dds_enable == 1) ? 'checked="checked"' : '';
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>DDS Configuration - Publisher & Subscriber</title>
<style>
.info-box {
    background: #e7f3ff;
    border-left: 4px solid #2196F3;
    padding: 15px;
    margin-bottom: 20px;
    border-radius: 4px;
}
.code-block {
    background: #f4f4f4;
    border: 1px solid #ddd;
    border-radius: 4px;
    padding: 10px;
    font-family: monospace;
    font-size: 13px;
    overflow-x: auto;
    margin: 10px 0;
}
.btn-link {
    padding: 0;
    color: #007bff;
    text-decoration: none;
}
.btn-link:hover {
    text-decoration: underline;
}
.status-badge {
    display: inline-block;
    background-color: #28a745;
    color: white;
    border-radius: 50%;
    width: 20px;
    height: 20px;
    text-align: center;
    font-size: 12px;
    line-height: 20px;
    margin-left: 5px;
}
.status-badge.offline {
    background-color: #dc3545;
}
.warning-box {
    background: #fff3cd;
    border-left: 4px solid #ffc107;
    padding: 12px;
    margin: 10px 0;
    border-radius: 4px;
}
.security-error-box {
    background: #f8d7da;
    border-left: 4px solid #dc3545;
    padding: 15px;
    margin: 10px 0;
    border-radius: 4px;
    color: #721c24;
}
.security-success-box {
    background: #d4edda;
    border-left: 4px solid #28a745;
    padding: 15px;
    margin: 10px 0;
    border-radius: 4px;
    color: #155724;
}
.cert-check-list {
    margin: 10px 0 0 20px;
    padding-left: 0;
}
.cert-check-list li {
    list-style: none;
    margin: 3px 0;
}
.cert-present {
    color: #28a745;
}
.cert-missing {
    color: #dc3545;
}
</style>
</head>
<body class="bg-light">
<?php require '_assets/includes/topnav-include.php'; ?>
<div class="d-flex">
    <?php require '_assets/includes/sidenav-include.php'; ?>
    <div class="content p-4">
        <div class="d-flex justify-content-between align-items-center mb-4">
            <h2 class="mb-0">DDS (Data Distribution Service) Configuration</h2>
        </div>
        
        <!-- Add this near the top of your page, after the <h2> tag -->
        <div class="alert alert-info alert-dismissible fade show" role="alert" style="border-left: 4px solid #17a2b8;">
            <strong><i class="fas fa-info-circle"></i> DDS Implementation:</strong> 
            This system uses <strong>OpenDDS DCPS (Data-Centric Publish-Subscribe)</strong> only.
            <ul class="mb-0 mt-2">
                <li>
                    <strong>Using:</strong> DomainParticipant, Topic, Publisher, Subscriber, and all other QoS settings and entity configurations use DDS defaults (e.g., volatile durability, reliable communication, and automatic resource limits).
                </li>
                <li><strong>Transport:</strong> RTPS_UDP (default), RTPS_SECURE (encrypted)</li>
            </ul>
            <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                <span aria-hidden="true">&times;</span>
            </button>
        </div>
        
        <div id="error_message_dds" class="error_message">
            <p><?php echo $_SESSION['error_message_dds'] ?? ''; unset($_SESSION['error_message_dds']); ?></p>
        </div>
        <div id="success_message_dds" class="success_message">
            <p><?php echo $_SESSION['success_message_dds'] ?? ''; unset($_SESSION['success_message_dds']); ?></p>
        </div>

        <div class="mb-4">
            <div class="card-body">
                <form action="_assets/admin/admin-dds.php" method="post">
                    
                    <!-- Enable Toggle - KEPT VISIBLE -->
                    <div class="form-group row mb-3">
                        <div class="col-sm-2"></div>
                        <div class="col-sm-10">
                            <div class="form-check">
                                <input class="form-check-input" type="checkbox" name="dds_enable" value="1" id="dds_enable" <?php echo $checked; ?>>
                                <label class="form-check-label">Enable DDS</label>
                            </div>
                        </div>
                    </div>

                    <!-- All config fields are always visible and can be submitted regardless of checkbox state -->
                    <div id="ddsConfig">
                        <!-- Core Settings -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">Core Settings</div>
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
                            </div>
                        </div>

                        <!-- Participants -->
                        <div class="mb-3">
                            <div class="card-header bg-white font-weight-bold">Participants</div>
                            <div class="card-body">
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Publisher Name:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="pub_participant" value="<?php echo htmlspecialchars($pub_participant); ?>">
                                    </div>
                                </div>
                               
                                <div class="form-group row">
                                    <label class="col-sm-2 col-form-label">Subscriber Name:</label>
                                    <div class="col-sm-10">
                                        <input type="text" class="form-control" name="sub_participant" value="<?php echo htmlspecialchars($sub_participant); ?>">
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
                                            <option value="RTPS_UDP" <?php echo selected('RTPS_UDP', $transport); ?>>RTPS_UDP (Standard - No Encryption)</option>
                                            <option value="RTPS_SECURE" <?php echo selected('RTPS_SECURE', $transport); ?>>
                                                RTPS_SECURE (Encrypted)
                                            </option>
                                        </select>
                                        <!-- Warning only shows when RTPS_SECURE is selected AND certificates are missing -->
                                        <div id="certWarning" style="display: <?php echo ($transport == 'RTPS_SECURE' && !$security_certs_status['all_present']) ? 'block' : 'none'; ?>;">
                                            <small class="form-text text-danger">
                                                <i class="fas fa-exclamation-circle"></i> RTPS_SECURE requires DDS security certificates. 
                                                <a href="certificates.php">Configure certificates here</a>
                                            </small>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>
                        
                        <div class="card-footer bg-white">
                            <button type="submit" name="submit" class="btn btn-primary btn-lg" id="saveButton">Save Configuration</button>
                        </div>
                        
                        <!-- SECURITY SECTION -->
                        <div id="securitySection" style="display: <?php echo ($transport == 'RTPS_SECURE') ? 'block' : 'none'; ?>;">
                            <div class="mb-3">
                                <div class="card-header bg-white font-weight-bold">DDS Security Certificates</div>
                                <div class="card-body">
                                    
                                    <!-- Display certificate status when RTPS_SECURE is selected -->
                                    <?php if ($transport == 'RTPS_SECURE'): ?>
                                        <?php if ($security_certs_status['all_present']): ?>
                                            <div class="security-success-box">
                                                <strong><i class="fas fa-check-circle"></i> All DDS security certificates are present!</strong>
                                                <p class="mt-2 mb-0">RTPS_SECURE communication is ready to use.</p>
                                            </div>
                                        <?php else: ?>
                                            <div class="security-error-box">
                                                <strong><i class="fas fa-exclamation-triangle"></i> Missing DDS Security Certificates:</strong>
                                                <p class="mt-2 mb-0">The following certificates are required for RTPS_SECURE but are missing:</p>
                                                
                                                <?php if (!empty($security_certs_status['publisher_missing'])): ?>
                                                <div class="mt-2">
                                                    <strong>Publisher Certificates Missing:</strong>
                                                    <ul class="cert-check-list">
                                                        <?php foreach ($security_certs_status['publisher_missing'] as $cert): ?>
                                                        <li class="cert-missing">✗ <?php echo htmlspecialchars($cert); ?></li>
                                                        <?php endforeach; ?>
                                                    </ul>
                                                </div>
                                                <?php endif; ?>
                                                
                                                <?php if (!empty($security_certs_status['subscriber_missing'])): ?>
                                                <div class="mt-2">
                                                    <strong>Subscriber Certificates Missing:</strong>
                                                    <ul class="cert-check-list">
                                                        <?php foreach ($security_certs_status['subscriber_missing'] as $cert): ?>
                                                        <li class="cert-missing">✗ <?php echo htmlspecialchars($cert); ?></li>
                                                        <?php endforeach; ?>
                                                    </ul>
                                                </div>
                                                <?php endif; ?>
                                                
                                                <div class="mt-3">
                                                    <a href="certificates.php" class="btn btn-primary btn-sm">
                                                        <i class="fas fa-shield-alt"></i> Go to Certificates Management
                                                    </a>
                                                </div>
                                            </div>
                                        <?php endif; ?>
                                    <?php endif; ?>
                                    
                                    <!-- IMPORTANT WARNING MESSAGE -->
                                    <div class="alert alert-warning warning-box">
                                        <strong><i class="fas fa-exclamation-triangle"></i> IMPORTANT:</strong>
                                        <p class="mt-2 mb-0">
                                            When RTPS_SECURE is selected, please ensure the following requirements are met:
                                        </p>
                                        <ul class="mt-2 mb-0">
                                            <li><strong>Upload the certificates first</strong> or set the default certificates before enabling RTPS_SECURE</li>
                                            <li><strong>Each participant (publisher and subscriber) requires its own unique set of certificates</strong></li>
                                        </ul>
                                    </div>
                                    
                                    <div class="alert alert-info">
                                        <strong><i class="fas fa-shield-alt"></i> DDS Security Certificates</strong><br>
                                
                                        <p>All certificate inputs, including self-signed CA certificates, are expected to be an X.509 v3 certificate in PEM format for either a 2048-bit RSA key or a 256-bit Elliptic Curve key (using the prime256v1 curve)</p>
                                        <p>DDS security requires the following certificates for secure communication:</p>
                                
                                        <p><strong>Shared CA Certificates:</strong></p>
                                        <ul>
                                            <li><strong>identity_ca_cert.pem</strong> - Identity CA certificate</li>
                                            <li><strong>permissions_ca_cert.pem</strong> - Permissions CA certificate</li>
                                        </ul>
                                
                                        <p><strong>Publisher Certificates:</strong></p>
                                        <ul>
                                            <li><strong>publisher_part_cert.pem</strong> - Publisher identity certificate</li>
                                            <li><strong>publisher_part_private_key.pem</strong> - Publisher private key</li>
                                            <li><strong>permissions_publisher_signed.p7s</strong> - Publisher permissions file</li>
                                        </ul>
                                        
                                        <p><strong>Subscriber Certificates:</strong></p>
                                        <ul>
                                            <li><strong>subscriber_part_cert.pem</strong> - Subscriber identity certificate</li>
                                            <li><strong>subscriber_part_private_key.pem</strong> - Subscriber private key</li>
                                            <li><strong>permissions_subscriber_signed.p7s</strong> - Subscriber permissions file</li>
                                        </ul>
                                        
                                        <p><strong>Common Security Files:</strong></p>
                                        <ul>
                                            <li><strong>governance_signed.p7s</strong> - Governance rules</li>
                                        </ul>
                                
                                        <p>
                                            <strong>Default Certificates: </strong>
                                            The system supports a <strong>Self-signed Certificate Generate</strong> feature, which can create a complete set of default certificates. 
                                            The default certificates generated are bound with domain ID, publisher name, and subscriber name to guarantee uniqueness. 
                                            Users may use these self-signed certificates or replace them with custom certificates as required.
                                        </p>
                                
                                        <p class="mt-2">
                                            <strong>Reference:</strong> For detailed DDS security concepts and configuration, please refer to the 
                                            <a href="https://opendds.readthedocs.io/en/latest-release/devguide/dds_security.html" target="_blank" class="btn-link">
                                                <strong>OpenDDS DDS Security Documentation</strong>
                                            </a>.
                                        </p>
                                
                                        <p class="mt-2">
                                            <strong>Note:</strong> For customization or replacement, update the certificates via system firmware or the 
                                            <a href="certificates.php" class="btn-link"><strong>Certificates Management</strong></a> page.
                                        </p>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </div>
                </form>
            </div>
        </div>
    </div>
</div>

<script>
const enableCheckbox = document.getElementById('dds_enable');
const configDiv = document.getElementById('ddsConfig');
const transportSelect = document.getElementById('transport');
const securitySection = document.getElementById('securitySection');
const certWarning = document.getElementById('certWarning');
const saveButton = document.getElementById('saveButton');

// Security certificates status from PHP
const securityCertsPresent = <?php echo $security_certs_status['all_present'] ? 'true' : 'false'; ?>;

// Security section update function based on transport selection
function updateSecuritySection() {
    if (transportSelect.value === 'RTPS_SECURE') {
        securitySection.style.display = 'block';
        // Show certificate warning only if certificates are missing
        if (!securityCertsPresent) {
            if (certWarning) certWarning.style.display = 'block';
            // Disable save button if trying to use RTPS_SECURE without certificates and DDS is enabled
            if (enableCheckbox.checked) {
                saveButton.disabled = true;
                saveButton.title = 'Cannot save: Missing security certificates';
            } else {
                saveButton.disabled = false;
                saveButton.title = '';
            }
        } else {
            if (certWarning) certWarning.style.display = 'none';
            saveButton.disabled = false;
            saveButton.title = '';
        }
    } else {
        securitySection.style.display = 'none';
        if (certWarning) certWarning.style.display = 'none';
        saveButton.disabled = false;
        saveButton.title = '';
    }
}

// Add form validation
document.querySelector('form').addEventListener('submit', function(e) {
    const transport = transportSelect.value;
    const isEnabled = enableCheckbox.checked;
    
    if (transport === 'RTPS_SECURE' && isEnabled && !securityCertsPresent) {
        e.preventDefault();
        alert('ERROR: Cannot enable RTPS_SECURE because DDS security certificates are missing!\n\nPlease go to Certificates Management page and generate or upload the required DDS certificates first.');
        window.location.href = 'certificates.php';
        return false;
    }
    
    if (transport === 'RTPS_SECURE' && isEnabled && securityCertsPresent) {
        return confirm('WARNING: You are about to enable RTPS_SECURE (encrypted DDS communication).\n\nMake sure:\n✓ All security certificates are properly configured\n✓ Both publisher and subscriber support RTPS_SECURE\n\nProceed?');
    }
    return true;
});

transportSelect.addEventListener('change', updateSecuritySection);
enableCheckbox.addEventListener('change', function() {
    if (this.checked && transportSelect.value === 'RTPS_SECURE' && !securityCertsPresent) {
        alert('Cannot enable DDS with RTPS_SECURE because security certificates are not configured.\n\nPlease configure certificates in the Certificates Management page first.');
        this.checked = false;
    }
    updateSecuritySection();
});

// Initial update
updateSecuritySection();
</script>

<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>