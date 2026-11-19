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
$sql = "SELECT * FROM snmpv3_user";
$results = mysqli_query($con, $sql);
$added_users = [];
if ($results) {
    while ($row = mysqli_fetch_assoc($results)) {
        $added_users[] = $row; //  Each row is a numeric array
    }
} else {
    // Debugging: Check if query executed successfully
    echo "Error fetching data from snmpv3_view table: " . mysqli_error($con);
}

$context_name = "<empty>";

?>



<?php require '_assets/includes/head-include.php'; ?>

<title>SNMPv3 User Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">SNMPv3 User Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=snmp.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
       
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configure New User
		        </div>
		        
		        <div class="card-body">
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">USM User:</label>
		                <div class="col-sm-10">
		                    <input type="text" maxlength="49" class="form-control" id="snmp_user_name" name="snmp_user_name" value="" required>
		                </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">User ACL:</label>
		                <div class="col-sm-10">
                            <select class="form-control default_select" id="snmp_user_acl" name="snmp_user_acl">
                                <option id="snmp_user_acl1" value="0" >Read</option>
                                <option id="snmp_user_acl2" value="1" >Read &amp; Write</option>
                            </select>
                        </div>
		            </div>
                    
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Security Level:</label>
		                <div class="col-sm-10">
		                <select class="form-control default_select" id="snmp_security_level" name="snmp_security_level" onchange="toggleSecurityLevel()">
		                    <option id="snmp_security_level1" value="0" >no auth,no priv</option>
		                    <option id="snmp_security_level2" value="1" >auth,no priv</option>
		                    <option id="snmp_security_level3" value="2" >auth,priv</option>
		                </select>
		                </div>
		            </div>
                    
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Auth Algorithm:</label>
		                <select class="form-control default_select" id="snmp_auth_algorithm" name="snmp_auth_algorithm" disabled>
		                    <option id="snmp_auth_algorithm1" value="0" >MD5</option>
		                    <option id="snmp_auth_algorithm2" value="1" >SHA</option>
		                </select>
		            </div>
		            
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Auth Password:</label>
		                <div class="col-sm-10">
		                    <input type="text" minlength="8" maxlength="240" class="form-control" id="snmp_auth_password" name="snmp_auth_password" value="" disabled>
		                </div>
		            </div>
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Privacy Algorithm:</label>
		                <select class="form-control default_select" id="snmp_privacy_algorithm" name="snmp_privacy_algorithm" disabled>
		                    <option value="0" >DES</option>
		                    <option value="1" >AES</option>
		                </select>
		            </div>
		            
		            <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Privacy Password:</label>
		                <div class="col-sm-10">
		                    <input type="text" minlength="8" maxlength="240" class="form-control" id="snmp_privacy_password" name="snmp_privacy_password" value="" disabled>
		                </div>
		            </div>
                    
                    <div class="form-group row">
                        <label class="col-sm-2 col-form-label">Views:</label>
                        <div class="col-sm-10">
                            <?php
                            // Query to select all rows from the 'items' table
                            $sql4 = "SELECT id, name FROM snmpv3_view ORDER BY id ASC";
                            $result4 = $con->query($sql4);

                            // Loop through the rows and create checkboxes
                            while($row4 = $result4->fetch_assoc()) {
                                $rowId = $row4["id"];
                                echo "<div class='form-check'>";
                                echo "<input class='form-check-input' type='checkbox' id='item_$rowId' name='items[]' value='$rowId'> ";
                                echo "<label class='form-check-label' for='item_$rowId'>" . $row4["name"] . "</label><br>";
                                echo "</div>";
                            }
                            ?>
                        </div>
                    </div>
                       
                    <div class="form-group row">
		                <label class="col-sm-2 col-form-label">Context Name:</label>
		                <div class="col-sm-10">
		                    <input type="text" class="form-control" style="pointer-events:none;" id="snmp_context_name" name="snmp_context_name" value="<?php echo $context_name; ?>" disabled>
		                </div>
		            </div>
		            
                    <div class="card-footer bg-white">
                        <button type="button" class="btn btn-primary btn-lg" id="addUserBtn" onclick="addUser()">Add</button>
                    </div>
		        </div>
	    	</div>
            
            <!-- Configured Users Info -->
            <div class="card mb-4">
                 <div class="card-header bg-white font-weight-bold">
                     Configured Users
                 </div>
            </div>
            
            <style>
                .list-group-item {
                    border: none; /* Remove the border from list items */
                }
                #userList {
                    border: none; /* Remove the border */
                }
            </style>
             
             <!-- List of Users -->
            <div>
                <ul id="userList" class="mt-2 list-group">
                    <?php if (!empty($added_users)): ?>
                        <?php foreach ($added_users as $user): ?>
                            <li id="<?= htmlspecialchars($user['user_name']) ?>" class="list-group-item d-flex justify-content-start align-items-center">
                                <button type="button" class="btn btn-danger btn-sm me-3" onclick="deleteUser('<?= htmlspecialchars($user['user_name']) ?>')">
                                    Delete
                                </button>
                                <span class="text-truncate" style="max-width: 80%;">
                                    - Name: <?= htmlspecialchars($user['user_name']) ?> 
                                    -- Security Level: 
                                       <?php
                                           if ($user['level'] == 0) {
                                               echo "No auth, no priv";
                                           } elseif ($user['level'] == 1) {
                                               echo "auth, no priv";
                                           } elseif ($user['level'] == 2) {
                                               echo "auth, priv";
                                           }
                                       ?>
                                    -- ACL: <?= $user['acl'] == 0 ? 'Read' : 'Read & Write'; ?>
                                    -- Views: 
                                    <?php
                                       $view_ids = array_filter(explode(',', $user['views'])); // Remove empty values
                                       if (!empty($view_ids)) {
                                           $view_ids_string = implode(',', array_map('intval', $view_ids)); 
                                       
                                           // Query to select names from the snmpv3_view table where id is in the $view_ids array
                                           $sql4 = "SELECT name FROM snmpv3_view WHERE id IN ($view_ids_string) ORDER BY id ASC";
                                           $result4 = $con->query($sql4);
                                       
                                           $view_names = [];
                                           while ($row4 = $result4->fetch_assoc()) {
                                               $view_names[] = $row4['name'];
                                           }
                                       
                                           // Display the view names
                                           echo htmlspecialchars(implode(', ', $view_names));
                                       } else {
                                           echo "No views available.";
                                       }
                                   ?>
                                </span>
                            </li>
                        <?php endforeach; ?>
                    <?php else: ?>
                        <li class="list-group-item text-muted">No Users available.</li>
                    <?php endif; ?>
                 </ul>
            </div>
        </div>
        
    </div>


