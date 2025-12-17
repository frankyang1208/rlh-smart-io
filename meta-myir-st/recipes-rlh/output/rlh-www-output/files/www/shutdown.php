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
?>
<?php require '_assets/includes/head-include.php'; ?>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">Restart</h2>

		    <!-- form -->
		    <div class="card mb-4">
		        <div class="card-body">
		            <div>The device is shutting down. Please wait a few minutes. </div>
					<?php exec('sudo -n /sbin/shutdown -h now');?>
		        </div>
		    </div>
		    <!-- end form -->
        </div>
        
    </div>

<?php require '_assets/includes/foot-include.php'; ?>

