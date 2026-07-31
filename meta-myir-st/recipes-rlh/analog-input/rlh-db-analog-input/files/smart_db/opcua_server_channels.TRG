TYPE=TRIGGERS
triggers='CREATE DEFINER=`root`@`localhost` TRIGGER IF NOT EXISTS log_channel_state_change\nAFTER UPDATE ON opcua_server_channels\nFOR EACH ROW\nBEGIN\n    IF OLD.current_state != NEW.current_state THEN\n        INSERT INTO opcua_server_channel_history (channel_number, previous_state, new_state, changed_by)\n        VALUES (NEW.channel_number, OLD.current_state, NEW.current_state, \'system\');\n    END IF;\nEND'
sql_modes=1411383296
definers='root@localhost'
client_cs_names='latin1'
connection_cl_names='latin1_swedish_ci'
db_cl_names='latin1_swedish_ci'
created=175493459177
