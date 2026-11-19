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
$sql = "SELECT * FROM snmpv3_view;";
$results = mysqli_query($con, $sql);

$added_views = [];
if ($results) {
    while ($row = mysqli_fetch_assoc($results)) {
        $added_views[] = $row; //  Each row is a numeric array
    }
} else {
    // Debugging: Check if query executed successfully
    echo "Error fetching data from snmpv3_view table: " . mysqli_error($con);
}
?>

<?php require '_assets/includes/head-include.php'; ?>

<title>SNMP View Configuration</title>
</head>
<body class="bg-light">

    <?php require '_assets/includes/topnav-include.php'; ?>

    <div class="d-flex">
        
        <?php require '_assets/includes/sidenav-include.php'; ?>

        <div class="content p-4">
            <h2 class="mb-4">SNMP View Configuration
                <!-- Help link to manual -->
                <a href="manual.php?page=snmp.html" class="btn btn-sm btn-outline-info ml-2">
                    <i class="fas fa-question-circle"></i> Help
                </a>
            </h2>
			<div class="card mb-4">
		        <div class="card-header bg-white font-weight-bold">
		            Configure New View
		        </div>
		        
		        <div class="card-body">
                 <div class="form-group row">
                     <label for="snmp_view_name" class="col-sm-2 col-form-label">View Name:</label>
                     <div class="col-sm-10">
                         <input type="text" maxlength="50" class="form-control" id="snmp_view_name" name="snmp_view_name" value="<?php //echo $snmp_view_name; ?>">
                     </div>
                 </div>
             
                 <div class="form-group row">
                     <label for="snmp_view_type" class="col-sm-2 col-form-label">View Type:</label>
                     <div class="col-sm-10">
                         <select class="form-control default_select" id="snmp_view_type" name="snmp_view_type">
                             <option id="snmp_view_type1" value="0" <?php //echo $chosen5; ?>>Included</option>
                             <option id="snmp_view_type2" value="1" <?php //echo $chosen6; ?>>Excluded</option>
                         </select>
                     </div>
                 </div>
             
                 <div class="form-group row">
                     <label for="snmp_oid" class="col-sm-2 col-form-label">OID Subtree:</label>
                     <div class="col-sm-10">
                         <input type="text" maxlength="90" class="form-control" id="snmp_oid" name="snmp_oid" value="<?php //echo $snmp_user_oid; ?>">
                     </div>
                 </div>
             
                 <div class="card-footer bg-white">
                     <button type="button" class="btn btn-primary btn-lg" id="addViewBtn" onclick="addView()">Add</button>
                 </div>
            </div>
             
            <!-- Configured Views Info -->
            <div class="card mb-4">
                 <div class="card-header bg-white font-weight-bold">
                     Configured Views
                 </div>
            </div>
            
            <style>
                .list-group-item {
                    border: none; /* Remove the border from list items */
                }
                #viewList {
                    border: none; /* Remove the border */
                }
            </style>
             
            <!-- List of Views -->
            <div>
                 <ul id="viewList" class="card mb-4">
                     <?php if (!empty($added_views)): ?>
                         <?php foreach ($added_views as $view): ?>
                             <li id="<?= htmlspecialchars($view['name']) ?>" class="list-group-item d-flex justify-content-start align-items-center">
                                 <button type="button" class="btn btn-danger btn-sm me-3" onclick="deleteView('<?= htmlspecialchars($view['name']) ?>')">
                                     Delete
                                 </button>
                                 <span class="text-truncate" style="max-width: 80%;">
                                     - Name: <?= htmlspecialchars($view['name']) ?> 
                                     - Type: <?= $view['type'] == 0 ? 'Included' : 'Excluded'; ?>
                                     - OID: <?= htmlspecialchars($view['oid']) ?>
                                 </span>
                             </li>
                         <?php endforeach; ?>
                     <?php else: ?>
                         <li class="list-group-item text-muted">No Views available.</li>
                     <?php endif; ?>
                 </ul>
            </div>
        </div>
        
    </div>
    
