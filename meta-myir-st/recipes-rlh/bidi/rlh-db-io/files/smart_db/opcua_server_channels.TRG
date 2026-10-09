TYPE=TRIGGERS
triggers='CREATE DEFINER=`root`@`localhost` TRIGGER IF NOT EXISTS log_channel_state_change\nAFTER UPDATE ON opcua_server_channels\nFOR EACH ROW\nBEGIN\n    IF OLD.current_state != NEW.current_state THEN\n        INSERT INTO opcua_server_channel_history (\n            channel_number,\n            previous_state,\n            new_state,\n            changed_by\n        )\n        VALUES (\n            NEW.channel_number,\n            OLD.current_state,\n            NEW.current_state,\n            \'system\'\n        );\n    END IF;\nEND'
sql_modes=1411383296
definers='root@localhost'
client_cs_names='latin1'
connection_cl_names='latin1_swedish_ci'
db_cl_names='latin1_swedish_ci'
created=179139315293
