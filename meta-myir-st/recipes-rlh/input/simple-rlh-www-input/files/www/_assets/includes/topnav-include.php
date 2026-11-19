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
      <img src="_assets/images/smartinput.gif"
           class="img-fluid"
           style="max-height: 10px; margin-top: 10px;"
           alt="Smart Input Series" />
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
        
        <!-- Separator -->
        <li class="nav-item text-muted px-1 d-none d-md-block">|</li>
        
        <!-- Part Number -->
        <li class="nav-item text-white px-3 d-none d-lg-block" style="font-size: 0.85rem;">
          P/N: SM8-IN-DR-1/SM8-IN-24-1/SM8-IN-48-1
        </li>
        
        <!-- IP Address -->
        <li class="nav-item text-white px-3 d-none d-xl-block" style="font-size: 0.85rem;">
          <?php
            if (!empty($_SERVER['HTTP_CLIENT_IP'])) {
              $ip_address = $_SERVER['HTTP_CLIENT_IP'];
            } elseif (!empty($_SERVER['HTTP_X_FORWARDED_FOR'])) {
              $ip_address = $_SERVER['HTTP_X_FORWARDED_FOR'];
            } else {
              $ip_address = $_SERVER['REMOTE_ADDR'];
            }
            echo '<i class="fa fa-fw fa-network-wired"></i> ' . $ip_address;
          ?>
        </li>
        
        <!-- User Dropdown -->
        <li class="nav-item dropdown">
          <a href="#" id="rlh_user" class="nav-link dropdown-toggle rlh_user" data-toggle="dropdown">
            <i class="fa fa-user"></i>&nbsp;&nbsp;<?= htmlspecialchars($_SESSION['name']) ?>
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

<style>
/* Top Navigation Enhancements */
.navbar {
  padding: 0.5rem 1rem;
  box-shadow: 0 2px 4px rgba(0,0,0,0.1);
}

.navbar .nav-link {
  padding: 0.5rem 0.75rem;
  transition: all 0.2s;
  border-radius: 4px;
}

.navbar .nav-link:hover {
  background: rgba(255,255,255,0.1);
}

.navbar .nav-link i {
  font-size: 1.1rem;
}

/* Help link specific style */
.navbar .nav-link[title="User Manual"] {
  color: #ffd700;
}

.navbar .nav-link[title="User Manual"]:hover {
  color: #fff;
  background: rgba(255, 215, 0, 0.15);
}

/* User dropdown */
.dropdown-menu {
  border-radius: 8px;
  box-shadow: 0 4px 12px rgba(0,0,0,0.15);
  border: none;
  padding: 0.5rem 0;
}

.dropdown-item {
  padding: 0.5rem 1.5rem;
  font-size: 0.9rem;
}

.dropdown-item i {
  width: 20px;
  text-align: center;
  margin-right: 8px;
  color: #6c757d;
}

.dropdown-item:hover i {
  color: inherit;
}

.dropdown-divider {
  margin: 0.3rem 0;
}

/* Responsive adjustments */
@media (max-width: 991.98px) {
  .navbar .nav-item.text-white.px-3 {
    padding-left: 0.5rem !important;
    padding-right: 0.5rem !important;
    font-size: 0.75rem;
  }
}

@media (max-width: 767.98px) {
  .navbar .nav-item.text-white.px-3 {
    display: none;
  }
}
</style>