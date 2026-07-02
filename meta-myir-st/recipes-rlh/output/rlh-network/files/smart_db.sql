-- MariaDB dump 10.19  Distrib 10.7.4-MariaDB, for Linux (arm)
--
-- Host: localhost    Database: smart_db
-- ------------------------------------------------------
-- Server version	10.7.4-MariaDB

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `accounts`
--

DROP TABLE IF EXISTS `accounts`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `accounts` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enable` int(11) NOT NULL,
  `username` varchar(50) NOT NULL,
  `password` varchar(255) NOT NULL,
  `role` varchar(100) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `accounts`
--

LOCK TABLES `accounts` WRITE;
/*!40000 ALTER TABLE `accounts` DISABLE KEYS */;
INSERT INTO `accounts` VALUES
(1,1,'admin','$2y$10$OqP1ial8BeNT6qvV3XlAU.xvz1hhgaGWSoEo6B1LSLmXovMlw7aJq','Admin'),
(2,0,'guest','$2y$10$IZT.Z/UxW7YiJfCU4QW52ejDefWk1V4XXbXr.g/qST16vpI/WLLqq','Guest');
/*!40000 ALTER TABLE `accounts` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `auth_8021x`
--

DROP TABLE IF EXISTS `auth_8021x`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `auth_8021x` (
  `enable` tinyint(4) DEFAULT NULL,
  `eap` varchar(10) DEFAULT NULL,
  `inner_auth` varchar(10) DEFAULT NULL,
  `user_id` varchar(100) DEFAULT NULL,
  `user_password` varchar(250) DEFAULT NULL,
  `port1` tinyint(4) DEFAULT NULL,
  `anonymous_id` varchar(50) DEFAULT NULL,
  `port1_status` varchar(50) DEFAULT NULL,
  `port2` tinyint(4) DEFAULT NULL,
  `port2_status` varchar(50) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `auth_8021x`
--

LOCK TABLES `auth_8021x` WRITE;
/*!40000 ALTER TABLE `auth_8021x` DISABLE KEYS */;
INSERT INTO `auth_8021x` VALUES
(1,'TTLS','MSCHAPV2','testuser','1234567890',0,'rlh','DISCONNECTED',0,NULL);
/*!40000 ALTER TABLE `auth_8021x` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `certificate`
--

DROP TABLE IF EXISTS `certificate`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `certificate` (
  `http` tinyint(4) DEFAULT NULL,
  `http1` tinyint(4) DEFAULT NULL,
  `http2` tinyint(4) DEFAULT NULL,
  `input` tinyint(4) DEFAULT NULL,
  `input1` tinyint(4) DEFAULT NULL,
  `input2` tinyint(4) DEFAULT NULL,
  `dnp` tinyint(4) DEFAULT NULL,
  `dnp1` tinyint(4) DEFAULT NULL,
  `dnp2` tinyint(4) DEFAULT NULL,
  `radius` tinyint(4) DEFAULT NULL,
  `radius1` tinyint(4) DEFAULT NULL,
  `radius2` tinyint(4) DEFAULT NULL,
  `wpa` tinyint(4) DEFAULT NULL,
  `wpa1` tinyint(4) DEFAULT NULL,
  `wpa2` tinyint(4) DEFAULT NULL,
  `mqtt` tinyint(4) DEFAULT NULL,
  `mqtt1` tinyint(4) DEFAULT NULL,
  `mqtt2` tinyint(4) DEFAULT NULL,
  `broker` tinyint(4) DEFAULT NULL,
  `broker1` tinyint(4) DEFAULT NULL,
  `broker2` tinyint(4) DEFAULT NULL,
  `dds_sub` tinyint(4) DEFAULT 0,
  `dds_sub1` tinyint(4) DEFAULT 0,
  `dds_sub2` tinyint(4) DEFAULT 0,
  `dds_pub` tinyint(4) DEFAULT 0,
  `dds_pub1` tinyint(4) DEFAULT 0,
  `dds_pub2` tinyint(4) DEFAULT 0,
  `opcua` tinyint(4) DEFAULT 0,
  `opcua1` tinyint(4) DEFAULT 0,
  `opcua2` tinyint(4) DEFAULT 0
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `certificate`
--

LOCK TABLES `certificate` WRITE;
/*!40000 ALTER TABLE `certificate` DISABLE KEYS */;
INSERT INTO `certificate` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0);
/*!40000 ALTER TABLE `certificate` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `cle_conditions`
--

DROP TABLE IF EXISTS `cle_conditions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `cle_conditions` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `rule_id` int(10) unsigned NOT NULL,
  `protocol` enum('mqtt','dds','opcua','rest-api') NOT NULL,
  `field_path` varchar(255) NOT NULL COMMENT 'JSON path like "temperature" or "sensor.temp"',
  `operator` enum('>','>=','<','<=','==','!=','contains','starts_with','ends_with','changed') NOT NULL,
  `value` text DEFAULT NULL COMMENT 'Value to compare against',
  `data_type` enum('number','string','boolean') NOT NULL DEFAULT 'number',
  PRIMARY KEY (`id`),
  KEY `idx_rule_id` (`rule_id`),
  KEY `idx_protocol_field` (`protocol`,`field_path`(100))
) ENGINE=MyISAM AUTO_INCREMENT=26 DEFAULT CHARSET=utf8mb4 COMMENT='Conditions for each rule';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_conditions`
--

LOCK TABLES `cle_conditions` WRITE;
/*!40000 ALTER TABLE `cle_conditions` DISABLE KEYS */;
INSERT INTO `cle_conditions` VALUES
(23,21,'mqtt','temperature','>','30','number'),
(25,22,'rest-api','temperature','<','100','number');
/*!40000 ALTER TABLE `cle_conditions` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `cle_incoming_messages`
--

DROP TABLE IF EXISTS `cle_incoming_messages`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `cle_incoming_messages` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `protocol` enum('mqtt','dds','opcua','rest-api') NOT NULL COMMENT 'Source protocol',
  `payload` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_bin NOT NULL COMMENT 'Complete message payload with all fields' CHECK (json_valid(`payload`)),
  `processed` tinyint(1) NOT NULL DEFAULT 0 COMMENT '0=Not processed, 1=Processed by CLE',
  `received_at` timestamp NOT NULL DEFAULT current_timestamp() COMMENT 'When message was received',
  PRIMARY KEY (`id`),
  KEY `idx_protocol_processed` (`protocol`,`processed`,`received_at`),
  KEY `idx_processed_received` (`processed`,`received_at`),
  KEY `idx_received_at` (`received_at`)
) ENGINE=MyISAM AUTO_INCREMENT=747 DEFAULT CHARSET=latin1 COMMENT='All incoming messages from MQTT/DDS/OPC-UA subscribers';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_incoming_messages`
--

