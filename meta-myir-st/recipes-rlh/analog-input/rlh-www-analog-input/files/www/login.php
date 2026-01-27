<?php require '_assets/includes/db-connection-include.php'; ?>

<style>
    html, body {
        height: 100%;
        margin: 0;
    }

    .full-center-wrapper {
        display: flex;
        justify-content: center;
        align-items: center;
        height: 100vh;
        background-color: #f8f9fa;
    }

    .input-group-text-label {
        display: flex;
        align-items: center;
        gap: 6px;
        min-width: 110px;
        justify-content: center;
    }
</style>

<?php
session_start();

// Try and connect using the info above.
$con = mysqli_connect($DATABASE_HOST, $DATABASE_USER, $DATABASE_PASS, $DATABASE_NAME);
if (mysqli_connect_errno()) {
    die('Failed to connect to MySQL: ' . mysqli_connect_error());
} else {
    $sql = "SELECT device_type FROM device WHERE id = 1";
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    $device_type = $row['device_type'];

    $sql = "SELECT * FROM login_failures WHERE id = 1";
    $results = mysqli_query($con, $sql);
    $row = mysqli_fetch_assoc($results);
    $failure_number = $row['failure_number'];
    $failure_time = strtotime($row['failure_time']);

    $dt = new DateTime();
    $current_time = strtotime($dt->format('Y-m-d H:i:s'));
    $time_difference = $current_time - $failure_time;

    if ($time_difference < 60) $wait_time = '5 minutes';
    else if ($time_difference < 120) $wait_time = '4 minutes';
    else if ($time_difference < 180) $wait_time = '3 minutes';
    else if ($time_difference < 240) $wait_time = '2 minutes';
    else $wait_time = '1 minute';
}

$success_value = $_SESSION['success_message'];
$login_error_value = $_SESSION['login_error_message'];
$command = $_SESSION['command'];
$output  = $_SESSION['output'];

if ($failure_number > 4) {
    $success_value = '';
    $login_error_value = '';
}
?>

<?php require '_assets/includes/head-include.php'; ?>
<title>Login</title>
</head>
<body class="bg-light login-page">

<?php if ($failure_number > 4 && $time_difference < 300): ?>
    <div class="alert alert-danger text-center">
        <?php
            echo 'You\'ve made ' . $failure_number . ' failed login attempts. ';
            echo 'You must wait ' . $wait_time . ' to try again. ';
            echo '<a href="login.php">Reload Page.</a>';
        ?>
    </div>
    <div class="full-center-wrapper">
        <div class="text-center">
            <a href="login.php">
                <img class="locked_out_image" src="_assets/images/locked_out.png" width="300" height="300" alt="Locked Out" />
            </a>
        </div>
    </div>
    <?php die(); ?>
<?php endif; ?>

<?php if ($success_value != ''): ?>
    <div class="alert alert-success text-center">
        <strong><?php echo $success_value; ?></strong>
    </div>
<?php endif; ?>

<?php if ($login_error_value != ''): ?>
    <div class="alert alert-danger text-center">
        <strong><?php echo $login_error_value; ?></strong>
    </div>
<?php endif; ?>

<div class="full-center-wrapper">
    <div class="container">
        <div class="col-md-6 col-lg-5 col-xl-4 mx-auto">
            <h1 class="text-center mb-3">
                <a href="https://www.fiberopticlink.com">
                    <img src="_assets/images/logo.png" width="300" height="65" alt="RLH Industries" />
                </a>
            </h1>
            <div class="card-body">
                <form action="_assets/login/authenticate.php" method="post">
                    <div class="input-group mb-3">
                        <div class="input-group-prepend">
                            <span class="input-group-text input-group-text-label">
                                <i class="fa fa-sliders-h"></i> Device
                            </span>
                        </div>
                        <select class="form-control default_select" id="device" name="device">
                            <option value="0" <?php if($device_type == 0) echo 'selected'; ?>>4~20mA</option>
                            <option value="1" <?php if($device_type == 1) echo 'selected'; ?>>0~10VDC</option>
                        </select>
                    </div>

                    <div class="input-group mb-3">
                        <div class="input-group-prepend">
                            <span class="input-group-text input-group-text-label">
                                <i class="fa fa-user"></i> User
                            </span>
                        </div>
                        <input type="text" id="username" class="form-control" name="username" placeholder="Username" required>
                    </div>

                    <div class="input-group mb-3">
                        <div class="input-group-prepend">
                            <span class="input-group-text input-group-text-label">
                                <i class="fa fa-key"></i> Password
                            </span>
                        </div>
                        <input type="password" id="password" class="form-control" name="password" placeholder="Password" required>
                    </div>

                    <div class="input-group mb-3">
                        <button type="submit" class="btn btn-block btn-primary">Login</button>
                    </div>
                </form>
            </div>
        </div>
    </div>
</div>

<?php session_destroy(); ?>
<?php $con->close(); ?>
<?php require '_assets/includes/foot-include.php'; ?>
