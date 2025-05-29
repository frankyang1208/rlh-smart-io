TYPE=TRIGGERS
triggers='CREATE DEFINER=`root`@`localhost` TRIGGER delete_old_email_content\nAFTER INSERT ON email_content\nFOR EACH ROW\nBEGIN\n    DECLARE total_email_content_rows INT;\n    DECLARE rows_to_delete_email_content INT;\n\n    \n    SELECT COUNT(*) INTO total_email_content_rows FROM email_content;\n\n    \n    SET rows_to_delete_email_content = total_email_content_rows - 20;\n\n    \n    IF total_email_content_rows > 20 THEN\n        DELETE FROM email_content\n        WHERE id IN (\n            SELECT id FROM (\n                SELECT id FROM email_content ORDER BY id ASC LIMIT rows_to_delete_email_content\n            ) AS subquery\n        );\n    END IF;\nEND'
sql_modes=1411383296
definers='root@localhost'
client_cs_names='latin1'
connection_cl_names='latin1_swedish_ci'
db_cl_names='latin1_swedish_ci'
created=174587380185
