<nav class="navbar navbar-expand navbar-dark bg-primary">
  <div class="container-fluid">
    <!-- Sidebar toggle -->
    <a class="sidebar-toggle mr-3" href="#"><i class="fa fa-bars"></i></a>

    <!-- Stacked logo and banner image -->
    <a href="https://www.fiberopticlink.com" class="d-flex flex-column align-items-start">
      <img src="_assets/images/logo-small-smart-series.png"
           class="img-fluid"
           style="max-height: 27px;"
           alt="RLH Industries" />
      <img src="_assets/images/smartanaloginput.gif"
           class="img-fluid"
           style="max-height: 10px; margin-top: 10px;"
           alt="New Image" />
    </a>

    <!-- Right-side navbar content -->
    <div class="navbar-collapse collapse justify-content-end">
      <ul class="navbar-nav d-flex align-items-center">
        <!-- Help / User Manual Link -->
        <li class="nav-item">
          <a href="manual.php" class="nav-link" title="User Manual">
            <i class="fa fa-fw fa-question-circle"></i>
            <span class="d-none d-md-inline">Help</span>
          </a>
        </li>
        <li class="nav-item text-white px-3">
          <?php
            if (isset($_SESSION['device_type']) && $_SESSION['device_type'] == 0) {
                echo "Part Number: SM4-AI-420-1";
            } else {
                echo "Part Number: SM4-AI-010-1";
            }
          ?>
        </li>
        <li class="nav-item text-white px-3">
          <?php
            if (!empty($_SERVER['HTTP_CLIENT_IP'])) {
              $ip_address = $_SERVER['HTTP_CLIENT_IP'];
            } elseif (!empty($_SERVER['HTTP_X_FORWARDED_FOR'])) {
              $ip_address = $_SERVER['HTTP_X_FORWARDED_FOR'];
            } else {
              $ip_address = $_SERVER['REMOTE_ADDR'];
            }
            echo "User IP: " . $ip_address;
          ?>
        </li>
        <li class="nav-item dropdown">
          <a href="#" id="rlh_user" class="nav-link dropdown-toggle rlh_user" data-toggle="dropdown">
            <i class="fa fa-user"></i>&nbsp;&nbsp;<?= $_SESSION['name'] ?>
          </a>
          <div class="dropdown-menu dropdown-menu-right" aria-labelledby="rlh_user">
            <a href="user.php" class="dropdown-item">
              <i class="fa fa-fw fa-user-cog"></i> User Profile
            </a>
            <div class="dropdown-divider"></div>
            <a href="manual.php" class="dropdown-item">
              <i class="fa fa-fw fa-book"></i> User Manual
            </a>
            <div class="dropdown-divider"></div>
            <a href="logout.php" class="dropdown-item text-danger">
              <i class="fa fa-fw fa-sign-out-alt"></i> Logout
            </a>
          </div>
        </li>
      </ul>
    </div>
  </div>
</nav>
