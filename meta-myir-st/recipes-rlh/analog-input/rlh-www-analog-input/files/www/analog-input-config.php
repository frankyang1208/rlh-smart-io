<?php 
require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

session_start();

// Refresh the session cookie to extend expiration
setcookie(session_name(), session_id(), [
    'expires' => time() + $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),
    'httponly' => true,
    'samesite' => 'Lax'
]);

// If the user is not logged in redirect to the login page...
if (!isset($_SESSION['loggedin'])) {
    header('Location: login.php');
    exit();
}

if ($_SESSION['id'] == 2) {
    header('Location: overview.php');
    exit();
}

// Get channel number from URL parameter (e.g., ch=1 for analog input 1)
$channel_display = isset($_GET['ch']) ? (int)$_GET['ch'] : 1;
// Assuming analog_input table has id 1..N (we'll allow up to 4, but you can adjust)
if ($channel_display < 1 || $channel_display > 4) {
    $channel_display = 1; // Default to channel 1 if invalid
}

// The database ID matches the display number
$analog_id = $channel_display;

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Get current values from analog_input table using the id
$stmt = $con->prepare("SELECT * FROM analog_input WHERE id = ?");
$stmt->bind_param("i", $analog_id);
$stmt->execute();
$result = $stmt->get_result();
$row = $result->fetch_assoc();

// put sql info in variables
$name = $row['name'] ?? '';
$note = $row['note'] ?? '';
$pair = $row['pair'] ?? 0;
$email = $row['email'] ?? 0;
$trap = $row['trap'] ?? 0;
$threshold_low = $row['threshold_low'] ?? 0;
$threshold_high = $row['threshold_high'] ?? 0;
$threshold_start = $row['threshold_start'] ?? '00:00';
$threshold_end = $row['threshold_end'] ?? '00:00';
$cali_min = $row['cali_min'] ?? 0;
$cali_max = $row['cali_max'] ?? 0;
$real_value = $row['real_value'] ?? 0;
$calibration = $row['calibration'] ?? 0;

$checked1 = ($pair == 1) ? 'checked="checked"' : '';
$checked2 = ($email == 1) ? 'checked="checked"' : '';
$checked3 = ($trap == 1) ? 'checked="checked"' : '';
$checked4 = ($calibration == 1) ? 'checked="checked"' : '';

// Device type (global, used for labels)
$device_sql = "SELECT device_type FROM device;";
$device_result = mysqli_query($con, $device_sql);
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'] ?? 0;

if ($device_type == 0) {
    $alert_message = "when current exceeds warning threshold (e.g., > 20mA or < 4mA)";
    $min_value_text = "Measured hexadecimal value for 4mA input signal";
    $max_value_text = "Measured hexadecimal value for 20mA input signal";
    $button_record_low = "Record 4mA Value";
    $button_record_high = "Record 20mA Value";
    $comment            = "4mA and 20mA";
    $unit = 'mA';
} elseif ($device_type == 1) {
    $alert_message = "when voltage exceeds warning threshold (e.g., > 10V or < 5V)";
    $min_value_text = "Measured hexadecimal value for 0VDC input signal";
    $max_value_text = "Measured hexadecimal value for 10VDC input signal";
    $button_record_low = "Record 0VDC Value";
    $button_record_high = "Record 10VDC Value";
    $comment            = "0VDC and 10VDC";
    $unit = 'Voltage';
} else {
    $alert_message = "when input exceeds warning threshold";
    $unit = '';
}

$real_value_text = "Live input signal measurement (hexadecimal value)";

// Format hex values for display
$cali_min_hex = '0x' . strtoupper(dechex((int)$cali_min));
$cali_max_hex = '0x' . strtoupper(dechex((int)$cali_max));

// For time inputs, format as H:i
$threshold_start_formatted = date('H:i', strtotime($threshold_start));
$threshold_end_formatted = date('H:i', strtotime($threshold_end));
?>