LOCK TABLES `cle_incoming_messages` WRITE;
/*!40000 ALTER TABLE `cle_incoming_messages` DISABLE KEYS */;
INSERT INTO `cle_incoming_messages` VALUES
(727,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel7\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(740,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel2\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(734,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel5\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(741,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel3\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(725,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel5\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(724,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel4\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(718,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel6\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:31:16\"}',0,'2026-06-30 19:31:16'),
(739,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel1\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(729,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel1\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:42\"}',0,'2026-06-30 19:36:42'),
(738,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel1\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:44:12\"}',0,'2026-06-30 19:44:12'),
(743,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel5\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(736,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel7\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(744,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel6\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(745,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel7\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(746,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel8\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49'),
(733,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel4\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(730,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel1\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(722,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel2\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(723,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel3\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(726,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel6\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(715,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel3\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:31:16\"}',0,'2026-06-30 19:31:16'),
(728,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel8\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(731,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel2\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(735,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel6\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(737,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel8\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(716,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel4\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:31:16\"}',0,'2026-06-30 19:31:16'),
(719,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel7\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:31:16\"}',0,'2026-06-30 19:31:16'),
(721,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel1\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:36:00\"}',0,'2026-06-30 19:36:00'),
(732,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel3\",\"value\":\"false\",\"timestamp\":\"2026-06-30 12:43:52\"}',0,'2026-06-30 19:43:52'),
(742,'opcua','{\"server_uri\":\"opc.tcp://192.168.1.201:4840\",\"node_id\":\"ns=2;s=Channel4\",\"value\":\"true\",\"timestamp\":\"2026-06-30 12:47:49\"}',0,'2026-06-30 19:47:49');
/*!40000 ALTER TABLE `cle_incoming_messages` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `cle_rules`
--

DROP TABLE IF EXISTS `cle_rules`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `cle_rules` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `output_id` int(11) NOT NULL COMMENT 'References output.id (relay)',
  `source_protocol` enum('mqtt','dds','opcua','rest-api','any') NOT NULL DEFAULT 'any',
  `logic_operator` enum('AND','OR','XOR') NOT NULL DEFAULT 'AND',
  `action` enum('set_on','set_off','toggle','pulse','activate','deactivate','pulse_on','pulse_off') NOT NULL DEFAULT 'set_on',
  `action_value` varchar(50) DEFAULT NULL COMMENT 'For pulse duration in seconds',
  `priority` int(11) NOT NULL DEFAULT 0 COMMENT 'Higher = executes first',
  `is_enabled` tinyint(1) NOT NULL DEFAULT 1,
  `cooldown_seconds` int(11) NOT NULL DEFAULT 0 COMMENT 'Min seconds between triggers',
  `last_triggered_at` timestamp NULL DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_output_id` (`output_id`),
  KEY `idx_enabled` (`is_enabled`),
  KEY `idx_priority` (`priority`),
  KEY `idx_protocol` (`source_protocol`)
) ENGINE=MyISAM AUTO_INCREMENT=23 DEFAULT CHARSET=utf8mb4 COMMENT='CLE Rules';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_rules`
--

LOCK TABLES `cle_rules` WRITE;
/*!40000 ALTER TABLE `cle_rules` DISABLE KEYS */;
INSERT INTO `cle_rules` VALUES
(21,1,'mqtt','AND','set_on','1',1,1,5,NULL),
(22,1,'rest-api','AND','toggle','0',1,1,0,'2026-06-10 17:37:08');
/*!40000 ALTER TABLE `cle_rules` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Temporary table structure for view `cle_rules_full_view`
--

DROP TABLE IF EXISTS `cle_rules_full_view`;
/*!50001 DROP VIEW IF EXISTS `cle_rules_full_view`*/;
SET @saved_cs_client     = @@character_set_client;
SET character_set_client = utf8;
/*!50001 CREATE TABLE `cle_rules_full_view` (
  `id` tinyint NOT NULL,
  `output_id` tinyint NOT NULL,
  `relay_name` tinyint NOT NULL,
  `current_status` tinyint NOT NULL,
  `source_protocol` tinyint NOT NULL,
  `logic_operator` tinyint NOT NULL,
  `action` tinyint NOT NULL,
  `action_value` tinyint NOT NULL,
  `priority` tinyint NOT NULL,
  `is_enabled` tinyint NOT NULL,
  `cooldown_seconds` tinyint NOT NULL,
  `last_triggered_at` tinyint NOT NULL
) ENGINE=MyISAM */;
SET character_set_client = @saved_cs_client;

--
-- Table structure for table `connection_status`
--

DROP TABLE IF EXISTS `connection_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `connection_status` (
  `id` int(11) NOT NULL DEFAULT 1,
  `tcp_bitmask` int(10) unsigned DEFAULT 0,
  `mqtt_bitmask` int(10) unsigned DEFAULT 0,
  `dds_bitmask` int(10) unsigned DEFAULT 0,
  `opcua_bitmask` int(11) DEFAULT 0,
  `overall_bitmask` int(10) unsigned DEFAULT 0,
  `last_update` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `connection_status`
--

LOCK TABLES `connection_status` WRITE;
/*!40000 ALTER TABLE `connection_status` DISABLE KEYS */;
INSERT INTO `connection_status` VALUES
(1,0,0,0,155,255,'2026-06-30 18:35:18');
/*!40000 ALTER TABLE `connection_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `date_time`
--

DROP TABLE IF EXISTS `date_time`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `date_time` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `date_time` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `random_value` int(11) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `date_time`
--

LOCK TABLES `date_time` WRITE;
/*!40000 ALTER TABLE `date_time` DISABLE KEYS */;
INSERT INTO `date_time` VALUES
(1,'2019-08-27 18:02:39',1567108292);
/*!40000 ALTER TABLE `date_time` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `dds_config`
--

DROP TABLE IF EXISTS `dds_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `dds_config` (
  `id` int(11) NOT NULL,
  `enable` tinyint(1) NOT NULL DEFAULT 1,
  `domain_id` int(11) NOT NULL DEFAULT 42,
  `topic` varchar(255) NOT NULL,
  `data_type` varchar(20) NOT NULL,
  `reliability` enum('BEST_EFFORT','RELIABLE') NOT NULL DEFAULT 'RELIABLE',
  `durability` enum('VOLATILE','TRANSIENT_LOCAL') NOT NULL DEFAULT 'TRANSIENT_LOCAL',
  `deadline` int(11) NOT NULL DEFAULT 0,
  `pub_participant` varchar(255) NOT NULL,
  `sub_participant` varchar(255) NOT NULL,
  `pub_default_payload` varchar(255) DEFAULT NULL,
  `pub_publish_rate` int(11) DEFAULT 1000,
  `transport` varchar(20) NOT NULL DEFAULT 'RTPS_UDP',
  `legacy_alarm` tinyint(1) DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `dds_config`
--

LOCK TABLES `dds_config` WRITE;
/*!40000 ALTER TABLE `dds_config` DISABLE KEYS */;
INSERT INTO `dds_config` VALUES
(1,0,42,'device/relay/1/state','int','RELIABLE','TRANSIENT_LOCAL',100,'Publisher1','Subscriber456','1237',1,'RTPS_UDP',0);
/*!40000 ALTER TABLE `dds_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `dds_publisher_status`
--

DROP TABLE IF EXISTS `dds_publisher_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `dds_publisher_status` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `publisher_name` varchar(100) NOT NULL,
  `domain_id` int(11) DEFAULT 42,
  `topic` varchar(100) DEFAULT 'device/relay/1/state',
  `port_status` int(10) unsigned DEFAULT 0,
  `mapping_mask` int(10) unsigned DEFAULT 0,
  `status` enum('online','offline','stale') DEFAULT 'offline',
  `last_seen` datetime DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `first_seen` datetime DEFAULT current_timestamp(),
  `messages_received` int(11) DEFAULT 0,
  `last_port_status_bin` varchar(32) DEFAULT NULL,
  `last_mapping_mask_bin` varchar(32) DEFAULT NULL,
  `channel_count` int(11) DEFAULT 0,
  PRIMARY KEY (`id`),
  UNIQUE KEY `publisher_name` (`publisher_name`),
  KEY `idx_status` (`status`),
  KEY `idx_last_seen` (`last_seen`),
  KEY `idx_publisher_name` (`publisher_name`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `dds_publisher_status`
--

LOCK TABLES `dds_publisher_status` WRITE;
/*!40000 ALTER TABLE `dds_publisher_status` DISABLE KEYS */;
/*!40000 ALTER TABLE `dds_publisher_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `device_hosts`
--

DROP TABLE IF EXISTS `device_hosts`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `device_hosts` (
  `name` varchar(100) NOT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `device_hosts`
--

LOCK TABLES `device_hosts` WRITE;
/*!40000 ALTER TABLE `device_hosts` DISABLE KEYS */;
INSERT INTO `device_hosts` VALUES
('smartoutput');
/*!40000 ALTER TABLE `device_hosts` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `digital_inputs`
--

DROP TABLE IF EXISTS `digital_inputs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `digital_inputs` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `input_number` int(11) NOT NULL,
  `enabled` tinyint(1) NOT NULL DEFAULT 0,
  `name` varchar(100) NOT NULL DEFAULT '',
  `trigger_relay` int(11) NOT NULL DEFAULT 0,
  `trigger_action` enum('toggle','on','off') NOT NULL DEFAULT 'toggle',
  `debounce_ms` int(11) NOT NULL DEFAULT 50,
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_input` (`input_number`)
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb4;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `digital_inputs`
--

LOCK TABLES `digital_inputs` WRITE;
/*!40000 ALTER TABLE `digital_inputs` DISABLE KEYS */;
INSERT INTO `digital_inputs` VALUES
(1,1,0,'Digital Input 1',1,'toggle',50),
(2,2,0,'Digital Input 2',2,'toggle',50),
(3,3,0,'Digital Input 3',3,'toggle',50),
(4,4,0,'Digital Input 4',4,'toggle',50),
(5,5,0,'Digital Input 5',5,'toggle',50),
(6,6,0,'Digital Input 6',6,'toggle',50),
(7,7,0,'Digital Input 7',7,'toggle',50),
(8,8,0,'Digital Input 8',8,'toggle',50);
/*!40000 ALTER TABLE `digital_inputs` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `dnp`
--

DROP TABLE IF EXISTS `dnp`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `dnp` (
  `link` tinyint(4) NOT NULL DEFAULT 0,
  `dnp_port` int(11) DEFAULT NULL,
  `src_addr` int(11) DEFAULT NULL,
  `dst_addr` int(11) DEFAULT NULL,
  `timeout` int(11) DEFAULT NULL,
  `di` tinyint(4) DEFAULT NULL,
  `unsolicited` tinyint(4) DEFAULT NULL,
  `synctime` tinyint(4) DEFAULT NULL,
  `static_type` tinyint(4) DEFAULT NULL,
  `event_type` tinyint(4) DEFAULT NULL,
  `crypto` tinyint(4) DEFAULT NULL,
  `connection` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `dnp`
--

LOCK TABLES `dnp` WRITE;
/*!40000 ALTER TABLE `dnp` DISABLE KEYS */;
INSERT INTO `dnp` VALUES
(0,20000,4,3,5000,3,1,1,1,2,0,0);
/*!40000 ALTER TABLE `dnp` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `email_cnf`
--

DROP TABLE IF EXISTS `email_cnf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `email_cnf` (
  `email` tinyint(4) NOT NULL DEFAULT 0,
  `encrpt` tinyint(4) NOT NULL DEFAULT 1,
  `onsave` tinyint(4) NOT NULL DEFAULT 0,
  `server` varchar(100) DEFAULT NULL,
  `email_port` int(11) DEFAULT NULL,
  `username` varchar(100) DEFAULT NULL,
  `password` varchar(30) DEFAULT NULL,
  `sender` varchar(100) DEFAULT NULL,
  `receiver` varchar(200) DEFAULT NULL,
  `cc` varchar(200) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `email_cnf`
--

LOCK TABLES `email_cnf` WRITE;
/*!40000 ALTER TABLE `email_cnf` DISABLE KEYS */;
INSERT INTO `email_cnf` VALUES
(0,0,1,NULL,25,NULL,NULL,NULL,NULL,NULL);
/*!40000 ALTER TABLE `email_cnf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `email_content`
--

DROP TABLE IF EXISTS `email_content`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `email_content` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `t_email` tinyint(4) DEFAULT NULL,
  `when` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `email_subject` varchar(160) DEFAULT NULL,
  `body` varchar(900) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=143 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `email_content`
--

LOCK TABLES `email_content` WRITE;
/*!40000 ALTER TABLE `email_content` DISABLE KEYS */;
INSERT INTO `email_content` VALUES
(118,NULL,'2026-05-19 18:49:59','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(119,NULL,'2026-05-19 18:54:25','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(115,NULL,'2026-05-19 18:29:56','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(142,NULL,'2026-05-19 20:44:58','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(113,NULL,'2026-05-19 18:26:59','All Output Connections Restored','All output connections have been restored.\n\nRLH Industries Smart Relay Device'),
(114,NULL,'2026-05-19 18:29:44','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(141,NULL,'2026-05-19 20:43:57','All Output Connections Restored','All output connections have been restored.\n\nRLH Industries Smart Relay Device'),
(134,NULL,'2026-05-19 20:21:05','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(140,NULL,'2026-05-19 20:41:58','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(133,NULL,'2026-05-19 20:19:37','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(121,NULL,'2026-05-19 18:55:57','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(120,NULL,'2026-05-19 18:55:46','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(123,NULL,'2026-05-19 19:03:39','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(122,NULL,'2026-05-19 19:03:24','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(125,NULL,'2026-05-19 19:08:40','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(124,NULL,'2026-05-19 19:06:40','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(127,NULL,'2026-05-19 19:39:37','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(132,NULL,'2026-05-19 20:19:22','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(126,NULL,'2026-05-19 19:20:37','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(129,NULL,'2026-05-19 20:15:48','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(128,NULL,'2026-05-19 19:40:35','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(131,NULL,'2026-05-19 20:17:33','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(130,NULL,'2026-05-19 20:16:59','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(139,NULL,'2026-05-19 20:40:06','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(138,NULL,'2026-05-19 20:39:51','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(137,NULL,'2026-05-19 20:39:17','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(136,NULL,'2026-05-19 20:38:22','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(135,NULL,'2026-05-19 20:35:48','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(116,NULL,'2026-05-19 18:45:18','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device'),
(117,NULL,'2026-05-19 18:45:42','Output Connection Issue Detected','Output connection issues detected on the following channels:\n\nCH1, 2\nPlease check the network connection for these channels.\n\nRLH Industries Smart Relay Device');
/*!40000 ALTER TABLE `email_content` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `event_log`
--

DROP TABLE IF EXISTS `event_log`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `event_log` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `date_time` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `log_text` text NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `event_log`
--

LOCK TABLES `event_log` WRITE;
/*!40000 ALTER TABLE `event_log` DISABLE KEYS */;
INSERT INTO `event_log` VALUES
(1,'2026-06-30 20:30:52','System: The event log was cleared');
/*!40000 ALTER TABLE `event_log` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `events`
--

DROP TABLE IF EXISTS `events`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `events` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `log_text` text NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=14 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `events`
--

LOCK TABLES `events` WRITE;
/*!40000 ALTER TABLE `events` DISABLE KEYS */;
INSERT INTO `events` VALUES
(1,'UPS: On battery power in response to an input power problem'),
(2,'UPS: Input power restored'),
(3,'UPS: The load exceeds 100% of rated capacity'),
(4,'UPS: The load power has been turned off'),
(5,'UPS: The load power has been restored'),
(6,'UPS: Turned off for a defined period of time in response to a user selection'),
(7,'UPS: Battery fault exists'),
(8,'UPS: Battery fault cleared'),
(9,'UPS: Started a self-test'),
(10,'UPS: Self-test complete'),
(11,'System: Configuration change submitted from web interface'),
(12,'System: Detected an unauthorized user attempting to access the web interface'),
(13,'System: User web interface login');
/*!40000 ALTER TABLE `events` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `input`
--

DROP TABLE IF EXISTS `input`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `input` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `invert` tinyint(4) DEFAULT NULL,
  `pair` tinyint(4) DEFAULT NULL,
  `status` tinyint(4) DEFAULT NULL,
  `t` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=16 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `input`
--

LOCK TABLES `input` WRITE;
/*!40000 ALTER TABLE `input` DISABLE KEYS */;
INSERT INTO `input` VALUES
(0,0,0,'','',0,0,1,'2024-12-09 18:41:23'),
(1,0,0,'','',0,0,1,'2024-12-09 18:41:27'),
(2,0,0,'','',0,0,1,'2024-12-09 18:41:31'),
(3,0,0,'','',0,0,1,'2024-12-09 18:41:34'),
(4,0,0,'','',0,0,1,'2024-12-09 18:41:37'),
(5,0,0,'','',0,0,1,'2024-12-09 18:41:41'),
(6,0,0,'','',0,0,1,'2024-12-09 18:41:44'),
(7,0,0,'','',0,0,1,'2024-12-09 18:41:47');
/*!40000 ALTER TABLE `input` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `log`
--

DROP TABLE IF EXISTS `log`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `log` (
  `id` smallint(6) NOT NULL AUTO_INCREMENT,
  `log_time` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `t_log` tinyint(4) DEFAULT NULL,
  `content` varchar(300) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `log`
--

LOCK TABLES `log` WRITE;
/*!40000 ALTER TABLE `log` DISABLE KEYS */;
/*!40000 ALTER TABLE `log` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `login_failures`
--

DROP TABLE IF EXISTS `login_failures`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `login_failures` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `failure_number` int(11) NOT NULL,
  `failure_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `login_failures`
--

LOCK TABLES `login_failures` WRITE;
/*!40000 ALTER TABLE `login_failures` DISABLE KEYS */;
INSERT INTO `login_failures` VALUES
(1,0,'2026-06-30 12:26:50');
/*!40000 ALTER TABLE `login_failures` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `modbus_conf`
--

DROP TABLE IF EXISTS `modbus_conf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `modbus_conf` (
  `modbus` tinyint(4) NOT NULL DEFAULT 0,
  `modbus_port` int(11) DEFAULT 502
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `modbus_conf`
--

LOCK TABLES `modbus_conf` WRITE;
/*!40000 ALTER TABLE `modbus_conf` DISABLE KEYS */;
INSERT INTO `modbus_conf` VALUES
(0,502);
/*!40000 ALTER TABLE `modbus_conf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `modbus_func_conf`
--

DROP TABLE IF EXISTS `modbus_func_conf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `modbus_func_conf` (
  `f1_addr` int(11) DEFAULT NULL,
  `f1_quantity` int(11) DEFAULT NULL,
  `f2_addr` int(11) DEFAULT NULL,
  `f2_quantity` int(11) DEFAULT NULL,
  `f3_addr` int(11) DEFAULT NULL,
  `f3_quantity` int(11) DEFAULT NULL,
  `f4_addr` int(11) DEFAULT NULL,
  `f4_quantity` int(11) DEFAULT NULL,
  `f5_addr` int(11) DEFAULT NULL,
  `f5_quantity` int(11) DEFAULT NULL,
  `f6_addr` int(11) DEFAULT NULL,
  `f6_quantity` int(11) DEFAULT NULL,
  `f15_addr` int(11) DEFAULT NULL,
  `f15_quantity` int(11) DEFAULT NULL,
  `f16_addr` int(11) DEFAULT NULL,
  `f16_quantity` int(11) DEFAULT NULL,
  `f11_addr` int(11) DEFAULT NULL,
  `f08_addr` int(11) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `modbus_func_conf`
--

LOCK TABLES `modbus_func_conf` WRITE;
/*!40000 ALTER TABLE `modbus_func_conf` DISABLE KEYS */;
INSERT INTO `modbus_func_conf` VALUES
(100,1,300,1,300,1,400,1,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
/*!40000 ALTER TABLE `modbus_func_conf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `mqtt_broker`
--

DROP TABLE IF EXISTS `mqtt_broker`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `mqtt_broker` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enable_broker` tinyint(4) NOT NULL,
  `port` int(11) NOT NULL,
  `max_connections` int(11) NOT NULL,
  `allow_anonymous` tinyint(4) NOT NULL,
  `username` varchar(100) DEFAULT NULL,
  `password` varchar(250) DEFAULT NULL,
  `enable_mqtt_tls` tinyint(4) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_broker`
--

LOCK TABLES `mqtt_broker` WRITE;
/*!40000 ALTER TABLE `mqtt_broker` DISABLE KEYS */;
INSERT INTO `mqtt_broker` VALUES
(1,0,1883,100,0,'admin','adminpass',0);
/*!40000 ALTER TABLE `mqtt_broker` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `mqtt_publisher_status`
--

DROP TABLE IF EXISTS `mqtt_publisher_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `mqtt_publisher_status` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `publisher_name` varchar(100) NOT NULL,
  `domain_id` int(11) DEFAULT 42,
  `topic` varchar(100) DEFAULT 'device/relay/1/state',
  `port_status` int(10) unsigned DEFAULT 0,
  `mapping_mask` int(10) unsigned DEFAULT 0,
  `status` enum('online','offline','stale') DEFAULT 'offline',
  `last_seen` datetime DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `first_seen` datetime DEFAULT current_timestamp(),
  `messages_received` int(11) DEFAULT 0,
  `last_port_status_bin` varchar(32) DEFAULT NULL,
  `last_mapping_mask_bin` varchar(32) DEFAULT NULL,
  `channel_count` int(11) DEFAULT 0,
  PRIMARY KEY (`id`),
  UNIQUE KEY `publisher_name` (`publisher_name`),
  KEY `idx_status` (`status`),
  KEY `idx_last_seen` (`last_seen`),
  KEY `idx_publisher_name` (`publisher_name`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_publisher_status`
--

LOCK TABLES `mqtt_publisher_status` WRITE;
/*!40000 ALTER TABLE `mqtt_publisher_status` DISABLE KEYS */;
/*!40000 ALTER TABLE `mqtt_publisher_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `mqtt_sub_conf`
--

DROP TABLE IF EXISTS `mqtt_sub_conf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `mqtt_sub_conf` (
  `enable` tinyint(4) DEFAULT NULL,
  `broker` varchar(50) DEFAULT NULL,
  `port` int(11) DEFAULT NULL,
  `client_id` varchar(50) DEFAULT NULL,
  `login` tinyint(4) DEFAULT NULL,
  `username` varchar(50) DEFAULT NULL,
  `password` varchar(250) DEFAULT NULL,
  `tls` tinyint(4) DEFAULT NULL,
  `qos` tinyint(4) DEFAULT NULL,
  `topic` varchar(100) DEFAULT NULL,
  `msg` tinyint(4) DEFAULT NULL,
  `connection` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_sub_conf`
--

LOCK TABLES `mqtt_sub_conf` WRITE;
/*!40000 ALTER TABLE `mqtt_sub_conf` DISABLE KEYS */;
INSERT INTO `mqtt_sub_conf` VALUES
(0,NULL,8883,'subscriber_1',1,NULL,NULL,1,0,'input/status',0,1);
/*!40000 ALTER TABLE `mqtt_sub_conf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `network`
--

DROP TABLE IF EXISTS `network`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `network` (
  `id` smallint(6) NOT NULL AUTO_INCREMENT,
  `method` tinyint(4) NOT NULL DEFAULT 0,
  `dhcp` tinyint(4) NOT NULL DEFAULT 0,
  `ip` varchar(16) NOT NULL,
  `mask` varchar(16) NOT NULL,
  `gateway` varchar(16) DEFAULT NULL,
  `dns` varchar(16) DEFAULT NULL,
  `mac` char(18) DEFAULT NULL,
  `speed` tinyint(4) NOT NULL DEFAULT 0,
  `eap` varchar(10) DEFAULT NULL,
  `inner_auth` varchar(10) DEFAULT NULL,
  `userid` varchar(100) DEFAULT NULL,
  `password` varchar(250) DEFAULT NULL,
  `anonymous` varchar(100) DEFAULT NULL,
  `status_8021x` varchar(50) DEFAULT NULL,
  `priv_pass` varchar(100) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=3 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `network`
--

LOCK TABLES `network` WRITE;
/*!40000 ALTER TABLE `network` DISABLE KEYS */;
INSERT INTO `network` VALUES
(1,0,0,'192.168.2.202','255.255.255.0','192.168.2.1','192.168.2.15','F0:DA:7C:64:D4:AA',6,'TLS','CHAP','testing','leapleapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.202','255.255.255.0','192.168.1.1','192.168.1.15','F0:DA:7C:33:1D:BB',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
/*!40000 ALTER TABLE `network` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `ntp`
--

DROP TABLE IF EXISTS `ntp`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `ntp` (
  `sync` tinyint(4) NOT NULL DEFAULT 0,
  `zone` tinyint(4) NOT NULL DEFAULT 0,
  `primary_ntpserver` varchar(100) DEFAULT NULL,
  `pri_port` int(11) DEFAULT 123,
  `secondary_ntpserver` varchar(100) DEFAULT NULL,
  `sec_port` int(11) DEFAULT 123,
  `manual_date` date DEFAULT NULL,
  `manual_time` time DEFAULT NULL,
  `enable_dst` tinyint(4) NOT NULL DEFAULT 0,
  `dst_start_date` date DEFAULT NULL,
  `dst_start_time` time DEFAULT NULL,
  `dst_end_date` date DEFAULT NULL,
  `dst_end_time` time DEFAULT NULL,
  PRIMARY KEY (`zone`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `ntp`
--

LOCK TABLES `ntp` WRITE;
/*!40000 ALTER TABLE `ntp` DISABLE KEYS */;
INSERT INTO `ntp` VALUES
(1,-8,'0.pool.ntp.org',123,'1.pool.ntp.org',123,NULL,NULL,0,NULL,NULL,NULL,NULL);
/*!40000 ALTER TABLE `ntp` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_config`
--

DROP TABLE IF EXISTS `opcua_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_config` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enabled` tinyint(1) NOT NULL DEFAULT 0,
  `client_endpoint` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'opc.tcp://192.168.1.100:4840',
  `client_appname` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'GatewayClient',
  `client_url` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT 'urn:gateway:client',
  `client_security` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'None',
  `client_security_mode` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'None',
  `client_auth_type` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'Anonymous',
  `client_username` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `client_password` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `client_timeout` int(11) NOT NULL DEFAULT 10000,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_config`
--

LOCK TABLES `opcua_config` WRITE;
/*!40000 ALTER TABLE `opcua_config` DISABLE KEYS */;
INSERT INTO `opcua_config` VALUES
(1,1,'opc.tcp://192.168.1.201:4840','GatewayClient123','urn:opcua:client123','None','None','UserName','admin','admin',10000,'2026-06-10 21:01:09','2026-06-29 16:39:14');
/*!40000 ALTER TABLE `opcua_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_variables`
--

DROP TABLE IF EXISTS `opcua_variables`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_variables` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `relay_number` int(11) NOT NULL,
  `node_id` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL,
  `data_type` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'Boolean',
  `description` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `on_value` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'true',
  `off_value` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'false',
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_relay` (`relay_number`)
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_variables`
--

LOCK TABLES `opcua_variables` WRITE;
/*!40000 ALTER TABLE `opcua_variables` DISABLE KEYS */;
INSERT INTO `opcua_variables` VALUES
(1,1,'ns=2;s=Channel1','Boolean','Relay 1 control','true','false','2026-06-10 21:01:09','2026-06-25 22:48:09'),
(2,2,'ns=2;s=Channel2','Boolean','Relay 2 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(3,3,'ns=2;s=Channel3','Boolean','Relay 3 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(4,4,'ns=2;s=Channel4','Boolean','Relay 4 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(5,5,'ns=2;s=Channel5','Boolean','Relay 5 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(6,6,'ns=2;s=Channel6','Boolean','Relay 6 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(7,7,'ns=2;s=Channel7','Boolean','Relay 7 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:28'),
(8,8,'ns=2;s=Channel8','Boolean','Relay 8 control','true','false','2026-06-10 21:01:09','2026-06-24 23:17:29');
/*!40000 ALTER TABLE `opcua_variables` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `output`
--

DROP TABLE IF EXISTS `output`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `output` (
  `id` int(11) NOT NULL,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `control` tinyint(4) DEFAULT NULL,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `retain` tinyint(4) DEFAULT NULL,
  `status` tinyint(4) DEFAULT NULL,
  `t` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `selected_input` tinyint(4) DEFAULT NULL,
  `mapping_protocol` tinyint(4) DEFAULT 1,
  `mapping_device` varchar(30) DEFAULT '0.0.0.0',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `output`
--

LOCK TABLES `output` WRITE;
/*!40000 ALTER TABLE `output` DISABLE KEYS */;
INSERT INTO `output` VALUES
(0,0,0,7,'relay_1_name','intervalId = setInterval(refreshAllStatus, interval);',1,1,'2026-06-30 19:44:12',0,4,'0.0.0.0'),
(1,0,0,7,'','',0,1,'2026-06-29 21:55:45',1,4,'0.0.0.0'),
(2,0,0,8,'','',0,0,'2026-06-10 17:27:06',2,1,'0.0.0.0'),
(3,0,0,7,'','',1,1,'2026-06-30 18:24:59',3,4,'0.0.0.0'),
(4,0,0,7,'','',1,0,'2026-06-30 18:35:13',4,4,'0.0.0.0'),
(5,0,0,8,'','',0,0,'2026-05-26 15:51:03',5,1,'0.0.0.0'),
(6,0,0,8,'','',0,0,'2026-06-11 19:57:34',6,1,'0.0.0.0'),
(7,0,0,7,'','',0,0,'2026-06-25 19:51:44',7,4,'0.0.0.0'),
(8,0,0,7,'','',0,0,'2026-05-01 03:01:25',8,1,'0.0.0.0'),
(9,0,0,7,'','',0,0,'2026-05-01 03:01:25',9,1,'0.0.0.0'),
(10,0,0,7,'','',0,0,'2026-05-01 03:01:25',10,1,'0.0.0.0'),
(11,0,0,7,'','',0,0,'2026-05-02 05:55:29',11,1,'0.0.0.0'),
(12,0,0,7,'','',0,0,'2026-03-31 10:41:28',12,1,'0.0.0.0'),
(13,0,0,7,'','',0,0,'2026-03-31 10:41:28',13,1,'0.0.0.0'),
(14,0,0,7,'','',0,0,'2026-03-31 10:41:28',14,1,'0.0.0.0'),
(15,0,0,7,'','',0,0,'2026-03-31 10:41:28',15,1,'0.0.0.0'),
(16,0,0,7,'','',0,0,'2026-03-31 10:41:28',16,1,'0.0.0.0'),
(17,0,0,7,'','',0,0,'2026-03-31 10:41:28',17,1,'0.0.0.0'),
(18,0,0,7,'','',0,0,'2026-03-31 10:41:28',18,1,'0.0.0.0'),
(19,0,0,7,'','',0,0,'2026-03-31 10:41:28',19,1,'0.0.0.0'),
(20,0,0,7,'','',0,0,'2026-03-31 10:41:28',20,1,'0.0.0.0'),
(21,0,0,7,'','',0,0,'2026-03-31 10:41:28',21,1,'0.0.0.0'),
(22,0,0,7,'','',0,0,'2026-03-31 10:41:28',22,1,'0.0.0.0'),
(23,0,0,7,'','',0,0,'2026-03-31 10:41:28',23,1,'0.0.0.0'),
(24,0,0,7,'','',0,0,'2026-03-31 10:41:28',24,1,'0.0.0.0'),
(25,0,0,7,'','',0,0,'2026-03-31 10:41:28',25,1,'0.0.0.0'),
(26,0,0,7,'','',0,0,'2026-03-31 10:41:28',26,1,'0.0.0.0'),
(27,0,0,7,'','',0,0,'2026-03-31 10:41:28',27,1,'0.0.0.0'),
(28,0,0,7,'','',0,0,'2026-03-31 10:41:28',28,1,'0.0.0.0'),
(29,0,0,7,'','',0,0,'2026-03-31 10:41:28',29,1,'0.0.0.0'),
(30,0,0,7,'','',0,0,'2026-03-31 10:41:28',30,1,'0.0.0.0'),
(31,0,0,7,'','',0,0,'2026-03-31 10:41:28',31,1,'0.0.0.0');
/*!40000 ALTER TABLE `output` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `overview`
--

DROP TABLE IF EXISTS `overview`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `overview` (
  `loadv` smallint(6) DEFAULT NULL,
  `charge_state` smallint(6) DEFAULT NULL,
  `running_time` bigint(20) DEFAULT NULL,
  `dc1` varchar(30) DEFAULT NULL,
  `dc2` varchar(30) DEFAULT NULL,
  `load_current` float DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `overview`
--

LOCK TABLES `overview` WRITE;
/*!40000 ALTER TABLE `overview` DISABLE KEYS */;
INSERT INTO `overview` VALUES
(0,0,0,'Input power Fault Exists.','Battery Fault Exists.',0);
/*!40000 ALTER TABLE `overview` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `pair_o`
--

DROP TABLE IF EXISTS `pair_o`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pair_o` (
  `link` tinyint(4) DEFAULT 0,
  `type` tinyint(4) DEFAULT NULL,
  `pairip` varchar(16) NOT NULL,
  `port` int(11) DEFAULT NULL,
  `crypto` tinyint(4) DEFAULT NULL,
  `alarm` tinyint(4) DEFAULT NULL,
  `connection` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `pair_o`
--

LOCK TABLES `pair_o` WRITE;
/*!40000 ALTER TABLE `pair_o` DISABLE KEYS */;
INSERT INTO `pair_o` VALUES
(0,1,'192.168.1.251',6402,0,0,0);
/*!40000 ALTER TABLE `pair_o` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `pub_allowed_ip`
--

DROP TABLE IF EXISTS `pub_allowed_ip`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pub_allowed_ip` (
  `ip` varchar(20) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `pub_allowed_ip`
--

LOCK TABLES `pub_allowed_ip` WRITE;
/*!40000 ALTER TABLE `pub_allowed_ip` DISABLE KEYS */;
/*!40000 ALTER TABLE `pub_allowed_ip` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `radius_server`
--

DROP TABLE IF EXISTS `radius_server`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `radius_server` (
  `ip` varchar(50) DEFAULT NULL,
  `auth_port` int(11) DEFAULT NULL,
  `shared_key` varchar(250) DEFAULT NULL,
  `nas_id` varchar(50) DEFAULT NULL,
  `auth_timeout` int(11) DEFAULT NULL,
  `reauth_interval` int(11) DEFAULT NULL,
  `acct_port` int(11) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `radius_server`
--

LOCK TABLES `radius_server` WRITE;
/*!40000 ALTER TABLE `radius_server` DISABLE KEYS */;
INSERT INTO `radius_server` VALUES
('',1812,'','',5,3,1813);
/*!40000 ALTER TABLE `radius_server` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `relay_status`
--

DROP TABLE IF EXISTS `relay_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `relay_status` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `relay_number` int(11) NOT NULL,
  `state` tinyint(1) NOT NULL DEFAULT 0,
  `last_trigger_source` varchar(255) NOT NULL DEFAULT '',
  `last_trigger_time` timestamp NULL DEFAULT NULL,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_relay` (`relay_number`)
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb4;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `relay_status`
--

LOCK TABLES `relay_status` WRITE;
/*!40000 ALTER TABLE `relay_status` DISABLE KEYS */;
INSERT INTO `relay_status` VALUES
(1,1,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(2,2,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(3,3,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(4,4,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(5,5,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(6,6,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(7,7,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45'),
(8,8,0,'',NULL,'2026-06-10 19:37:45','2026-06-10 19:37:45');
/*!40000 ALTER TABLE `relay_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `rest_api_config`
--

DROP TABLE IF EXISTS `rest_api_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `rest_api_config` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enabled` tinyint(1) NOT NULL DEFAULT 0,
  `api_key` varchar(255) NOT NULL DEFAULT '',
  `allowed_ips` text NOT NULL DEFAULT '',
  `webhook_endpoint` varchar(255) NOT NULL DEFAULT '/api/relay/control',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb4;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `rest_api_config`
--

LOCK TABLES `rest_api_config` WRITE;
/*!40000 ALTER TABLE `rest_api_config` DISABLE KEYS */;
INSERT INTO `rest_api_config` VALUES
(1,0,'','','/api/relay/control');
/*!40000 ALTER TABLE `rest_api_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `server_listen_ips`
--

DROP TABLE IF EXISTS `server_listen_ips`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `server_listen_ips` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `ip_address` varchar(45) NOT NULL,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `uniq_ip_address` (`ip_address`)
) ENGINE=MyISAM AUTO_INCREMENT=12 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `server_listen_ips`
--

LOCK TABLES `server_listen_ips` WRITE;
/*!40000 ALTER TABLE `server_listen_ips` DISABLE KEYS */;
INSERT INTO `server_listen_ips` VALUES
(11,'0.0.0.0','2026-05-15 16:39:16');
/*!40000 ALTER TABLE `server_listen_ips` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `snmp`
--

DROP TABLE IF EXISTS `snmp`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `snmp` (
  `snmpv2` tinyint(4) NOT NULL DEFAULT 1,
  `snmpv3` tinyint(4) NOT NULL DEFAULT 0,
  `snmp_port` int(11) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmp`
--

LOCK TABLES `snmp` WRITE;
/*!40000 ALTER TABLE `snmp` DISABLE KEYS */;
INSERT INTO `snmp` VALUES
(0,0,161);
/*!40000 ALTER TABLE `snmp` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `snmpv2`
--

DROP TABLE IF EXISTS `snmpv2`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `snmpv2` (
  `readcomm` varchar(20) DEFAULT NULL,
  `writecomm` varchar(20) DEFAULT NULL,
  `views` varchar(100) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv2`
--

LOCK TABLES `snmpv2` WRITE;
/*!40000 ALTER TABLE `snmpv2` DISABLE KEYS */;
INSERT INTO `snmpv2` VALUES
('public','private','22');
/*!40000 ALTER TABLE `snmpv2` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `snmpv3_user`
--

DROP TABLE IF EXISTS `snmpv3_user`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `snmpv3_user` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `user_name` varchar(50) NOT NULL,
  `acl` tinyint(4) DEFAULT NULL,
  `auth` tinyint(4) DEFAULT NULL,
  `auth_pass` varchar(250) DEFAULT NULL,
  `priv` tinyint(4) DEFAULT NULL,
  `priv_pass` varchar(250) DEFAULT NULL,
  `level` tinyint(4) DEFAULT NULL,
  `views` varchar(250) DEFAULT NULL,
  `context` varchar(100) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=12 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv3_user`
--

LOCK TABLES `snmpv3_user` WRITE;
/*!40000 ALTER TABLE `snmpv3_user` DISABLE KEYS */;
/*!40000 ALTER TABLE `snmpv3_user` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `snmpv3_view`
--

DROP TABLE IF EXISTS `snmpv3_view`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `snmpv3_view` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(100) DEFAULT NULL,
  `type` tinyint(4) DEFAULT NULL,
  `oid` varchar(100) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=23 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv3_view`
--

LOCK TABLES `snmpv3_view` WRITE;
/*!40000 ALTER TABLE `snmpv3_view` DISABLE KEYS */;
INSERT INTO `snmpv3_view` VALUES
(22,'rlhinput',0,'.1.3.6.1.4.1.38714');
/*!40000 ALTER TABLE `snmpv3_view` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `sub_allowed_ip`
--

DROP TABLE IF EXISTS `sub_allowed_ip`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `sub_allowed_ip` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `ip` varchar(20) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `sub_allowed_ip`
--

LOCK TABLES `sub_allowed_ip` WRITE;
/*!40000 ALTER TABLE `sub_allowed_ip` DISABLE KEYS */;
/*!40000 ALTER TABLE `sub_allowed_ip` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `system_alarm_config`
--

DROP TABLE IF EXISTS `system_alarm_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `system_alarm_config` (
  `id` int(11) NOT NULL DEFAULT 1,
  `enable_alarm` tinyint(1) DEFAULT 0,
  `monitor_tcp` tinyint(1) DEFAULT 1,
  `monitor_mqtt` tinyint(1) DEFAULT 1,
  `monitor_dds` tinyint(1) DEFAULT 1,
  `monitor_opcua` tinyint(1) NOT NULL DEFAULT 1,
  `notification_email` varchar(255) DEFAULT NULL,
  `email_notifications` tinyint(1) DEFAULT 0,
  `snmp_trap_notifications` tinyint(1) DEFAULT 0,
  `alarm_cooldown_minutes` int(11) DEFAULT 5,
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `system_alarm_config`
--

LOCK TABLES `system_alarm_config` WRITE;
/*!40000 ALTER TABLE `system_alarm_config` DISABLE KEYS */;
INSERT INTO `system_alarm_config` VALUES
(1,0,0,0,0,0,NULL,0,0,5,'2026-06-30 20:30:31');
/*!40000 ALTER TABLE `system_alarm_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `system_alarm_status`
--

DROP TABLE IF EXISTS `system_alarm_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `system_alarm_status` (
  `id` int(11) NOT NULL DEFAULT 1,
  `alarm_active` tinyint(1) DEFAULT 0,
  `triggered_protocols` varchar(255) DEFAULT NULL,
  `last_trigger_time` datetime DEFAULT NULL,
  `last_clear_time` datetime DEFAULT NULL,
  `last_notification_time` datetime DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `system_alarm_status`
--

LOCK TABLES `system_alarm_status` WRITE;
/*!40000 ALTER TABLE `system_alarm_status` DISABLE KEYS */;
INSERT INTO `system_alarm_status` VALUES
(1,0,'CH1,CH2,CH3,CH4,CH5,CH6,CH7,CH8','2026-05-19 12:44:58','2026-06-30 12:31:50',NULL);
/*!40000 ALTER TABLE `system_alarm_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `tcp_connector_status`
--

DROP TABLE IF EXISTS `tcp_connector_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `tcp_connector_status` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `connector_ip` varchar(45) NOT NULL,
  `connector_port` int(11) NOT NULL,
  `role` enum('server','client') NOT NULL,
  `connection_type` enum('TCP','TLS') NOT NULL,
  `status` enum('online','offline','stale','connecting','failed') DEFAULT 'offline',
  `first_seen` datetime NOT NULL,
  `last_seen` datetime NOT NULL,
  `last_status_bin` varchar(32) DEFAULT NULL,
  `last_mapping_mask_bin` varchar(32) DEFAULT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_connector` (`connector_ip`,`connector_port`,`role`),
  KEY `idx_status` (`status`),
  KEY `idx_last_seen` (`last_seen`),
  KEY `idx_role` (`role`)
) ENGINE=MyISAM AUTO_INCREMENT=89 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `tcp_connector_status`
--

LOCK TABLES `tcp_connector_status` WRITE;
/*!40000 ALTER TABLE `tcp_connector_status` DISABLE KEYS */;
/*!40000 ALTER TABLE `tcp_connector_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `trap`
--

DROP TABLE IF EXISTS `trap`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap` (
  `snmpv2` tinyint(4) DEFAULT NULL,
  `snmpv3` tinyint(4) DEFAULT NULL,
  `server1` varchar(50) DEFAULT NULL,
  `port1` int(11) DEFAULT 162,
  `server2` varchar(50) DEFAULT NULL,
  `port2` int(11) DEFAULT 162,
  `comm1` varchar(20) DEFAULT 'publuc',
  `comm2` varchar(20) DEFAULT 'publuc',
  `usm` varchar(20) DEFAULT NULL,
  `sec_lev` tinyint(4) NOT NULL DEFAULT 0,
  `auth` tinyint(4) NOT NULL DEFAULT 0,
  `auth_pass` varchar(250) DEFAULT NULL,
  `privacy` tinyint(4) NOT NULL DEFAULT 0,
  `pri_pass` varchar(250) DEFAULT NULL,
  `trapv3server` varchar(50) DEFAULT NULL,
  `trapv3port` int(11) DEFAULT NULL,
  `engineid` varchar(20) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap`
--

LOCK TABLES `trap` WRITE;
/*!40000 ALTER TABLE `trap` DISABLE KEYS */;
INSERT INTO `trap` VALUES
(0,0,'',NULL,'',NULL,'','','',0,0,'',0,'','',162,'');
/*!40000 ALTER TABLE `trap` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `trap_alarm`
--

DROP TABLE IF EXISTS `trap_alarm`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap_alarm` (
  `enable_v2` tinyint(4) NOT NULL,
  `enable_v3` tinyint(4) NOT NULL,
  `port` int(11) DEFAULT NULL,
  `source_ip` varchar(20) DEFAULT NULL,
  `community` varchar(20) DEFAULT NULL,
  `tcp_udp` tinyint(4) DEFAULT NULL,
  `username` varchar(100) DEFAULT NULL,
  `security_level` tinyint(4) DEFAULT NULL,
  `auth` tinyint(4) DEFAULT NULL,
  `auth_psw` varchar(250) DEFAULT NULL,
  `priv` tinyint(4) DEFAULT NULL,
  `priv_psw` varchar(250) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap_alarm`
--

LOCK TABLES `trap_alarm` WRITE;
/*!40000 ALTER TABLE `trap_alarm` DISABLE KEYS */;
INSERT INTO `trap_alarm` VALUES
(0,0,162,'192.168.1.100','',0,'',2,1,'',0,'');
/*!40000 ALTER TABLE `trap_alarm` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `trap_alarm_off`
--

DROP TABLE IF EXISTS `trap_alarm_off`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap_alarm_off` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enable` tinyint(4) NOT NULL,
  `version` tinyint(4) NOT NULL,
  `enterprise_oid` varchar(100) DEFAULT NULL,
  `agent_address` varchar(100) DEFAULT NULL,
  `generic_trap_t` tinyint(4) NOT NULL,
  `specific_trap_num` int(11) DEFAULT NULL,
  `trap_oid` varchar(100) DEFAULT NULL,
  `trapvalue` varchar(100) DEFAULT NULL,
  `source_ip` varchar(100) DEFAULT NULL,
  `trapvalue_v3` varchar(100) DEFAULT NULL,
  `valuetype_v2` tinyint(4) DEFAULT NULL,
  `valuetype_v3` tinyint(4) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap_alarm_off`
--

LOCK TABLES `trap_alarm_off` WRITE;
/*!40000 ALTER TABLE `trap_alarm_off` DISABLE KEYS */;
INSERT INTO `trap_alarm_off` VALUES
(1,0,0,'','',2,0,'','','',NULL,7,NULL),
(2,0,0,'','',2,0,'','','','',6,NULL),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(5,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(6,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(7,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(8,0,0,'','',2,0,'','','',NULL,NULL,NULL);
/*!40000 ALTER TABLE `trap_alarm_off` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `trap_alarm_on`
--

DROP TABLE IF EXISTS `trap_alarm_on`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap_alarm_on` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enable` tinyint(4) NOT NULL,
  `version` tinyint(4) NOT NULL,
  `enterprise_oid` varchar(100) DEFAULT NULL,
  `agent_address` varchar(100) DEFAULT NULL,
  `generic_trap_t` tinyint(4) NOT NULL,
  `specific_trap_num` int(11) DEFAULT NULL,
  `trap_oid` varchar(100) DEFAULT NULL,
  `trapvalue` varchar(100) DEFAULT NULL,
  `source_ip` varchar(100) DEFAULT NULL,
  `trapvalue_v3` varchar(100) DEFAULT NULL,
  `valuetype_v2` tinyint(4) DEFAULT NULL,
  `valuetype_v3` tinyint(4) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap_alarm_on`
--

LOCK TABLES `trap_alarm_on` WRITE;
/*!40000 ALTER TABLE `trap_alarm_on` DISABLE KEYS */;
INSERT INTO `trap_alarm_on` VALUES
(1,0,0,'1.3.6.1.4.1.1234','192.168.1.203',2,0,'','','192.168.1.128','55',5,1),
(2,0,0,'','',2,0,'','','','12345',NULL,4),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(5,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(6,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(7,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(8,0,0,'','',2,0,'','','',NULL,NULL,NULL);
/*!40000 ALTER TABLE `trap_alarm_on` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `updated`
--

DROP TABLE IF EXISTS `updated`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `updated` (
  `network_eth0` tinyint(4) DEFAULT NULL,
  `web` tinyint(4) NOT NULL,
  `snmp` tinyint(4) NOT NULL,
  `trap` tinyint(4) NOT NULL,
  `ntp` tinyint(4) NOT NULL,
  `email_cnf` tinyint(4) NOT NULL,
  `email` tinyint(4) NOT NULL,
  `modbus` tinyint(4) NOT NULL,
  `dnp` tinyint(4) NOT NULL,
  `input` tinyint(4) NOT NULL,
  `output` tinyint(4) NOT NULL,
  `pair_i` tinyint(4) NOT NULL,
  `pair_o` tinyint(4) NOT NULL,
  `pair_io` tinyint(4) NOT NULL,
  `status` tinyint(4) NOT NULL,
  `database_backup` tinyint(4) NOT NULL,
  `dnpstatus` tinyint(4) NOT NULL,
  `cert_self` tinyint(4) DEFAULT NULL,
  `cert_upload` tinyint(4) DEFAULT NULL,
  `cert_delete` tinyint(4) DEFAULT NULL,
  `network_eth1` tinyint(4) DEFAULT NULL,
  `hostname` tinyint(4) DEFAULT NULL,
  `restore_factory` tinyint(4) DEFAULT NULL,
  `set_file` tinyint(4) DEFAULT NULL,
  `trap_receiver` tinyint(4) DEFAULT NULL,
  `mqtt_broker` tinyint(4) DEFAULT NULL,
  `mqtt` tinyint(4) DEFAULT NULL,
  `dds` tinyint(4) DEFAULT NULL,
  `mqtt_pub` tinyint(4) DEFAULT NULL,
  `mqtt_sub` tinyint(4) DEFAULT NULL,
  `opcua` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `updated`
--

LOCK TABLES `updated` WRITE;
/*!40000 ALTER TABLE `updated` DISABLE KEYS */;
INSERT INTO `updated` VALUES
(0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,1,0,0,0,0,0,NULL,0,0,0,0,0,0,0,0);
/*!40000 ALTER TABLE `updated` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `version`
--

DROP TABLE IF EXISTS `version`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `version` (
  `hardware` varchar(20) DEFAULT NULL,
  `firmware` varchar(20) DEFAULT NULL,
  `Linux_core` varchar(20) DEFAULT NULL,
  `php` varchar(20) DEFAULT NULL,
  `apache` varchar(20) DEFAULT NULL,
  `mysql` varchar(20) DEFAULT NULL,
  `net-snmp` varchar(20) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `version`
--

LOCK TABLES `version` WRITE;
/*!40000 ALTER TABLE `version` DISABLE KEYS */;
INSERT INTO `version` VALUES
('20251212','20260101',NULL,NULL,NULL,NULL,NULL);
/*!40000 ALTER TABLE `version` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `web`
--

DROP TABLE IF EXISTS `web`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `web` (
  `https` tinyint(4) NOT NULL DEFAULT 1,
  `http` tinyint(4) NOT NULL DEFAULT 0,
  `rest_api` tinyint(4) DEFAULT NULL,
  `https_port` int(11) NOT NULL,
  `http_port` int(11) NOT NULL,
  `radius` tinyint(4) DEFAULT NULL,
  `webserver_name` varchar(100) DEFAULT NULL,
  `key_token` varchar(255) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `web`
--

LOCK TABLES `web` WRITE;
/*!40000 ALTER TABLE `web` DISABLE KEYS */;
INSERT INTO `web` VALUES
(1,1,1,443,80,0,'rlh-output.com','0a608363a2d2f6fc625806b97209590d');
/*!40000 ALTER TABLE `web` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Final view structure for view `cle_rules_full_view`
--

/*!50001 DROP TABLE IF EXISTS `cle_rules_full_view`*/;
/*!50001 DROP VIEW IF EXISTS `cle_rules_full_view`*/;
/*!50001 SET @saved_cs_client          = @@character_set_client */;
/*!50001 SET @saved_cs_results         = @@character_set_results */;
/*!50001 SET @saved_col_connection     = @@collation_connection */;
/*!50001 SET character_set_client      = latin1 */;
/*!50001 SET character_set_results     = latin1 */;
/*!50001 SET collation_connection      = latin1_swedish_ci */;
/*!50001 CREATE ALGORITHM=UNDEFINED */
/*!50013 DEFINER=`root`@`localhost` SQL SECURITY DEFINER */
/*!50001 VIEW `cle_rules_full_view` AS select `r`.`id` AS `id`,`r`.`output_id` AS `output_id`,`o`.`name` AS `relay_name`,`o`.`status` AS `current_status`,`r`.`source_protocol` AS `source_protocol`,`r`.`logic_operator` AS `logic_operator`,`r`.`action` AS `action`,`r`.`action_value` AS `action_value`,`r`.`priority` AS `priority`,`r`.`is_enabled` AS `is_enabled`,`r`.`cooldown_seconds` AS `cooldown_seconds`,`r`.`last_triggered_at` AS `last_triggered_at` from (`cle_rules` `r` join `output` `o` on(`r`.`output_id` = `o`.`id`)) order by `r`.`priority` desc */;
/*!50001 SET character_set_client      = @saved_cs_client */;
/*!50001 SET character_set_results     = @saved_cs_results */;
/*!50001 SET collation_connection      = @saved_col_connection */;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-06-30 13:31:52
