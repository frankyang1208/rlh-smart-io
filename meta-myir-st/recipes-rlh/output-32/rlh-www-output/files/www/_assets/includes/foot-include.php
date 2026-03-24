<script src="_assets/js/jquery.min.js"></script>
<script src="_assets/js/jquery.dataTables.min.js"></script>
<script src="_assets/js/bootstrap.bundle.min.js"></script>
<script src="_assets/js/bootadmin.min.js"></script>

<script>
$(document).ready(function() {
    
    // data table
    //$('#event_log_table').DataTable( {
	//    'order': [ 0, 'desc' ], // we want the table initially sorted by the date column descending
	//    stateSave: false, // we don't want the table state to be saved on reload
	//    'pageLength': 10, // we want to start with 10 rows per page
    //    initComplete: function () {
    //        this.api().columns().every( function () {
    //            var column = this;
    //            var select = $('<select><option value=""></option></select>')
    //                .appendTo( $(column.footer()).empty() )
    //                //.appendTo( $(column.header()) )
    //                .on( 'change', function () {
    //                    var val = $.fn.dataTable.util.escapeRegex(
    //                        $(this).val()
    //                    );
    //
    //                    column
    //                        .search( val ? '^'+val+'$' : '', true, false )
    //                        .draw();
    //                } );
    //
    //            column.data().unique().sort().each( function ( d, j ) {
    //                select.append( '<option value="'+d+'">'+d+'</option>' )
    //            } );
    //        } );
    //    }
    //} );
    //
    //$('#event_log_table_wrapper select').addClass('form-control');
    
    $('#event_log_table').DataTable( {
        'order': [ 0, 'desc' ],
        stateSave: false,
        'pageLength': 10,
        
        // 只显示需要的选项，最大到150
        "lengthMenu": [[10, 25, 50, 100, 150], [10, 25, 50, 100, 150]],
        
        // 或者显示"All"选项，表示显示所有记录（最多150条）
        // "lengthMenu": [[10, 25, 50, 100, -1], [10, 25, 50, 100, "All"]],
        
        initComplete: function () {
            this.api().columns().every( function () {
                var column = this;
                var select = $('<select><option value=""></option></select>')
                    .appendTo( $(column.footer()).empty() )
                    .on( 'change', function () {
                        var val = $.fn.dataTable.util.escapeRegex(
                            $(this).val()
                        );
 
                        column
                            .search( val ? '^'+val+'$' : '', true, false )
                            .draw();
                    } );
 
                column.data().unique().sort().each( function ( d, j ) {
                    select.append( '<option value="'+d+'">'+d+'</option>' )
                } );
            } );
        }
    } );
    
    $('#event_log_table_wrapper select').addClass('form-control');
    
    
    // uncheck and disable alarm box when enabled box is not checked (system-pairing.php page)
    $('#system_pairing_enable_system_pairing').change(function() {
        if (this.checked == false) {
            $('#system_pairing_activate_system_alarm').prop('checked', false);
            $('#system_pairing_activate_system_alarm').attr('disabled', true);
        }
        else {
            $('#system_pairing_activate_system_alarm').attr('disabled', false);
        }
    });
    
    
    // file upload
    $('#upload_file_button').click(function() {
        var fd = new FormData();
        var files = $('#file_to_upload')[0].files[0];

        fd.append('file',files);

        $.ajax({
            url:'upload.php',
            type:'post',
            data:fd,
            contentType: false,
            processData: false,
            success:function(response) {
                if(response != 0) {
                    //alert('File successfully uploaded');
                    $('#success-modal').modal('show');
                } 
                else {
	                //alert('File successfully uploaded');
                    $('#failure-modal').modal('show');
                }
            }
        });
    });
    
} );
</script>

</body>
</html>