<script>
function checkLimit() {
    var viewList = document.getElementById("viewList");
    var addButton = document.getElementById("addViewBtn");
    if (viewList.getElementsByTagName("li").length >= 5) {
        addButton.disabled = true;
    } else {
        addButton.disabled = false;
    }
}
checkLimit();
</script>    
    
    
<script>
document.getElementById("snmp_oid").addEventListener("keypress", function(event) {
        if (event.key === "Enter") {
            event.preventDefault(); // Prevent form submission if inside a form
            addView(); // Call the function that is triggered by the button
        }
    });

function addView() {
    var viewList = document.getElementById("viewList");
    if (viewList.getElementsByTagName("li").length >= 5) {
        alert("You can only add up to 5 views.");
        return;
    }
    
    var noViewMessage = viewList.querySelector("li");
    if (noViewMessage && noViewMessage.textContent === "No Views available.") {
        viewList.removeChild(noViewMessage); 
    }
    
    var viewNameValue = document.getElementById("snmp_view_name").value.trim();
    var viewTypeValue = document.getElementById("snmp_view_type").value.trim();
    var snmpOidValue = document.getElementById("snmp_oid").value.trim();
    
    if (viewNameValue === "" || snmpOidValue === "") {
        alert("Name and OID are required!");
        return; // Prevent adding empty
    }
    
    // Check if the user name already exists in the list
    var existingViews = viewList.getElementsByTagName("li");
    for (var i = 0; i < existingViews.length; i++) {
        var listItem = existingViews[i];
        if (listItem.id === viewNameValue) {
            alert("Error: View '" + viewNameValue + "' already exists.");
            return; // Prevent adding duplicate user
        }
    }
    
    // Create a new list item for the added view
    var listItem = document.createElement("li");
    listItem.classList.add("list-group-item", "d-flex", "justify-content-start", "align-items-center", "mt-2");
    listItem.id = viewNameValue; // Set the ID as "viewNameValue"
    
    var viewSpan = document.createElement("span");
    var viewTypeText = (viewTypeValue == 0) ? "Included" : "Excluded";
    viewSpan.textContent = "- Name: " + viewNameValue + " - Type: " + viewTypeText + " - OID: " + snmpOidValue;
    viewSpan.style.marginRight = "15px"; // Adjust spacing between the OID and Delete button
    viewSpan.style.maxWidth = "80%"; // Adjust max width for text overflow handling
    viewSpan.style.overflow = "hidden";
    viewSpan.style.display = "inline-block"; // Use inline-block for the element
    viewSpan.style.textOverflow = "ellipsis"; // Add ellipsis if content overflows
    
    // Create Delete button
    var deleteButton = document.createElement("button");
    deleteButton.textContent = "Delete";
    deleteButton.type = "button";
    deleteButton.classList.add("btn", "btn-danger", "btn-sm", "ms-2");
    deleteButton.onclick = function () {
        deleteView(viewNameValue); // Pass the viewName and list item to delete it
    };
    listItem.appendChild(deleteButton);
    listItem.appendChild(viewSpan);
    
    viewList.appendChild(listItem);

    // Send the data to the database via AJAX
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "add_view.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Create request body
    var params = "name=" + encodeURIComponent(viewNameValue) + "&type=" + encodeURIComponent(viewTypeValue) + "&oid=" + encodeURIComponent(snmpOidValue);
    // Send the request
    xhr.send(params);

    // Clear the input fields after submission
    viewName.value = "";
    snmpOid.value = "";
}


function deleteView(viewNameValue) {
    // Find the list item (li) for the IP
    var listItem = document.getElementById(viewNameValue);
    
    // Send the IP to be deleted from the database via AJAX
    var xhr = new XMLHttpRequest();
    xhr.open("POST", "delete_view.php", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
    xhr.onreadystatechange = function() {
        if (xhr.readyState == 4 && xhr.status == 200) {
            // If the IP is successfully deleted from the database, remove the list item
            if (listItem) {
                listItem.parentNode.removeChild(listItem);
            }

            // If the list is now empty, add the "No IPs available." message
            if (viewList.children.length === 0) {
                var noIpMessage = document.createElement("li");
                noViewMessage.className = "list-group-item text-muted";
                noViewMessage.textContent = "No Views available.";
                viewList.appendChild(noIpMessage);
            }
        }
    };
    xhr.send("name=" + encodeURIComponent(viewNameValue));
}

</script>    
    
    
    

<?php $con->close(); ?>
    
<?php require '_assets/includes/foot-include.php'; ?>