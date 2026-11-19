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

if ($_SESSION['id'] == 2) { // guest user redirect
	header('Location: overview.php');
	exit();
}


// Connect to DB
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
	die ('Failed to connect to MySQL: ' . mysqli_connect_error());
}

// Fetch current settings
$sql = "SELECT * FROM ntp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// Assign variables
$sync = $row['sync'];
$current_zone = $row['zone'];
$primary_server = $row['primary_ntpserver'];
$secondary_server = $row['secondary_ntpserver'];

$manual_date = !empty($row['manual_date']) ? $row['manual_date'] : null;
$manual_time = !empty($row['manual_time']) ? $row['manual_time'] : null;

// Timezones array
$timezones = [
    -12 => ["(GMT-12:00) International Date Line West", "Etc/GMT-12"],
    -11 => ["(GMT-11:00) Midway Island, Samoa", "Etc/GMT-11"],
    -10 => ["(GMT-10:00) Hawaii", "America/Adak"],
    -9  => ["(GMT-09:00) Alaska", "America/Anchorage"],
    -8  => ["(GMT-08:00) Pacific Time (US & Canada)", "America/Los_Angeles"],
    -7  => ["(GMT-07:00) Arizona", "America/Denver"],
    -6  => ["(GMT-06:00) Central Time (US & Canada)", "America/Chicago"],
    -5  => ["(GMT-05:00) Eastern Time (US & Canada)", "America/New_York"],
    -4  => ["(GMT-04:00) Atlantic Time (Canada)", "America/New_York"],
    -3  => ["(GMT-03:00) Brasilia", "Etc/GMT-3"],
    -2  => ["(GMT-02:00) Mid-Atlantic", "Etc/GMT-2"],
    -1  => ["(GMT-01:00) Cape Verde Is.", "Etc/GMT-1"],
     0  => ["(GMT+00:00) Greenwich Mean Time : Dublin, Edinburgh, Lisbon, London", "Europe/London"],
     1  => ["(GMT+01:00) Amsterdam, Berlin, Bern, Rome, Stockholm, Vienna", "Europe/Amsterdam"],
     2  => ["(GMT+02:00) Helsinki, Kyiv, Riga, Sofia, Tallinn, Vilnius", "Etc/GMT+2"],
     3  => ["(GMT+03:00) Moscow, St. Petersburg, Volgograd", "Europe/Moscow"],
     4  => ["(GMT+04:00) Abu Dhabi, Muscat", "Etc/GMT+4"],
     5  => ["(GMT+05:00) Yekaterinburg", "Etc/GMT+5"],
     6  => ["(GMT+06:00) Astana, Dhaka", "Etc/GMT+6"],
     7  => ["(GMT+07:00) Bangkok, Hanoi, Jakarta", "Asia/Bangkok"],
     8  => ["(GMT+08:00) Beijing, Chongqing, Hong Kong, Urumqi", "PRC"],
     9  => ["(GMT+09:00) Osaka, Sapporo, Tokyo", "Asia/Tokyo"],
    10  => ["(GMT+10:00) Canberra, Melbourne, Sydney", "Australia/Sydney"],
    11  => ["(GMT+11:00) Magadan, Solomon Is., New Caledonia", "Etc/GMT+11"],
    12  => ["(GMT+12:00) Fiji, Kamchatka, Marshall Is.", "Etc/GMT+12"]
];

$current_zone_text = isset($timezones[$current_zone]) ? $timezones[$current_zone][0] : "Unknown Timezone";
$current_zone_setup = isset($timezones[$current_zone]) ? $timezones[$current_zone][1] : "UTC";

if ($sync == 1) {
    // Use system time (respect timezone mapping)
    date_default_timezone_set($current_zone_setup);
    $showtime = date("Y-m-d H:i:s");
    $split_time_stamp = explode(" ", $showtime);
    $date = $split_time_stamp[0];
    $time = $split_time_stamp[1];
} else {
    // Manual mode: prefer DB manual values, fallback to system if missing
    if (!empty($manual_date) && !empty($manual_time)) {
        $date = $manual_date;
        $time = $manual_time;
    } else {
        date_default_timezone_set($current_zone_setup);
        $showtime = date("Y-m-d H:i:s");
        $split_time_stamp = explode(" ", $showtime);
        $date = $split_time_stamp[0];
        $time = $split_time_stamp[1];
    }
}

?>

<?php require '_assets/includes/head-include.php'; ?>

<title>Date &amp; Time</title>
</head>
<body class="bg-light">

<?php require '_assets/includes/topnav-include.php'; ?>