<script>
    document.getElementById('snmp_security_level').addEventListener('change', toggleSecurityLevel);
    window.onload = function() {
        toggleSecurityLevel();
    };
    
    function toggleSecurityLevel() {
        const snmpSecurityLevelSelect = document.getElementById('snmp_security_level').value;
        const authalgorithmInput = document.getElementById('snmp_auth_algorithm');
        const authpasswordInput = document.getElementById('snmp_auth_password');
        const privacyalgorithmInput = document.getElementById('snmp_privacy_algorithm');
        const privacypasswordInput = document.getElementById('snmp_privacy_password');

        if (snmpSecurityLevelSelect === "0") {
            // Disable Auth Algorithm, auth password, Privacy and its password
            authalgorithmInput.disabled = true;
            authpasswordInput.disabled = true;
            privacyalgorithmInput.disabled = true;
            privacypasswordInput.disabled = true;
        } else if (snmpSecurityLevelSelect === "1") {
            // enable Auth Algorithm, auth password; disable Privacy and its password
            authalgorithmInput.disabled = false;
            authpasswordInput.disabled = false;
            privacyalgorithmInput.disabled = true;
            privacypasswordInput.disabled = true;
        } else if (snmpSecurityLevelSelect === "2") {
            //enable all
            authalgorithmInput.disabled = false;
            authpasswordInput.disabled = false;
            privacyalgorithmInput.disabled = false;
            privacypasswordInput.disabled = false;
        }
    }