<?php require '_assets/includes/head-include.php'; ?>
    <title>Analog Input <?= $channel_display ?> Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            
            <h2 class="mb-4">Analog Input <?= $channel_display ?> Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=configuration.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
            
            <div id="error_message_input" class="error_message">
                <p>
                    <?php 
                        $error_message_input = $_SESSION['error_message_analog'] ?? '';
                        echo $error_message_input;
                        unset($_SESSION['error_message_analog']);
                    ?>
                </p>
            </div>
            <div id="success_message_input" class="success_message">
                <p>
                    <?php 
                        $success_message_input = $_SESSION['success_message_analog'] ?? '';
                        echo $success_message_input;
                        unset($_SESSION['success_message_analog']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
            <div class="card mb-4">
                <div class="card-body">
                    <form action="_assets/admin/admin-analog-input.php" method="post">
                        
                        <!-- Hidden fields to pass channel info -->
                        <input type="hidden" name="channel_display" value="<?= $channel_display ?>">
                        <input type="hidden" name="analog_id" value="<?= $analog_id ?>">
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Name:</label>
                            <div class="col-sm-10">
                                <input type="text" class="form-control" id="name" name="name" maxlength="78" value="<?= htmlspecialchars($name) ?>">
                            </div>
                        </div>
                        
                        <div class="form-group row">
                            <label class="col-sm-2 col-form-label">Description:</label>
                            <div class="col-sm-10">
                                <textarea maxlength="280" class="form-control" id="description" name="description" rows="3"><?= htmlspecialchars($note) ?></textarea>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="pair" name="pair" <?= $checked1 ?>>
                                    <label class="form-check-label">
                                        Enable System Link Syncing
                                    </label>
                                </div>
                            </div>
                        </div>
                        <div id="msg_protocol" style="display: none;">
                            <div class="form-group row" >
                                <div class="col-sm-2"></div>
                                <div class="col-sm-10" style="max-width: 600px;">
                                    <!-- Protocol-specific messages -->
                                    <div><a href="tunnel-system-pairing.php"> Click here for TCP/TLS Configuration →</a></div>
                                    <div><a href="mqtt-pub.php"> Click here for MQTT Publisher Configuration →</a></div>
                                    <div><a href="dds-config.php"> Click here for DDS Publisher Configuration →</a> </div>
                                    <div><a href="opcua-configuration.php"> Click here for OPCUA Server Configuration →</a> </div>
                                </div>
                            </div> 
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="email" name="email" <?= $checked2 ?>>
                                    <label class="form-check-label">
                                        Send Email Alerts <?= $alert_message ?>
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="trap" name="trap" <?= $checked3 ?>>
                                    <label class="form-check-label">
                                        Send Traps <?= $alert_message ?>
                                    </label>
                                </div>
                            </div>
                        </div>
                        
                        <div id="threshold-section" style="display: none;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 style="font-size: 14px;">Warning Threshold Settings</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">Low Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" class="form-control" id="threshold_low" name="threshold_low" value="<?= htmlspecialchars($threshold_low) ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?= $unit ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">High Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" class="form-control" id="threshold_high" name="threshold_high" value="<?= htmlspecialchars($threshold_high) ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?= $unit ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 style="font-size: 14px;">Warning Threshold Time Frame</h5>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">Start Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_start" name="threshold_start" value="<?= $threshold_start_formatted ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">End Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_end" name="threshold_end" value="<?= $threshold_end_formatted ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                        </div> 

                        <div class="form-group row mb-0">
                            <div class="col-sm-2"></div>
                            <div class="col-sm-10">
                                <div class="form-check">
                                    <input class="form-check-input" type="checkbox" id="calibration" name="calibration" <?= $checked4 ?>>
                                    <label class="form-check-label">
                                        Calibration
                                    </label>
                                </div>
                            </div>
                        </div>  

                        <div id="calibration-section" style="display: none;">
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <h5 style="font-size: 14px;">Calibration</h5>
                                </div>
                                <div class="offset-sm-2 col-sm-10 alert alert-warning alert-dismissible" style="max-width: 800px;">
                                    When performing calibration, set the corresponding input signal (e.g., <?= $comment ?>) and click the <strong>"Record"</strong> button to store the measured value.
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?= $real_value_text ?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <label style="font-size: 14px;">Real-Time Value:</label>
                                        <input type="text" class="form-control" id="real_time_value" value="" readonly style="width: 150px;">
                                        <button id="recordLowBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_low">
                                          <?= $button_record_low ?>
                                        </button>
                                        
                                        <button id="recordHighBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_high">
                                          <?= $button_record_high ?>
                                        </button>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?= $min_value_text ?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <input type="text" class="form-control" id="minvalue" value="<?= $cali_min_hex ?>" style="width: 100px;">
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?= $max_value_text ?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <input type="text" class="form-control" id="maxvalue" value="<?= $cali_max_hex ?>" style="width: 100px;">
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10">
                                    <hr style="margin: 20px 0; height: 0.5px; background-color: #ccc; border: none;">
                                </div>
                            </div>
                        </div>                        
                                                
                        <div class="card-footer bg-white">
                            <button type="submit" id="save_button" class="btn btn-primary btn-lg" name="submit">Save</button>
                        </div>
                    </form>
                </div>
            </div>
            <!-- end form -->
        </div>
    </div>

<?php 
$stmt->close();
$con->close(); 
?>

<?php require '_assets/includes/foot-include.php'; ?>

<script>
    async function fetchAnalogData() {
        const inputField = document.getElementById("real_time_value");
        if (!inputField) return;

        // Use the current analog_id from the hidden field
        const analogId = <?= $analog_id ?>;

        try {
            const response = await fetch(`retrieve-analog-data.php?id=${analogId}`);
            const data = await response.json();

            if (data && data.hex_value !== undefined) {
                inputField.value = data.hex_value;
            } else if (data.error) {
                inputField.value = "Error";
                console.error("Server error:", data.error);
            }
        } catch (error) {
            inputField.value = "Fetch error";
            console.error("Fetch error:", error);
        }
    }

    const target = document.getElementById("real_time_value");

    if (target) {
        let intervalId = null;

        const observer = new IntersectionObserver(
            entries => {
                entries.forEach(entry => {
                    if (entry.isIntersecting) {
                        if (!intervalId) {
                            fetchAnalogData(); // Initial call
                            intervalId = setInterval(fetchAnalogData, 1000);
                        }
                    } else {
                        if (intervalId) {
                            clearInterval(intervalId);
                            intervalId = null;
                        }
                    }
                });
            },
            {
                root: null,
                threshold: 1.0,
                rootMargin: "0px 0px 0px 0px"
            }
        );

        observer.observe(target);
    }
</script>

<script>
document.addEventListener("DOMContentLoaded", function () {
    document.getElementById("recordLowBtn").addEventListener("click", function () {
        handleThresholdRecording(this);
    });

    document.getElementById("recordHighBtn").addEventListener("click", function () {
        handleThresholdRecording(this);
    });
});

function handleThresholdRecording(button) {
    var thresholdType = button.getAttribute("data-threshold");
    var analogId = <?= $analog_id ?>;
    var rawValue = document.getElementById("real_time_value").value.trim();

    // Ensure valid hex format (allow with or without 0x)
    if (!/^0x[0-9a-fA-F]+$/.test(rawValue)) {
        if (/^[0-9a-fA-F]+$/.test(rawValue)) {
            rawValue = '0x' + rawValue;
        } else {
            alert("Invalid hexadecimal value");
            return;
        }
    }

    // Optional: Convert hex to uppercase
    var normalizedHex = rawValue.slice(0, 2) + rawValue.slice(2).toUpperCase();

    var formData = new FormData();
    formData.append('real_time_value', normalizedHex);
    formData.append('threshold_type', thresholdType);
    formData.append('id', analogId);

    var xhr = new XMLHttpRequest();
    xhr.open("POST", "record_calibration.php", true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log(xhr.responseText);

            if (thresholdType === 'threshold_low') {
                document.getElementById("minvalue").value = normalizedHex;
            } else if (thresholdType === 'threshold_high') {
                document.getElementById("maxvalue").value = normalizedHex;
            }
        }
    };
    xhr.send(formData);
}
</script>

