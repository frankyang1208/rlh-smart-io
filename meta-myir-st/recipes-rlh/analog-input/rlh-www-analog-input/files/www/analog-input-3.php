<?php 

require '_assets/includes/db-connection-include.php'; 

$cookie_lifetime = 600; // 10 minutes

session_set_cookie_params([
    'lifetime' => $cookie_lifetime,
    'path' => '/',
    'secure' => isset($_SERVER['HTTPS']),  // true if HTTPS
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

if ($_SESSION['id'] == 2) { // user is the guest and can only view the overview page
	header('Location: overview.php');
	exit();
}

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	// If there is an error with the connection, stop the script and display the error.
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}


// get current values for page
$sql = "SELECT * FROM analog_input WHERE id = 3 FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$name = $row['name'];
$note = $row['note'];
$pair = $row['pair'];
$email = $row['email'];
$trap = $row['trap'];
$threshold_low = $row['threshold_low'];
$threshold_high = $row['threshold_high'];
$threshold_start = $row['threshold_start'];
$threshold_end = $row['threshold_end'];

$cali_min = '0x' . strtoupper(dechex((int)$row['cali_min']));
$cali_max = '0x' . strtoupper(dechex((int)$row['cali_max']));
$real_value = $row['real_value'];
$calibration = $row['calibration'];

if ($pair == 1) {
    $checked1 = 'checked="checked"';
}
else {
    $checked1 = '';
}

if ($email == 1) {
    $checked2 = 'checked="checked"';
}
else {
    $checked2 = '';
}

if ($trap == 1) {
    $checked3 = 'checked="checked"';
}
else {
    $checked3 = '';
}

if ($calibration == 1) {
    $checked4 = 'checked="checked"';
}
else {
    $checked4 = '';
}

$device_sql = "SELECT device_type FROM device;";
$device_result = mysqli_query($con, $device_sql);
$device_row = mysqli_fetch_assoc($device_result);
$device_type = $device_row['device_type'];

if ($device_type == 0) {
    $alert_message = "when current exceeds warning threshold (e.g., > 20mA or < 4mA)";
    $min_value_text = "Measured hexadecimal value for 4mA input signal";
    $max_value_text = "Measured hexadecimal value for 20mA input signal";
    $button_record_low = "Record 4mA Value";
    $button_record_high = "Record 20mA Value";
    $comment            = "4mA and 20mA";
} elseif ($device_type == 1) {
    $alert_message = "when voltage exceeds warning threshold (e.g., > 10V or < 5V)";
    $min_value_text = "Measured hexadecimal value for 0VDC input signal";
    $max_value_text = "Measured hexadecimal value for 10VDC input signal";
    $real_value_text = "Real time measured hexadecimal value for input signal";
    $button_record_low = "Record 0VDC Value";
    $button_record_high = "Record 10VDC Value";
    $comment            = "0VDC and 10VDC";
} else {
    $alert_message = "when input exceeds warning threshold";
}


$real_value_text = "Live input signal measurement (hexadecimal value)";

$unit = ($device_type == 0) ? 'mA' : 'Voltage';
?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Analog Input 3</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Analog Input 3 Configuration</h2>
            
            <div id="error_message_input_3" class="error_message">
                <p>
                    <?php 
                        $error_message_input_3 = $_SESSION['error_message_input_3'];
                        echo $error_message_input_3;
                    ?>
                </p>
            </div>
            <div id="success_message_input_3" class="success_message">
                <p>
                    <?php 
                        $success_message_input_3 = $_SESSION['success_message_input_3'];
                        echo $success_message_input_3;
                        unset($_SESSION['success_message_input_3']);
                    ?>
                </p>
            </div>
            
            <!-- form -->
			<div class="card mb-4">
		        
		        <div class="card-body">
		            <form action="_assets/admin/admin-analog-input-3.php"  method="post">
		                <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Name:</label>
		                    <div class="col-sm-10">
		                        <input type="text" class="form-control" id="name" name="name" maxlength="78" value="<?php echo $name; ?>">
		                    </div>
		                </div>
                        
                        <div class="form-group row">
		                    <label class="col-sm-2 col-form-label">Description:</label>
		                    <div class="col-sm-10">
		                        <textarea maxlength="280" class="form-control"  id="description" name="description" rows="3"><?php echo $note; ?></textarea>
		                    </div>
		                </div>
		  
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"><label class="col-form-label">Settings:</label></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="pair" name="pair" <?php echo $checked1; ?>>
		                            <label class="form-check-label">
		                                Enable System Link Syncing
		                            </label>
		                        </div>
		                    </div>
		                </div>
		                
		                <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="email" name="email" <?php echo $checked2; ?>>
		                            <label class="form-check-label">
		                                Send Email Alerts <?php echo $alert_message; ?>
		                            </label>
		                        </div>
		                    </div>
		                </div>
                        
                        <div class="form-group row mb-0">
		                    <div class="col-sm-2"></div>
		                    <div class="col-sm-10">
		                        <div class="form-check">
		                            <input class="form-check-input" type="checkbox" id="trap" name="trap" <?php echo $checked3; ?>>
		                            <label class="form-check-label">
		                                Send Traps <?php echo $alert_message; ?>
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
                                        <input type="number" step="0.01" class="form-control" id="threshold_low" name="threshold_low" value="<?php echo htmlspecialchars($threshold_low); ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
                                        </div>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">High Threshold:</label>
                                    <div class="input-group" style="width: 200px;">
                                        <input type="number" step="0.01" class="form-control" id="threshold_high" name="threshold_high" value="<?php echo htmlspecialchars($threshold_high); ?>">
                                        <div class="input-group-append">
                                            <span class="input-group-text"><?php echo $unit; ?></span>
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
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_start" name="threshold_start" value="<?php echo htmlspecialchars(date('H:i', strtotime($row['threshold_start']))); ?>">
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size:12px !important;">End Time:</label>
                                    <input type="time" step="60" class="form-control" style="width: 150px;" id="threshold_end" name="threshold_end" value="<?php echo htmlspecialchars(date('H:i', strtotime($row['threshold_end']))); ?>">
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
		                            <input class="form-check-input" type="checkbox" id="calibration" name="calibration" <?php echo $checked4; ?>>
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
                                    When performing calibration, set the corresponding input signal (e.g., <?php echo $comment ?>) and click the <strong>"Record"</strong> button to store the measured value.
                                    <button type="button" class="close" data-dismiss="alert" aria-label="Close">
                                        <span aria-hidden="true">×</span>
                                    </button>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?php echo $real_value_text;?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <label style="font-size: 14px;">Real-Time Value:</label>
                                        <input type="text" class="form-control" id="real_time_value" value="" readonly style="width: 150px;">
                                        <button id="recordLowBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_low">
                                          <?php echo $button_record_low; ?>
                                        </button>
                                        
                                        <button id="recordHighBtn" type="button" class="btn btn-sm btn-outline-primary" data-threshold="threshold_high">
                                          <?php echo $button_record_high; ?>
                                        </button>
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?php echo $min_value_text;?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <input type="text" class="form-control" id="minvalue" value="<?php echo $cali_min; ?>" style="width: 100px;">
                                    </div>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <label class="mb-0 mr-2" style="font-size: 12px !important;">
                                        <?php echo $max_value_text;?>
                                    </label>
                                </div>
                            </div>
                            
                            <div class="form-group row">
                                <div class="offset-sm-2 col-sm-10 d-flex align-items-center gap-2">
                                    <div class="d-flex align-items-center" style="gap: 8px;">
                                        <input type="text" class="form-control" id="maxvalue" value="<?php echo $cali_max; ?>" style="width: 100px;">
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

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>

<script>
    async function fetchAnalogData() {
        const inputField = document.getElementById("real_time_value");
        if (!inputField) return;

        const id = 3;

        try {
            const response = await fetch(`retrieve-analog-data.php`);
            const data = await response.json();

            if (Array.isArray(data)) {
                const entry = data.find(item => item.id === id);
                inputField.value = entry ? entry.hex_value : "Not found";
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
                root: null,                 // viewport
                threshold: 1.0,             // 100% of element must be visible
                rootMargin: "0px 0px 0px 0px" // No margin
            }
        );

        observer.observe(target);
    }
</script>

<script>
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
    var id = 3;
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
    formData.append('id', id);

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

    // Run on page load
    document.addEventListener('DOMContentLoaded', function () {
        toggleThresholdSection();

        document.getElementById('email').addEventListener('change', toggleThresholdSection);
        document.getElementById('trap').addEventListener('change', toggleThresholdSection);
        document.getElementById('calibration').addEventListener('change', toggleThresholdSection);
    });
</script>