</script>

<script>
function checkLimit() {
    var userList = document.getElementById("userList");
    var addButton = document.getElementById("addUserBtn");
    if (userList.getElementsByTagName("li").length >= 10) {
        addButton.disabled = true;
    } else {
        addButton.disabled = false;
    }
}
checkLimit();
</script>    
    
    
<script>
document.getElementById("snmp_user_name").addEventListener("keypress", function(event) {
        if (event.key === "Enter") {
            event.preventDefault(); // Prevent form submission if inside a form
            addUser(); // Call the function that is triggered by the button
        }
    });
    
function getCheckedViews() {
    var checkedValues = [];
    var checkboxes = document.querySelectorAll('input[name="items[]"]:checked');
    
    checkboxes.forEach(function(checkbox) {
        checkedValues.push(checkbox.value);
    });

    return checkedValues; // Returns an array of checked values
}   

function getCheckedViewsName() {
    var checkedViews = [];
    
    // Select all checked checkboxes
    var checkboxes = document.querySelectorAll(".form-check-input:checked");
    
    checkboxes.forEach(function(checkbox) {
        // Get the corresponding label text (view name)
        var label = document.querySelector("label[for='" + checkbox.id + "']");
        if (label) {
            checkedViews.push(label.textContent.trim());
        }
    });

    return checkedViews; // Returns an array of selected view names
} 