<div class="d-flex">

    <?php require '_assets/includes/sidenav-include.php'; ?>

    <div class="content p-4">
    	
        <h2 class="mb-4">Date &amp; Time
        <!-- Help link to manual -->
            <a href="manual.php?page=getting-started.html" class="btn btn-sm btn-outline-info ml-2">
                <i class="fas fa-question-circle"></i> Help
            </a>
        </h2>
        
        <div id="error_message_date_time" class="error_message">
            <p><?php echo $_SESSION['error_message'] ?? ''; ?></p>
        </div>
        <div id="success_message_date_time" class="success_message">
            <p>
                <?php 
                    echo $_SESSION['success_message'] ?? ''; 
                    unset($_SESSION['success_message']);
                ?>
            </p>
        </div>

	    <div class="row mb-4">
			<div class="col-md">
				<div class="d-flex border">
					<div class="bg-primary text-light p-4">
						<div class="d-flex align-items-center h-100">
							<i class="fa fa-3x fa-fw fa-calendar-alt"></i>
						</div>
					</div>

					<div class="flex-grow-1 bg-white p-4">
						<p class="text-uppercase text-secondary mb-0">Date</p>
						<h3 id="date_time_date" class="font-weight-bold mb-0"><?php echo htmlspecialchars($date); ?></h3>
					</div>
				</div>
			</div>

			<div class="col-md">
				<div class="d-flex border">
					<div class="bg-primary text-light p-4">
						<div class="d-flex align-items-center h-100">
							<i class="fa fa-3x fa-fw fa-clock"></i>
						</div>
					</div>

					<div class="flex-grow-1 bg-white p-4">
						<p class="text-uppercase text-secondary mb-0">Time (24hr)</p>
						<h3 id="date_time_time" class="font-weight-bold mb-0"><?php echo htmlspecialchars(substr($time, 0, 5)); ?></h3>
					</div>
				</div>
			</div>
	    </div>
        
        <div class="card-body">
            <form action="_assets/admin/admin-date-time.php" method="post">
                
                <?php require '_assets/includes/time-zone-include.php'; ?>
                
                <!-- Mode Selection -->
                <div class="form-check">
                    <input class="form-check-input" type="radio" name="time_mode" id="manual_mode" value="manual" <?php if($sync == 0) echo 'checked'; ?>>
                    <label class="form-check-label" for="manual_mode">
                        Set date and time manually
                    </label>
                </div>
        
                <!-- Manual Mode -->
                <div id="manual_fields" style="<?php if($sync == 1) echo 'display:none;'; ?>">
                    <div class="row g-2 align-items-end mt-2">
                        <div class="col-auto">
                            <label for="manual_date">Date:</label>
                            <input type="date" id="manual_date" name="manual_date" class="form-control" value="<?php echo htmlspecialchars($manual_date); ?>">
                        </div>
                        <div class="col-auto">
                            <label for="manual_time">Time:</label>
                            <input type="time" id="manual_time" name="manual_time" class="form-control" value="<?php echo htmlspecialchars($manual_time); ?>">
                        </div>
                    </div>
                </div>

                <!-- NTP mode -->
                <div class="form-check mt-3">
                    <input class="form-check-input" type="radio" name="time_mode" id="ntp_mode" value="ntp" <?php if($sync == 1) echo 'checked'; ?>>
                    <label class="form-check-label" for="ntp_mode">
                        Synchronize with NTP Server
                    </label>
                </div>
        
                <div id="ntp_fields" style="<?php if($sync == 0) echo 'display:none;'; ?>">
                    <div class="inputs_within_checkbox mt-2">
                        Primary NTP Server:
                        <input type="text" class="form-control" name="date_time_custom_1" maxlength="70" value="<?php echo htmlspecialchars($primary_server); ?>">
                    </div>
                    <div class="inputs_within_checkbox mt-2">
                        Secondary NTP Server:
                        <input type="text" class="form-control" name="date_time_custom_2" maxlength="70" value="<?php echo htmlspecialchars($secondary_server); ?>">
                    </div>
                </div>
        
                <div class="card-footer bg-white mt-3">
                    <button type="submit" class="btn btn-primary btn-lg" name="submit">Save</button>
                </div>
            </form>
        </div>
    </div>

<?php $con->close(); ?>

<?php require '_assets/includes/foot-include.php'; ?>

<script>
function toggleManualNTP() {
    const manualMode = document.getElementById('manual_mode').checked;
    document.getElementById('manual_fields').style.display = manualMode ? 'block' : 'none';
    document.getElementById('ntp_fields').style.display = manualMode ? 'none' : 'block';
}

document.getElementById('manual_mode').addEventListener('change', toggleManualNTP);
document.getElementById('ntp_mode').addEventListener('change', toggleManualNTP);

window.addEventListener('DOMContentLoaded', toggleManualNTP);
</script>
