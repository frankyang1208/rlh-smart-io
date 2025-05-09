TYPE=TRIGGERS
triggers='CREATE DEFINER=`root`@`localhost` TRIGGER delete_old_event_log\nAFTER INSERT ON event_log\nFOR EACH ROW\nBEGIN\n    DECLARE total_event_log_rows INT;\n    DECLARE rows_to_delete_event_log INT;\n\n    \n    SELECT COUNT(*) INTO total_event_log_rows FROM event_log;\n\n    \n    SET rows_to_delete_event_log = total_event_log_rows - 150;\n\n    \n    IF total_event_log_rows > 150 THEN\n        DELETE FROM event_log\n        WHERE id IN (\n            SELECT id FROM (\n                SELECT id FROM event_log ORDER BY id ASC LIMIT rows_to_delete_event_log\n            ) AS subquery\n        );\n    END IF;\nEND'
sql_modes=1411383296
definers='root@localhost'
client_cs_names='latin1'
connection_cl_names='latin1_swedish_ci'
db_cl_names='latin1_swedish_ci'
created=174587380870