function addUser() {
    var userList = document.getElementById("userList");
    if (userList.getElementsByTagName("li").length >= 10) {
        alert("You can only add up to 10 users.");
        return;
    }
    
    var noUserMessage = userList.querySelector("li");
    if (noUserMessage && noUserMessage.textContent === "No Users available.") {
        userList.removeChild(noUserMessage); 
    }
    
    var userNameValue = document.getElementById("snmp_user_name").value.trim();
    var selectedViews = getCheckedViews().join(","); // Convert array to a comma-separated string 

    if (userNameValue === "" || selectedViews.length === 0) {
        alert("USM Name and View are required!");
        return; // Prevent adding empty
    } 
    
    // Check if the user name already exists in the list
    var existingUsers = userList.getElementsByTagName("li");
    for (var i = 0; i < existingUsers.length; i++) {
        var listItem = existingUsers[i];
        if (listItem.id === userNameValue) {
            alert("Error: Username '" + userNameValue + "' already exists.");
            return; // Prevent adding duplicate user
        }
    }

    var levelValue = document.getElementById("snmp_security_level").value.trim();
    var aclvalue = document.getElementById("snmp_user_acl").value.trim();
    
    var userSecurityText = "";
    var auth = "";
    var auth_pass = "";
    var priv = "";
    var priv_pass = "";
    if (levelValue === "1") {
        var auth = document.getElementById("snmp_auth_algorithm").value.trim();
        var auth_pass = document.getElementById("snmp_auth_password").value.trim();
        userSecurityText = "auth, no priv";
    }
    else if (levelValue === "2") {
        var auth = document.getElementById("snmp_auth_algorithm").value.trim();
        var auth_pass = document.getElementById("snmp_auth_password").value.trim();
        var priv = document.getElementById("snmp_privacy_algorithm").value.trim();
        var priv_pass = document.getElementById("snmp_privacy_password").value.trim();
        userSecurityText = "auth, priv";
    }
    else {
        userSecurityText = "no auth, no priv";   
    }
    
    var aclValueTest = aclvalue === "0" ? "Read" : "Read & Write";
    
    // Create a new list item for the added view
    var listItem = document.createElement("li");
    listItem.classList.add("list-group-item", "d-flex", "justify-content-start", "align-items-center", "mt-2");
    listItem.id = userNameValue; // Set the ID as "userNameValue"
    
    var userSpan = document.createElement("span");
    // Assigning the checked view names to a variable
    var viewNameTest = getCheckedViewsName();
    // Convert to a string (comma-separated) if needed
    var viewNameString = viewNameTest.join(", ");
    
    userSpan.textContent = "- Name: " + userNameValue + 
                           " -- Security Level: " + userSecurityText +
                           " -- ACL: " + aclValueTest + 
                           " -- Views: " + viewNameString;
                           
    userSpan.style.marginRight = "15px"; 
    userSpan.style.maxWidth = "80%"; 
    userSpan.style.overflow = "hidden";
    userSpan.style.textOverflow = "ellipsis"; 
    
    // Create Delete button
    var deleteButton = document.createElement("button");
    deleteButton.textContent = "Delete";
    deleteButton.type = "button";
    deleteButton.classList.add("btn", "btn-danger", "btn-sm", "ms-2");
    deleteButton.onclick = function () {
        deleteUser(userNameValue); // Pass the viewName and list item to delete it
    };
    listItem.appendChild(deleteButton);
    listItem.appendChild(userSpan);
    
    userList.appendChild(listItem);

    // Send the data to the database via AJAX
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "add_user.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Base parameters
    var params = "name=" + encodeURIComponent(userNameValue) + 
                 "&acl=" + encodeURIComponent(aclvalue) + 
                 "&level=" + encodeURIComponent(levelValue) +
                 "&views=" + encodeURIComponent(selectedViews);
    if (levelValue === "1") {
        params += "&auth=" + encodeURIComponent(auth) +
                  "&auth_pass=" + encodeURIComponent(auth_pass);
    }
    else if (levelValue === "2") {
        params += "&auth=" + encodeURIComponent(auth) +
                  "&auth_pass=" + encodeURIComponent(auth_pass) +
                  "&priv=" + encodeURIComponent(priv) +
                  "&priv_pass=" + encodeURIComponent(priv_pass);
    }

    // Send the request
    xhr.send(params);
    
    alert("Added a user successfully!");
    // Clear the form fields after successfully adding the user
    document.getElementById("snmp_user_name").value = "";
    document.getElementById("snmp_security_level").value = "0"; // Reset security level to default
    document.getElementById("snmp_user_acl").value = "0"; // Reset ACL to default
    document.getElementById("snmp_auth_algorithm").value = ""; // Reset auth algorithm
    document.getElementById("snmp_auth_password").value = ""; // Reset auth password
    document.getElementById("snmp_privacy_algorithm").value = ""; // Reset privacy algorithm
    document.getElementById("snmp_privacy_password").value = ""; // Reset privacy password

    // If there are checkboxes for views, you can clear them as well
    var viewCheckboxes = document.querySelectorAll("input[name='view']:checked");
    viewCheckboxes.forEach(function (checkbox) {
        checkbox.checked = false; // Uncheck all selected views
    });
}


function deleteUser(userName) {
    if (!confirm("Are you sure you want to delete this user?")) {
        return;
    }
    var listItem = document.getElementById(userName);
    // Make an AJAX request to delete the user
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "delete_user.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    xhr.onreadystatechange = function() {
        if (xhr.readyState == 4 && xhr.status == 200) {
            // If the user is successfully deleted from the database, remove the list item
            if (listItem) {
                listItem.parentNode.removeChild(listItem);
            }

            // If the list is now empty, add the "No IPs available." message
            if (userList.children.length === 0) {
                var noIpMessage = document.createElement("li");
                noUserMessage.className = "list-group-item text-muted";
                noUserMessage.textContent = "No Users available.";
                userList.appendChild(noIpMessage);
            }
        }
    };
    xhr.send("name=" + encodeURIComponent(userName));
}

</script>  

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>