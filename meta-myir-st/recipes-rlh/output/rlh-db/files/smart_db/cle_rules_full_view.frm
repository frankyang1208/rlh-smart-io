TYPE=VIEW
query=select `r`.`id` AS `id`,`r`.`output_id` AS `output_id`,`o`.`name` AS `relay_name`,`o`.`status` AS `current_status`,`r`.`source_protocol` AS `source_protocol`,`r`.`logic_operator` AS `logic_operator`,`r`.`action` AS `action`,`r`.`action_value` AS `action_value`,`r`.`priority` AS `priority`,`r`.`is_enabled` AS `is_enabled`,`r`.`cooldown_seconds` AS `cooldown_seconds`,`r`.`last_triggered_at` AS `last_triggered_at` from (`smart_db`.`cle_rules` `r` join `smart_db`.`output` `o` on(`r`.`output_id` = `o`.`id`)) order by `r`.`priority` desc
md5=97bf812aa8fd5b50b287488e0db8a586
updatable=1
algorithm=0
definer_user=root
definer_host=localhost
suid=1
with_check_option=0
timestamp=2026-06-05 21:37:26
create-version=2
source=select `r`.`id` AS `id`,`r`.`output_id` AS `output_id`,`o`.`name` AS `relay_name`,`o`.`status` AS `current_status`,`r`.`source_protocol` AS `source_protocol`,`r`.`logic_operator` AS `logic_operator`,`r`.`action` AS `action`,`r`.`action_value` AS `action_value`,`r`.`priority` AS `priority`,`r`.`is_enabled` AS `is_enabled`,`r`.`cooldown_seconds` AS `cooldown_seconds`,`r`.`last_triggered_at` AS `last_triggered_at` from (`cle_rules` `r` join `output` `o` on(`r`.`output_id` = `o`.`id`)) order by `r`.`priority` desc
client_cs_name=latin1
connection_cl_name=latin1_swedish_ci
view_body_utf8=select `r`.`id` AS `id`,`r`.`output_id` AS `output_id`,`o`.`name` AS `relay_name`,`o`.`status` AS `current_status`,`r`.`source_protocol` AS `source_protocol`,`r`.`logic_operator` AS `logic_operator`,`r`.`action` AS `action`,`r`.`action_value` AS `action_value`,`r`.`priority` AS `priority`,`r`.`is_enabled` AS `is_enabled`,`r`.`cooldown_seconds` AS `cooldown_seconds`,`r`.`last_triggered_at` AS `last_triggered_at` from (`smart_db`.`cle_rules` `r` join `smart_db`.`output` `o` on(`r`.`output_id` = `o`.`id`)) order by `r`.`priority` desc
mariadb-version=100704