<script>
    function toggleThresholdSection() {
        const email = document.getElementById('email').checked;
        const trap = document.getElementById('trap').checked;
        const thresholdsection = document.getElementById('threshold-section');
        
        const calibrationsection = document.getElementById('calibration-section');
        const calibration = document.getElementById('calibration').checked;

        if (email || trap) {
            thresholdsection.style.display = 'block';
        } else {
            thresholdsection.style.display = 'none';
        }
        
        if (calibration) {
            calibrationsection.style.display = 'block';
        } else {
            calibrationsection.style.display = 'none';
        }
    }

    // Also handle the pair checkbox toggling msg_protocol
    function toggleMsgProtocol() {
        var pairCheckbox = document.getElementById('pair');
        var msgProtocolDiv = document.getElementById('msg_protocol');
        if (pairCheckbox.checked) {
            msgProtocolDiv.style.display = 'block';
        } else {
            msgProtocolDiv.style.display = 'none';
        }
    }

    // Run on page load
    document.addEventListener('DOMContentLoaded', function () {
        toggleThresholdSection();
        toggleMsgProtocol();

        document.getElementById('email').addEventListener('change', toggleThresholdSection);
        document.getElementById('trap').addEventListener('change', toggleThresholdSection);
        document.getElementById('calibration').addEventListener('change', toggleThresholdSection);
        document.getElementById('pair').addEventListener('change', toggleMsgProtocol);
    });
</script>