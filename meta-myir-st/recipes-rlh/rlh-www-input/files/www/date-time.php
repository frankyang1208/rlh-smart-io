<?php require '_assets/includes/db-connection-include.php'; ?>

<?php
// We need to use sessions, so you should always start sessions using the below code.
session_start();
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
$sql = "SELECT * FROM ntp FOR UPDATE;";
$results = mysqli_query($con, $sql);
$row = mysqli_fetch_assoc($results);

// put sql info in variables
$sync = $row['sync'];
$current_zone = $row['zone'];
$primary_server = $row['primary_ntpserver'];
//$secondary_server = $row['secondary_ntpserver'];

if ($sync == 1) {
    $sync_message = 'Set to synchronize with NTP server';
    $checked = 'checked="checked"';
}
else {
    $sync_message = 'Not set to synchronize with NTP server';
    $checked = '';
}

$chosen1 == '';
$chosen2 == '';
$chosen3 == '';
$chosen4 == '';
$chosen5 == '';
$chosen6 == '';
$chosen7 == '';
$chosen8 == '';
$chosen9 == '';
$chosen10 == '';
$chosen11 == '';
$chosen12 == '';
$chosen13 == '';
$chosen14 == '';
$chosen15 == '';
$chosen16 == '';
$chosen17 == '';
$chosen18 == '';
$chosen19 == '';
$chosen20 == '';
$chosen21 == '';
$chosen22 == '';
$chosen23 == '';
$chosen24 == '';
$chosen25 == '';
$chosen26 == '';
$chosen27 == '';

if ($current_zone == -12) {
    $current_zone_text = "(GMT-12:00) International Date Line West";
    $chosen1 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT-12";    
}
else if ($current_zone == -11) {
    $current_zone_text = "(GMT-11:00) Midway Island, Samoa";
    $chosen2 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT-11";
}
else if ($current_zone == -10) {
    $current_zone_text = "(GMT-10:00) Hawaii";
    $chosen3 = 'selected="selected"';
    $current_zone_setup = "America/Adak";
}
else if ($current_zone == -9) {
    $current_zone_text = "(GMT-09:00) Alaska";
    $chosen4 = 'selected="selected"';
    $current_zone_setup = "America/Anchorage";
}
else if ($current_zone == -8) {
    $current_zone_text = "(GMT-08:00) Pacific Time (US &amp; Canada)";
    $chosen5 = 'selected="selected"';
    $current_zone_setup = "America/Los_Angeles";
}
else if ($current_zone == -7) {
    $current_zone_text = "(GMT-07:00) Arizona";
    $chosen6 = 'selected="selected"';
    $current_zone_setup = "America/Denver";
}
else if ($current_zone == -6) {
    $current_zone_text = "(GMT-06:00) Central Time (US &amp; Canada)";
    $chosen7 = 'selected="selected"';
    $current_zone_setup = "America/Chicago";
}
else if ($current_zone == -5) {
    $current_zone_text = "(GMT-05:00) Eastern Time (US &amp; Canada)";
    $chosen8 = 'selected="selected"';
    $current_zone_setup = "America/New_York";
}
else if ($current_zone == -4) {
    $current_zone_text = "(GMT-04:00) Atlantic Time (Canada)";
    $chosen9 = 'selected="selected"';
    $current_zone_setup = "America/New_York";
}
else if ($current_zone == -3) {
    $current_zone_text = "(GMT-03:00) Brasilia";
    $chosen10 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT-3";
}
else if ($current_zone == -2) {
    $current_zone_text = "(GMT-02:00) Mid-Atlantic";
    $chosen11 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT-2";
}
else if ($current_zone == -1) {
    $current_zone_text = "(GMT-01:00) Cape Verde Is.";
    $chosen12 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT-1";
}
else if ($current_zone == 0) {
    $current_zone_text = "(GMT+00:00) Greenwich Mean Time : Dublin, Edinburgh, Lisbon, London";
    $chosen13 = 'selected="selected"';
    $current_zone_setup = "Europe/London";
}
else if ($current_zone == 1) {
    $current_zone_text = "(GMT+01:00) Amsterdam, Berlin, Bern, Rome, Stockholm, Vienna";
    $chosen14 = 'selected="selected"';
    $current_zone_setup = "Europe/Amsterdam";
}
else if ($current_zone == 2) {
    $current_zone_text = "(GMT+02:00) Helsinki, Kyiv, Riga, Sofia, Tallinn, Vilnius";
    $chosen15 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+2";
}
else if ($current_zone == 3) {
    $current_zone_text = "(GMT+03:00) Moscow, St. Petersburg, Volgograd";
    $chosen16 = 'selected="selected"';
    $current_zone_setup = "Europe/Moscow";
}
else if ($current_zone == 4) {
    $current_zone_text = "MT+04:00) Abu Dhabi, Muscat";
    $chosen18 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+4";
}
else if ($current_zone == 5) {
    $current_zone_text = "(GMT+05:00) Yekaterinburg";
    $chosen20 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+5";
}
else if ($current_zone == 6) {
    $current_zone_text = "(GMT+06:00) Astana, Dhaka";
    $chosen21 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+6";
}
else if ($current_zone == 7) {
    $current_zone_text = "(GMT+07:00) Bangkok, Hanoi, Jakarta";
    $chosen22 = 'selected="selected"';
    $current_zone_setup = "Asia/Bangkok";
}
else if ($current_zone == 8) {
    $current_zone_text = "(GMT+08:00) Beijing, Chongqing, Hong Kong, Urumqi";
    $chosen23 = 'selected="selected"';
    $current_zone_setup = "PRC";
}
else if ($current_zone == 9) {
    $current_zone_text = "(GMT+09:00) Osaka, Sapporo, Tokyo";
    $chosen24 = 'selected="selected"';
    $current_zone_setup = "Asia/Tokyo";
}
else if ($current_zone == 10) {
    $current_zone_text = "(GMT+10:00) Canberra, Melbourne, Sydney";
    $chosen25 = 'selected="selected"';
    $current_zone_setup = "Australia/Sydney";
}
else if ($current_zone == 11) {
    $current_zone_text = "(GMT+11:00) Magadan, Solomon Is., New Caledonia";
    $chosen26 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+11";
}
else if ($current_zone == 12) {
    $current_zone_text = "(GMT+12:00) Fiji, Kamchatka, Marshall Is.";
    $chosen27 = 'selected="selected"';
    $current_zone_setup = "Etc/GMT+12";
}

