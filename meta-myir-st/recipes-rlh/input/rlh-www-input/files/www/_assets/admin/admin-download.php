<?php
    session_start();
    // Set necessary headers for downloading the file
    header('Content-Type: application/sql');
    header('Content-Disposition: attachment; filename="smart_db.sql"');
    header('Pragma: no-cache');
    header('Expires: 0');
    
    // Start output buffering
    ob_start();
    
    // MySQL dump command
    $command = "mysqldump -uroot -prlh@admin smart_db --ignore-table=smart_db.network";
    
    // Run the command and output directly to the browser
    passthru($command);
    
    // Flush the buffer to the browser
    ob_end_flush();
    
    
    exit;
?>