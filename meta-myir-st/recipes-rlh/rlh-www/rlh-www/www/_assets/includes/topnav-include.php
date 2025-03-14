<nav class="navbar navbar-expand navbar-dark bg-primary">
    <a class="sidebar-toggle mr-3" href="#"><i class="fa fa-bars"></i></a>
    <a href="https://www.fiberopticlink.com">
          <img src="_assets/images/logo-small-smart-series.png" width="194" height="27" alt="RLH Industries" />
          <img src="_assets/images/smartoutput.gif" width="200" height="10" alt="New Image" style="margin-left: 50px; vertical-align: bottom;"/>
    </a>

    <div class="navbar-collapse collapse">
        <ul class="navbar-nav ml-auto">
            <!--<li class="nav-item"><a href="#" class="nav-link"><i class="fa fa-envelope"></i> 5</a></li>
            <li class="nav-item"><a href="#" class="nav-link"><i class="fa fa-bell"></i> 3</a></li>-->
            <li class="text_in_topnav hide-mobile">
            	<?php
					//whether ip is from share internet
					if (!empty($_SERVER['HTTP_CLIENT_IP']))   
					  {
					    $ip_address = $_SERVER['HTTP_CLIENT_IP'];
					  }
					//whether ip is from proxy
					elseif (!empty($_SERVER['HTTP_X_FORWARDED_FOR']))
					  {
					    $ip_address = $_SERVER['HTTP_X_FORWARDED_FOR'];
					  }
					//whether ip is from remote address
					else
					  {
					    $ip_address = $_SERVER['REMOTE_ADDR'];
					  }
					echo "User IP: " . $ip_address;
				?>
            </li>
            <li class="nav-item dropdown">
                <a href="#" id="rlh_user" class="nav-link dropdown-toggle rlh_user" data-toggle="dropdown"><i class="fa fa-user"></i>&nbsp;&nbsp;<?=$_SESSION['name']?></a>
                <div class="dropdown-menu dropdown-menu-right" aria-labelledby="dd_user">
                    <a href="user.php" class="dropdown-item">User Profile</a>
                    <a href="logout.php" class="dropdown-item">Logout</a>
                </div>
            </li>
        </ul>
    </div>
</nav>