date_default_timezone_set($current_zone_setup);
$showtime=date("Y-m-d H:i:s");
$split_time_stamp = explode(" ",$showtime);
$date = $split_time_stamp[0];
$time = $split_time_stamp[1];
?>



<?php require '_assets/includes/head-include.php'; ?>

    <title>Date &amp; Time</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
        	
            <h2 class="mb-4">Date &amp; Time</h2>
            
            <div id="error_message_date_time" class="error_message">
                <p>
                    <?php 
                        $error_message_date_time = $_SESSION['error_message'];
                        echo $error_message_date_time;
                    ?>
                </p>
            </div>
            <div id="success_message_date_time" class="success_message">
                <p>
                    <?php 
                        $success_message_date_time = $_SESSION['success_message'];
                        echo $success_message_date_time;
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


							<h3 id="date_time_date" class="font-weight-bold mb-0">
								<?php
									//date_default_timezone_set('Asia/Shanghai');
									//echo date('m/d/Y');
									echo $date;
								?>
							</h3>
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


							<h3 id="date_time_time" class="font-weight-bold mb-0">
								<?php 
									echo $time;
								?>
							</h3>
						</div>
					</div>
				</div>
		    
        </div>
        
        <div class="content">
	        <!-- form -->
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configuration
		        </div>
                
		        <div class="card-body">
                    
                    <p>
                        <strong>Current Status: </strong>
                        <br>
                        &nbsp;&nbsp;&nbsp;Time Zone - <?php echo $current_zone_text; ?>
                        <br>
                        &nbsp;&nbsp;&nbsp;<?php echo $sync_message; ?>
                    </p>
                    <hr>
                    
		            <form action="_assets/admin/admin-date-time.php"  method="post">
		                
		                <?php require '_assets/includes/time-zone-include.php'; ?>
		                
		                <div class="form-check">
			                <input class="form-check-input" type="checkbox" name="sync_ntp_server" <?php echo $checked; ?>>
			                <label class="form-check-label">
			                    Synchronize with NTP Server
                                <!--
			                    <div class="inputs_within_checkbox">Primary NTP Server: <input type="text" id="date_time_custom_1" class="form-control" name="date_time_custom_1" value="<?php echo $primary_server; ?>"></div>
			                    <div class="inputs_within_checkbox">Secondary NTP Server: <input type="text" id="date_time_custom_2" class="form-control" name="date_time_custom_2" value="<?php echo $secondary_server; ?>"></div>
                                !-->
                                <div class="inputs_within_checkbox">NTP Server: <input type="text" class="form-control" name="ntp_server" value="<?php echo $primary_server; ?>"></div>
			                </label>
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