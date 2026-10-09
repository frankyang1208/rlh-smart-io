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
  `mqtt_pub` tinyint(4) DEFAULT NULL,
  `mqtt_pub1` tinyint(4) DEFAULT NULL,
  `mqtt_pub2` tinyint(4) DEFAULT NULL,
  `mqtt_sub` tinyint(4) DEFAULT NULL,
  `mqtt_sub1` tinyint(4) DEFAULT NULL,
  `mqtt_sub2` tinyint(4) DEFAULT NULL,
  `broker` tinyint(4) DEFAULT NULL,
  `broker1` tinyint(4) DEFAULT NULL,
  `broker2` tinyint(4) DEFAULT NULL,
  `dds_sub` tinyint(4) DEFAULT 0,
  `dds_sub1` tinyint(4) DEFAULT 0,
  `dds_sub2` tinyint(4) DEFAULT 0,
  `dds_pub` tinyint(4) DEFAULT 0,
  `dds_pub1` tinyint(4) DEFAULT 0,
  `dds_pub2` tinyint(4) DEFAULT 0,
  `opcua_client` tinyint(4) DEFAULT 0,
  `opcua_client1` tinyint(4) DEFAULT 0,
  `opcua_client2` tinyint(4) DEFAULT 0,
  `opcua_server` tinyint(4) DEFAULT 0,
  `opcua_server1` tinyint(4) DEFAULT 0,
  `opcua_server2` tinyint(4) DEFAULT 0
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `certificate`
--

LOCK TABLES `certificate` WRITE;
/*!40000 ALTER TABLE `certificate` DISABLE KEYS */;
INSERT INTO `certificate` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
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
) ENGINE=MyISAM AUTO_INCREMENT=44 DEFAULT CHARSET=utf8mb4 COMMENT='Conditions for each rule';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_conditions`
--

LOCK TABLES `cle_conditions` WRITE;
/*!40000 ALTER TABLE `cle_conditions` DISABLE KEYS */;
INSERT INTO `cle_conditions` VALUES
(37,35,'rest-api','Relay-1','==','ON','string'),
(43,36,'rest-api','temp','<','60','number'),
(42,36,'rest-api','pressure','<','800','number');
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
) ENGINE=MyISAM AUTO_INCREMENT=4 DEFAULT CHARSET=latin1 COMMENT='All incoming messages from MQTT/DDS/OPC-UA subscribers';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_incoming_messages`
--

LOCK TABLES `cle_incoming_messages` WRITE;
/*!40000 ALTER TABLE `cle_incoming_messages` DISABLE KEYS */;
INSERT INTO `cle_incoming_messages` VALUES
(1,'rest-api','{\"Relay-1\":\"ON\",\"Relay-2\":\"OFF\",\"Relay-3\":\"ON\"}',1,'2026-10-01 17:58:34'),
(2,'rest-api','{\"temp\":\"25\",\"pressure\":\"750\",\"Relay-3\":\"ON\"}',1,'2026-10-01 18:00:41'),
(3,'rest-api','{\"temp\":25,\"pressure\":750,\"Relay-3\":\"ON\"}',1,'2026-10-01 18:29:21');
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
) ENGINE=MyISAM AUTO_INCREMENT=37 DEFAULT CHARSET=utf8mb4 COMMENT='CLE Rules';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_rules`
--

LOCK TABLES `cle_rules` WRITE;
/*!40000 ALTER TABLE `cle_rules` DISABLE KEYS */;
INSERT INTO `cle_rules` VALUES
(35,1,'rest-api','AND','pulse_on','5',1,1,0,'2026-10-01 17:58:34'),
(36,2,'rest-api','AND','toggle','5',1,1,0,'2026-10-01 18:29:21');
/*!40000 ALTER TABLE `cle_rules` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `cle_rules_full_view`
--

DROP TABLE IF EXISTS `cle_rules_full_view`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `cle_rules_full_view` (
  `id` tinyint(4) NOT NULL,
  `output_id` tinyint(4) NOT NULL,
  `relay_name` tinyint(4) NOT NULL,
  `current_status` tinyint(4) NOT NULL,
  `source_protocol` tinyint(4) NOT NULL,
  `logic_operator` tinyint(4) NOT NULL,
  `action` tinyint(4) NOT NULL,
  `action_value` tinyint(4) NOT NULL,
  `priority` tinyint(4) NOT NULL,
  `is_enabled` tinyint(4) NOT NULL,
  `cooldown_seconds` tinyint(4) NOT NULL,
  `last_triggered_at` tinyint(4) NOT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_rules_full_view`
--

LOCK TABLES `cle_rules_full_view` WRITE;
/*!40000 ALTER TABLE `cle_rules_full_view` DISABLE KEYS */;
/*!40000 ALTER TABLE `cle_rules_full_view` ENABLE KEYS */;
UNLOCK TABLES;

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
(1,0,0,0,0,0,'2026-10-07 18:28:44');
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
-- Table structure for table `dds_pub_config`
--

DROP TABLE IF EXISTS `dds_pub_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `dds_pub_config` (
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
-- Dumping data for table `dds_pub_config`
--

LOCK TABLES `dds_pub_config` WRITE;
/*!40000 ALTER TABLE `dds_pub_config` DISABLE KEYS */;
INSERT INTO `dds_pub_config` VALUES
(1,0,42,'device/relay/1/state','int','RELIABLE','TRANSIENT_LOCAL',100,'Publisher_name','Subscriber_name','1000',1,'RTPS_UDP',0);
/*!40000 ALTER TABLE `dds_pub_config` ENABLE KEYS */;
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
-- Table structure for table `dds_sub_config`
--

DROP TABLE IF EXISTS `dds_sub_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `dds_sub_config` (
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
-- Dumping data for table `dds_sub_config`
--

LOCK TABLES `dds_sub_config` WRITE;
/*!40000 ALTER TABLE `dds_sub_config` DISABLE KEYS */;
INSERT INTO `dds_sub_config` VALUES
(1,0,42,'device/relay/state','int','RELIABLE','TRANSIENT_LOCAL',100,'Publisher_name','Subscriber_name','1237',1,'RTPS_UDP',0);
/*!40000 ALTER TABLE `dds_sub_config` ENABLE KEYS */;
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
('smartio');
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
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=utf8mb4;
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
(8,8,0,'Digital Input 8',8,'toggle',50),
(9,9,0,'Digital Input 9',9,'toggle',50),
(10,10,0,'Digital Input 10',10,'toggle',50),
(11,11,0,'Digital Input 11',11,'toggle',50),
(12,12,0,'Digital Input 12',12,'toggle',50),
(13,13,0,'Digital Input 13',13,'toggle',50),
(14,14,0,'Digital Input 14',14,'toggle',50),
(15,15,0,'Digital Input 15',15,'toggle',50),
(16,16,0,'Digital Input 16',16,'toggle',50),
(17,17,0,'Digital Input 17',17,'toggle',50),
(18,18,0,'Digital Input 18',18,'toggle',50),
(19,19,0,'Digital Input 19',19,'toggle',50),
(20,20,0,'Digital Input 20',20,'toggle',50),
(21,21,0,'Digital Input 21',21,'toggle',50),
(22,22,0,'Digital Input 22',22,'toggle',50),
(23,23,0,'Digital Input 23',23,'toggle',50),
(24,24,0,'Digital Input 24',24,'toggle',50),
(25,25,0,'Digital Input 25',25,'toggle',50),
(26,26,0,'Digital Input 26',26,'toggle',50),
(27,27,0,'Digital Input 27',27,'toggle',50),
(28,28,0,'Digital Input 28',28,'toggle',50),
(29,29,0,'Digital Input 29',29,'toggle',50),
(30,30,0,'Digital Input 30',30,'toggle',50),
(31,31,0,'Digital Input 31',31,'toggle',50),
(32,32,0,'Digital Input 32',32,'toggle',50);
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
(0,0,0,'',487,'','','','','');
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
) ENGINE=MyISAM AUTO_INCREMENT=16 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `email_content`
--

LOCK TABLES `email_content` WRITE;
/*!40000 ALTER TABLE `email_content` DISABLE KEYS */;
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
(1,'2026-10-07 18:29:40','System: The event log was cleared');
/*!40000 ALTER TABLE `event_log` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `input`
--

DROP TABLE IF EXISTS `input`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `input` (
  `id` int(11) NOT NULL,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `invert` tinyint(4) DEFAULT NULL,
  `pair` tinyint(4) DEFAULT NULL,
  `status` tinyint(4) DEFAULT NULL,
  `t` timestamp NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `input`
--

LOCK TABLES `input` WRITE;
/*!40000 ALTER TABLE `input` DISABLE KEYS */;
INSERT INTO `input` VALUES
(0,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(1,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(2,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(3,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(4,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(5,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(6,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(7,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(8,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(9,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(10,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(11,0,0,'','',0,1,1,'2026-03-31 02:41:28'),
(12,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(13,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(14,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(15,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(16,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(17,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(18,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(19,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(20,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(21,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(22,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(23,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(24,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(25,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(26,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(27,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(28,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(29,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(30,0,0,'','',0,1,0,'2026-03-31 02:41:28'),
(31,0,0,'','',0,1,0,'2026-03-31 02:41:28');
/*!40000 ALTER TABLE `input` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `input_server_listen_ips`
--

DROP TABLE IF EXISTS `input_server_listen_ips`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `input_server_listen_ips` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `ip_address` varchar(45) NOT NULL,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `uniq_ip_address` (`ip_address`)
) ENGINE=MyISAM AUTO_INCREMENT=18 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `input_server_listen_ips`
--

LOCK TABLES `input_server_listen_ips` WRITE;
/*!40000 ALTER TABLE `input_server_listen_ips` DISABLE KEYS */;
INSERT INTO `input_server_listen_ips` VALUES
(1,'0.0.0.0','2026-09-22 18:52:27');
/*!40000 ALTER TABLE `input_server_listen_ips` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `input_tcp_connector_status`
--

DROP TABLE IF EXISTS `input_tcp_connector_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `input_tcp_connector_status` (
  `id` int(11) NOT NULL DEFAULT 0,
  `connector_ip` varchar(45) NOT NULL,
  `connector_port` int(11) NOT NULL,
  `role` enum('server','client') NOT NULL,
  `connection_type` enum('TCP','TLS') NOT NULL,
  `status` enum('online','offline','stale','connecting','failed') DEFAULT 'offline',
  `first_seen` datetime NOT NULL,
  `last_seen` datetime NOT NULL,
  `last_status_bin` varchar(32) DEFAULT NULL,
  `last_mapping_mask_bin` varchar(32) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `input_tcp_connector_status`
--

LOCK TABLES `input_tcp_connector_status` WRITE;
/*!40000 ALTER TABLE `input_tcp_connector_status` DISABLE KEYS */;
/*!40000 ALTER TABLE `input_tcp_connector_status` ENABLE KEYS */;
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
(1,0,'2026-10-07 11:28:50');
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
(100,1,200,1,300,1,400,1,50,NULL,60,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
/*!40000 ALTER TABLE `modbus_func_conf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `modbus_output`
--

DROP TABLE IF EXISTS `modbus_output`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `modbus_output` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `status` int(11) DEFAULT 0,
  `control` int(11) DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=8 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `modbus_output`
--

LOCK TABLES `modbus_output` WRITE;
/*!40000 ALTER TABLE `modbus_output` DISABLE KEYS */;
INSERT INTO `modbus_output` VALUES
(0,10,100),
(1,100,200),
(2,30,300),
(3,40,400),
(4,50,500),
(5,60,600),
(6,70,700),
(7,80,800);
/*!40000 ALTER TABLE `modbus_output` ENABLE KEYS */;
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
-- Table structure for table `mqtt_conf`
--

DROP TABLE IF EXISTS `mqtt_conf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `mqtt_conf` (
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
-- Dumping data for table `mqtt_conf`
--

LOCK TABLES `mqtt_conf` WRITE;
/*!40000 ALTER TABLE `mqtt_conf` DISABLE KEYS */;
INSERT INTO `mqtt_conf` VALUES
(0,NULL,1883,NULL,0,NULL,NULL,0,0,'input/status',0,0);
/*!40000 ALTER TABLE `mqtt_conf` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `mqtt_pub_conf`
--

DROP TABLE IF EXISTS `mqtt_pub_conf`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `mqtt_pub_conf` (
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
  `connection` tinyint(4) DEFAULT NULL,
  `broker_type` varchar(32) DEFAULT 'general',
  `aws_endpoint` varchar(255) DEFAULT '',
  `aws_region` varchar(50) DEFAULT '',
  `aws_thing_name` varchar(100) DEFAULT '',
  `aws_client_cert` varchar(255) DEFAULT '',
  `aws_private_key` varchar(255) DEFAULT '',
  `aws_ca_cert` varchar(255) DEFAULT '',
  `azure_iot_hostname` varchar(255) DEFAULT NULL,
  `azure_device_id` varchar(128) DEFAULT NULL,
  `azure_sas_token` text DEFAULT NULL,
  `azure_eventgrid_namespace` varchar(255) DEFAULT NULL,
  `azure_eventgrid_client_id` varchar(128) DEFAULT NULL,
  `azure_eventgrid_client_cert` varchar(255) DEFAULT NULL,
  `azure_eventgrid_private_key` varchar(255) DEFAULT NULL,
  `azure_eventgrid_ca_cert` varchar(255) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_pub_conf`
--

LOCK TABLES `mqtt_pub_conf` WRITE;
/*!40000 ALTER TABLE `mqtt_pub_conf` DISABLE KEYS */;
INSERT INTO `mqtt_pub_conf` VALUES
(0,NULL,8883,'publisher',0,'myuser','ykhmail',0,0,'input/status',0,0,'general','a1b2c3d4e5f6-ats.iot.us-east-1.amazonaws.com','us-east-1','ssssiiii','/etc/ssl/mqtt/certs/aws/client.crt','/etc/ssl/mqtt/certs/aws/client.key','/etc/ssl/mqtt/certs/aws/root-CA.crt',NULL,NULL,NULL,NULL,NULL,'/etc/ssl/mqtt/certs/azure/client.crt','/etc/ssl/mqtt/certs/azure/client.key','/etc/ssl/mqtt/certs/azure/root-CA.crt');
/*!40000 ALTER TABLE `mqtt_pub_conf` ENABLE KEYS */;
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
  `connection` tinyint(4) DEFAULT NULL,
  `broker_type` varchar(32) DEFAULT 'general',
  `aws_endpoint` varchar(255) DEFAULT '',
  `aws_region` varchar(50) DEFAULT '',
  `aws_thing_name` varchar(100) DEFAULT '',
  `aws_client_cert` varchar(255) DEFAULT '',
  `aws_private_key` varchar(255) DEFAULT '',
  `aws_ca_cert` varchar(255) DEFAULT '',
  `azure_iot_hostname` varchar(255) DEFAULT NULL,
  `azure_device_id` varchar(128) DEFAULT NULL,
  `azure_sas_token` text DEFAULT NULL,
  `azure_eventgrid_namespace` varchar(255) DEFAULT NULL,
  `azure_eventgrid_client_id` varchar(128) DEFAULT NULL,
  `azure_eventgrid_client_cert` varchar(255) DEFAULT NULL,
  `azure_eventgrid_private_key` varchar(255) DEFAULT NULL,
  `azure_eventgrid_ca_cert` varchar(255) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_sub_conf`
--

LOCK TABLES `mqtt_sub_conf` WRITE;
/*!40000 ALTER TABLE `mqtt_sub_conf` DISABLE KEYS */;
INSERT INTO `mqtt_sub_conf` VALUES
(0,'192.168.1.238',8883,NULL,0,'username','passwword',0,0,'input/status',NULL,NULL,'general',NULL,NULL,NULL,'/etc/ssl/mqtt/certs/aws/client.crt','/etc/ssl/mqtt/certs/aws/client.key','/etc/ssl/mqtt/certs/aws/root-CA.crt',NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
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
(1,0,0,'192.168.2.203','255.255.255.0','192.168.2.1','192.168.2.15',NULL,6,'TLS','CHAP','testing','leapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.203','255.255.255.0','192.168.1.1','192.168.1.15','F0:DA:7C:33:1D:BB',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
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
-- Table structure for table `opcua_client_config`
--

DROP TABLE IF EXISTS `opcua_client_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_client_config` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `enabled` tinyint(1) NOT NULL DEFAULT 0,
  `server_endpoint` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'opc.tcp://192.168.1.203:4840',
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
  `mode` enum('client','subscriber') COLLATE utf8mb4_unicode_ci DEFAULT 'client',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_client_config`
--

LOCK TABLES `opcua_client_config` WRITE;
/*!40000 ALTER TABLE `opcua_client_config` DISABLE KEYS */;
INSERT INTO `opcua_client_config` VALUES
(1,0,'','','urn:opcua:client','','','','','',10000,'2026-06-11 04:01:09','2026-08-11 00:59:26','client');
/*!40000 ALTER TABLE `opcua_client_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_client_connections`
--

DROP TABLE IF EXISTS `opcua_client_connections`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_client_connections` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `client_application` varchar(255) DEFAULT NULL,
  `status` enum('online','offline') DEFAULT 'offline',
  `first_seen` datetime DEFAULT current_timestamp(),
  `last_seen` datetime DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `client_application` (`client_application`),
  KEY `status` (`status`)
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_client_connections`
--

LOCK TABLES `opcua_client_connections` WRITE;
/*!40000 ALTER TABLE `opcua_client_connections` DISABLE KEYS */;
/*!40000 ALTER TABLE `opcua_client_connections` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_input_variables`
--

DROP TABLE IF EXISTS `opcua_input_variables`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_input_variables` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `relay_number` int(11) NOT NULL,
  `node_id` varchar(255) NOT NULL,
  `data_type` varchar(20) DEFAULT 'Boolean',
  `on_value` varchar(50) DEFAULT 'true',
  `off_value` varchar(50) DEFAULT 'false',
  `description` varchar(255) DEFAULT '',
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `relay_number` (`relay_number`),
  KEY `idx_relay_number` (`relay_number`)
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_input_variables`
--

LOCK TABLES `opcua_input_variables` WRITE;
/*!40000 ALTER TABLE `opcua_input_variables` DISABLE KEYS */;
INSERT INTO `opcua_input_variables` VALUES
(1,1,'ns=2;s=Input1','Boolean','true','false','Input 1 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(2,2,'ns=2;s=Input2','Boolean','true','false','Input 2 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(3,3,'ns=2;s=Input3','Boolean','true','false','Input 3 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(4,4,'ns=2;s=Input4','Boolean','true','false','Input 4 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(5,5,'ns=2;s=Input5','Boolean','true','false','Input 5 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(6,6,'ns=2;s=Input6','Boolean','true','false','Input 6 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(7,7,'ns=2;s=Input7','Boolean','true','false','Input 7 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(8,8,'ns=2;s=Input8','Boolean','true','false','Input 8 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(9,9,'ns=2;s=Input9','Boolean','true','false','Input 9  Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(10,10,'ns=2;s=Input10','Boolean','true','false','Input 10 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(11,11,'ns=2;s=Input11','Boolean','true','false','Input 11 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(12,12,'ns=2;s=Input12','Boolean','true','false','Input 12 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(13,13,'ns=2;s=Input13','Boolean','true','false','Input 13 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(14,14,'ns=2;s=Input14','Boolean','true','false','Input 14 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(15,15,'ns=2;s=Input15','Boolean','true','false','Input 15 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(16,16,'ns=2;s=Input16','Boolean','true','false','Input 16 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(17,17,'ns=2;s=Input17','Boolean','true','false','Input 17 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(18,18,'ns=2;s=Input18','Boolean','true','false','Input 18 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(19,19,'ns=2;s=Input19','Boolean','true','false','Input 19 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(20,20,'ns=2;s=Input20','Boolean','true','false','Input 20 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(21,21,'ns=2;s=Input21','Boolean','true','false','Input 21 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(22,22,'ns=2;s=Input22','Boolean','true','false','Input 22 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(23,23,'ns=2;s=Input23','Boolean','true','false','Input 23 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(24,24,'ns=2;s=Input24','Boolean','true','false','Input 24 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(25,25,'ns=2;s=Input25','Boolean','true','false','Input 25 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(26,26,'ns=2;s=Input26','Boolean','true','false','Input 26 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(27,27,'ns=2;s=Input27','Boolean','true','false','Input 27 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(28,28,'ns=2;s=Input28','Boolean','true','false','Input 28 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(29,29,'ns=2;s=Input29','Boolean','true','false','Input 29 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(30,30,'ns=2;s=Input30','Boolean','true','false','Input 30 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(31,31,'ns=2;s=Input31','Boolean','true','false','Input 31 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(32,32,'ns=2;s=Input32','Boolean','true','false','Input 32 Sensor','2026-06-13 02:16:01','2026-06-13 02:16:01');
/*!40000 ALTER TABLE `opcua_input_variables` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_output_variables`
--

DROP TABLE IF EXISTS `opcua_output_variables`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_output_variables` (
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
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_output_variables`
--

LOCK TABLES `opcua_output_variables` WRITE;
/*!40000 ALTER TABLE `opcua_output_variables` DISABLE KEYS */;
INSERT INTO `opcua_output_variables` VALUES
(1,1,'ns=2;s=Channel1','Boolean','Relay 1 control','true','false','2026-06-11 04:01:09','2026-08-11 01:00:50'),
(2,2,'ns=2;s=Channel2','Boolean','Relay 2 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(3,3,'ns=2;s=Channel3','Boolean','Relay 3 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(4,4,'ns=2;s=Channel4','Boolean','Relay 4 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(5,5,'ns=2;s=Channel5','Boolean','Relay 5 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(6,6,'ns=2;s=Channel6','Boolean','Relay 6 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(7,7,'ns=2;s=Channel7','Boolean','Relay 7 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(8,8,'ns=2;s=Channel8','Boolean','Relay 8 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:29'),
(9,9,'ns=2;s=Channel9','Boolean','Relay 9 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(10,10,'ns=2;s=Channel10','Boolean','Relay 10 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(11,11,'ns=2;s=Channel11','Boolean','Relay 11 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(12,12,'ns=2;s=Channel12','Boolean','Relay 12 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(13,13,'ns=2;s=Channel13','Boolean','Relay 13 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(14,14,'ns=2;s=Channel14','Boolean','Relay 14 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(15,15,'ns=2;s=Channel15','Boolean','Relay 15 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(16,16,'ns=2;s=Channel16','Boolean','Relay 16 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(17,17,'ns=2;s=Channel17','Boolean','Relay 17 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(18,18,'ns=2;s=Channel18','Boolean','Relay 18 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(19,19,'ns=2;s=Channel19','Boolean','Relay 19 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(20,20,'ns=2;s=Channel20','Boolean','Relay 20 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(21,21,'ns=2;s=Channel21','Boolean','Relay 21 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(22,22,'ns=2;s=Channel22','Boolean','Relay 22 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(23,23,'ns=2;s=Channel23','Boolean','Relay 23 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(24,24,'ns=2;s=Channel24','Boolean','Relay 24 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(25,25,'ns=2;s=Channel25','Boolean','Relay 25 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(26,26,'ns=2;s=Channel26','Boolean','Relay 26 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(27,27,'ns=2;s=Channel27','Boolean','Relay 27 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(28,28,'ns=2;s=Channel28','Boolean','Relay 28 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(29,29,'ns=2;s=Channel29','Boolean','Relay 29 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(30,30,'ns=2;s=Channel30','Boolean','Relay 30 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(31,31,'ns=2;s=Channel31','Boolean','Relay 31 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28'),
(32,32,'ns=2;s=Channel32','Boolean','Relay 32 control','true','false','2026-06-11 04:01:09','2026-06-25 06:17:28');
/*!40000 ALTER TABLE `opcua_output_variables` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_server_channel_history`
--

DROP TABLE IF EXISTS `opcua_server_channel_history`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_server_channel_history` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `channel_number` int(11) NOT NULL,
  `previous_state` tinyint(4) DEFAULT NULL,
  `new_state` tinyint(4) DEFAULT NULL,
  `changed_by` varchar(100) DEFAULT 'system',
  `changed_at` timestamp NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`),
  KEY `idx_channel_number` (`channel_number`),
  KEY `idx_changed_at` (`changed_at`)
) ENGINE=MyISAM AUTO_INCREMENT=133 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_channel_history`
--

LOCK TABLES `opcua_server_channel_history` WRITE;
/*!40000 ALTER TABLE `opcua_server_channel_history` DISABLE KEYS */;
INSERT INTO `opcua_server_channel_history` VALUES
(125,2,1,0,'system','2026-07-18 05:05:53'),
(126,2,0,1,'system','2026-07-18 05:05:54'),
(127,1,1,0,'system','2026-09-25 22:14:46'),
(128,2,1,0,'system','2026-09-25 22:14:46'),
(129,3,0,1,'system','2026-09-25 22:14:46'),
(130,4,0,1,'system','2026-09-25 22:14:46'),
(131,3,1,0,'system','2026-09-30 22:42:09'),
(132,4,1,0,'system','2026-09-30 22:42:09');
/*!40000 ALTER TABLE `opcua_server_channel_history` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_server_channels`
--

DROP TABLE IF EXISTS `opcua_server_channels`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_server_channels` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `channel_number` int(11) NOT NULL,
  `channel_name` varchar(50) NOT NULL,
  `node_id` varchar(255) NOT NULL,
  `data_type` varchar(20) DEFAULT 'Boolean',
  `default_state` tinyint(4) DEFAULT 0,
  `current_state` tinyint(4) DEFAULT 0,
  `description` varchar(255) DEFAULT '',
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `channel_number` (`channel_number`),
  KEY `idx_channel_number` (`channel_number`),
  KEY `idx_node_id` (`node_id`)
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_channels`
--

LOCK TABLES `opcua_server_channels` WRITE;
/*!40000 ALTER TABLE `opcua_server_channels` DISABLE KEYS */;
INSERT INTO `opcua_server_channels` VALUES
(1,1,'Channel 1','ns=2;s=Channel1','Boolean',0,0,'Digital Input Channel 1','2026-06-13 02:16:01','2026-09-25 22:14:46'),
(2,2,'Channel 2','ns=2;s=Channel2','Boolean',0,0,'Digital Input Channel 2','2026-06-13 02:16:01','2026-09-25 22:14:46'),
(3,3,'Channel 3','ns=2;s=Channel3','Boolean',0,0,'Digital Input Channel 3','2026-06-13 02:16:01','2026-09-30 22:42:09'),
(4,4,'Channel 4','ns=2;s=Channel4','Boolean',0,0,'Digital Input Channel 4','2026-06-13 02:16:01','2026-09-30 22:42:09'),
(5,5,'Channel 5','ns=2;s=Channel5','Boolean',0,0,'Digital Input Channel 5','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(6,6,'Channel 6','ns=2;s=Channel6','Boolean',0,0,'Digital Input Channel 6','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(7,7,'Channel 7','ns=2;s=Channel7','Boolean',0,0,'Digital Input Channel 7','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(8,8,'Channel 8','ns=2;s=Channel8','Boolean',0,0,'Digital Input Channel 8','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(9,9,'Channel 9','ns=2;s=Channel9','Boolean',0,0,'Digital Input Channel 9','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(10,10,'Channel 10','ns=2;s=Channel10','Boolean',0,0,'Digital Input Channel 10','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(11,11,'Channel 11','ns=2;s=Channel11','Boolean',0,0,'Digital Input Channel 11','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(12,12,'Channel 12','ns=2;s=Channel12','Boolean',0,0,'Digital Input Channel 12','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(13,13,'Channel 13','ns=2;s=Channel13','Boolean',0,0,'Digital Input Channel 13','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(14,14,'Channel 14','ns=2;s=Channel14','Boolean',0,0,'Digital Input Channel 14','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(15,15,'Channel 15','ns=2;s=Channel15','Boolean',0,0,'Digital Input Channel 15','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(16,16,'Channel 16','ns=2;s=Channel16','Boolean',0,0,'Digital Input Channel 16','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(17,17,'Channel 17','ns=2;s=Channel17','Boolean',0,0,'Digital Input Channel 17','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(18,18,'Channel 18','ns=2;s=Channel18','Boolean',0,0,'Digital Input Channel 18','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(19,19,'Channel 19','ns=2;s=Channel19','Boolean',0,0,'Digital Input Channel 19','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(20,20,'Channel 20','ns=2;s=Channel20','Boolean',0,0,'Digital Input Channel 20','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(21,21,'Channel 21','ns=2;s=Channel21','Boolean',0,0,'Digital Input Channel 21','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(22,22,'Channel 22','ns=2;s=Channel22','Boolean',0,0,'Digital Input Channel 22','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(23,23,'Channel 23','ns=2;s=Channel23','Boolean',0,0,'Digital Input Channel 23','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(24,24,'Channel 24','ns=2;s=Channel24','Boolean',0,0,'Digital Input Channel 24','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(25,25,'Channel 25','ns=2;s=Channel25','Boolean',0,0,'Digital Input Channel 25','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(26,26,'Channel 26','ns=2;s=Channel26','Boolean',0,0,'Digital Input Channel 26','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(27,27,'Channel 27','ns=2;s=Channel27','Boolean',0,0,'Digital Input Channel 27','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(28,28,'Channel 28','ns=2;s=Channel28','Boolean',0,0,'Digital Input Channel 28','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(29,29,'Channel 29','ns=2;s=Channel29','Boolean',0,0,'Digital Input Channel 29','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(30,30,'Channel 30','ns=2;s=Channel30','Boolean',0,0,'Digital Input Channel 30','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(31,31,'Channel 31','ns=2;s=Channel31','Boolean',0,0,'Digital Input Channel 31','2026-06-13 02:16:01','2026-06-13 02:16:01'),
(32,32,'Channel 32','ns=2;s=Channel32','Boolean',0,0,'Digital Input Channel 32','2026-06-13 02:16:01','2026-06-13 02:16:01');
/*!40000 ALTER TABLE `opcua_server_channels` ENABLE KEYS */;
UNLOCK TABLES;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = latin1 */ ;
/*!50003 SET character_set_results = latin1 */ ;
/*!50003 SET collation_connection  = latin1_swedish_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'STRICT_TRANS_TABLES,ERROR_FOR_DIVISION_BY_ZERO,NO_AUTO_CREATE_USER,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER IF NOT EXISTS log_channel_state_change
AFTER UPDATE ON opcua_server_channels
FOR EACH ROW
BEGIN
    IF OLD.current_state != NEW.current_state THEN
        INSERT INTO opcua_server_channel_history (
            channel_number,
            previous_state,
            new_state,
            changed_by
        )
        VALUES (
            NEW.channel_number,
            OLD.current_state,
            NEW.current_state,
            'system'
        );
    END IF;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;

--
-- Table structure for table `opcua_server_config`
--

DROP TABLE IF EXISTS `opcua_server_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_server_config` (
  `id` int(11) NOT NULL DEFAULT 1,
  `enabled` tinyint(4) DEFAULT 0,
  `server_endpoint` varchar(255) DEFAULT 'opc.tcp://0.0.0.0:4840',
  `server_name` varchar(255) DEFAULT 'OPC UA Server',
  `server_url` varchar(255) DEFAULT 'urn:opcua:server',
  `security_policy` varchar(50) DEFAULT 'None',
  `security_mode` varchar(50) DEFAULT 'None',
  `auth_type` varchar(50) DEFAULT 'Anonymous',
  `username` varchar(100) DEFAULT '',
  `password` varchar(100) DEFAULT '',
  `timeout_ms` int(11) DEFAULT 10000,
  `scan_interval_ms` int(11) DEFAULT 1000,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  `mode` enum('server','publisher') DEFAULT 'server',
  `pub_enabled` tinyint(4) DEFAULT 0,
  `pub_transport_profile` varchar(100) DEFAULT 'http://opcfoundation.org/UA-Profile/Transport/pubsub-udp-uadp',
  `pub_network_interface` varchar(50) DEFAULT '0.0.0.0',
  `pub_multicast_address` varchar(50) DEFAULT '224.0.0.22',
  `pub_port` int(11) DEFAULT 4840,
  `pub_publisher_id` int(11) DEFAULT 2234,
  `pub_publishing_interval` int(11) DEFAULT 1000,
  `pub_security_mode` varchar(20) DEFAULT 'None',
  `pub_security_policy` varchar(50) DEFAULT 'None',
  `pub_channels` varchar(255) DEFAULT '1,2,3,4,5,6,7,8',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_config`
--

LOCK TABLES `opcua_server_config` WRITE;
/*!40000 ALTER TABLE `opcua_server_config` DISABLE KEYS */;
INSERT INTO `opcua_server_config` VALUES
(1,0,'opc.tcp://0.0.0.0:4840','OPC UA Server','urn:opcua:server','None','None','Anonymous','','',10000,1000,'2026-06-13 02:16:01','2026-09-30 23:21:55','publisher',1,'http://opcfoundation.org/UA-Profile/Transport/pubsub-udp-uadp','0.0.0.0','224.0.0.22',4840,2234,1000,'None','None','');
/*!40000 ALTER TABLE `opcua_server_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_server_sessions`
--

DROP TABLE IF EXISTS `opcua_server_sessions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_server_sessions` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `session_id` varchar(255) NOT NULL,
  `client_endpoint` varchar(255) DEFAULT NULL,
  `username` varchar(100) DEFAULT NULL,
  `connected_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `disconnected_at` timestamp NULL DEFAULT NULL,
  `last_activity` timestamp NULL DEFAULT NULL,
  `bytes_sent` bigint(20) DEFAULT 0,
  `bytes_received` bigint(20) DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `idx_session_id` (`session_id`),
  KEY `idx_connected_at` (`connected_at`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_sessions`
--

LOCK TABLES `opcua_server_sessions` WRITE;
/*!40000 ALTER TABLE `opcua_server_sessions` DISABLE KEYS */;
/*!40000 ALTER TABLE `opcua_server_sessions` ENABLE KEYS */;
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
  `counter` int(10) unsigned DEFAULT 0,
  `schedule_values` longtext DEFAULT NULL,
  `schedule_fallback` tinyint(1) DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `output`
--

LOCK TABLES `output` WRITE;
/*!40000 ALTER TABLE `output` DISABLE KEYS */;
INSERT INTO `output` VALUES
(0,0,0,7,'','',0,0,'2026-10-07 18:29:14',0,1,'0.0.0.0',0,'[{\"time\":\"08:56\",\"value\":0,\"days\":\"weekdays\"},{\"time\":\"08:57\",\"value\":1,\"days\":\"weekdays\"},{\"time\":\"08:58\",\"value\":0,\"days\":\"weekdays\"},{\"time\":\"08:59\",\"value\":1,\"days\":\"weekdays\"},{\"time\":\"09:00\",\"value\":0,\"days\":\"weekdays\"},{\"time\":\"09:01\",\"value\":1,\"days\":\"weekdays\"},{\"time\":\"09:02\",\"value\":0,\"days\":\"weekdays\"}]',0),
(1,0,0,7,'','',0,0,'2026-10-07 18:29:20',1,1,'0.0.0.0',0,'[{\"time\":\"18:00\",\"value\":1,\"days\":\"daily\"},{\"time\":\"19:00\",\"value\":0,\"days\":\"daily\"},{\"time\":\"20:00\",\"value\":1,\"days\":\"daily\"},{\"time\":\"21:10\",\"value\":0,\"days\":\"daily\"},{\"time\":\"22:00\",\"value\":1,\"days\":\"daily\"},{\"time\":\"23:00\",\"value\":0,\"days\":\"daily\"},{\"time\":\"00:00\",\"value\":1,\"days\":\"daily\"},{\"time\":\"08:00\",\"value\":0,\"days\":\"daily\"}]',0),
(2,0,0,7,'','',0,0,'2026-10-07 18:29:26',2,1,'0.0.0.0',0,'[{\"time\":\"00:33\",\"value\":1,\"days\":\"hourly\"},{\"time\":\"00:36\",\"value\":0,\"days\":\"hourly\"},{\"time\":\"00:38\",\"value\":1,\"days\":\"hourly\"},{\"time\":\"00:42\",\"value\":0,\"days\":\"hourly\"}]',0),
(3,0,0,7,'','',0,0,'2026-10-07 18:29:34',3,1,'0.0.0.0',0,'[{\"time\":\"08:38\",\"value\":1,\"days\":\"daily\"},{\"time\":\"08:40\",\"value\":0,\"days\":\"daily\"},{\"time\":\"08:41\",\"value\":1,\"days\":\"daily\"},{\"time\":\"08:42\",\"value\":0,\"days\":\"daily\"},{\"time\":\"08:43\",\"value\":1,\"days\":\"daily\"},{\"time\":\"08:46\",\"value\":0,\"days\":\"daily\"}]',0),
(4,0,0,7,'','',1,0,'2026-09-16 22:29:08',4,1,'0.0.0.0',0,NULL,0),
(5,0,0,7,'','',0,0,'2026-05-01 03:01:25',5,1,'0.0.0.0',0,NULL,0),
(6,0,0,7,'','',0,0,'2026-05-01 03:01:25',6,1,'0.0.0.0',0,NULL,0),
(7,0,0,7,'','',0,0,'2026-09-15 18:13:22',7,1,'0.0.0.0',0,NULL,0),
(8,0,0,7,'','',0,0,'2026-05-01 03:01:25',8,1,'0.0.0.0',0,NULL,0),
(9,0,0,7,'','',0,0,'2026-05-01 03:01:25',9,1,'0.0.0.0',0,NULL,0),
(10,0,0,7,'','',0,0,'2026-05-01 03:01:25',10,1,'0.0.0.0',0,NULL,0),
(11,0,0,7,'','',0,0,'2026-05-02 05:55:29',11,1,'0.0.0.0',0,NULL,0),
(12,0,0,7,'','',0,0,'2026-03-31 10:41:28',12,1,'0.0.0.0',0,NULL,0),
(13,0,0,7,'','',0,0,'2026-03-31 10:41:28',13,1,'0.0.0.0',0,NULL,0),
(14,0,0,7,'','',0,0,'2026-03-31 10:41:28',14,1,'0.0.0.0',0,NULL,0),
(15,0,0,7,'','',0,0,'2026-03-31 10:41:28',15,1,'0.0.0.0',0,NULL,0),
(16,0,0,7,'','',0,0,'2026-03-31 10:41:28',16,1,'0.0.0.0',0,NULL,0),
(17,0,0,7,'','',0,0,'2026-03-31 10:41:28',17,1,'0.0.0.0',0,NULL,0),
(18,0,0,7,'','',0,0,'2026-03-31 10:41:28',18,1,'0.0.0.0',0,NULL,0),
(19,0,0,7,'','',0,0,'2026-03-31 10:41:28',19,1,'0.0.0.0',0,NULL,0),
(20,0,0,7,'','',0,0,'2026-03-31 10:41:28',20,1,'0.0.0.0',0,NULL,0),
(21,0,0,7,'','',0,0,'2026-03-31 10:41:28',21,1,'0.0.0.0',0,NULL,0),
(22,0,0,7,'','',0,0,'2026-03-31 10:41:28',22,1,'0.0.0.0',0,NULL,0),
(23,0,0,7,'','',0,0,'2026-03-31 10:41:28',23,1,'0.0.0.0',0,NULL,0),
(24,0,0,7,'','',0,0,'2026-03-31 10:41:28',24,1,'0.0.0.0',0,NULL,0),
(25,0,0,7,'','',0,0,'2026-03-31 10:41:28',25,1,'0.0.0.0',0,NULL,0),
(26,0,0,7,'','',0,0,'2026-03-31 10:41:28',26,1,'0.0.0.0',0,NULL,0),
(27,0,0,7,'','',0,0,'2026-03-31 10:41:28',27,1,'0.0.0.0',0,NULL,0),
(28,0,0,7,'','',0,0,'2026-03-31 10:41:28',28,1,'0.0.0.0',0,NULL,0),
(29,0,0,7,'','',0,0,'2026-03-31 10:41:28',29,1,'0.0.0.0',0,NULL,0),
(30,0,0,7,'','',0,0,'2026-03-31 10:41:28',30,1,'0.0.0.0',0,NULL,0),
(31,0,0,7,'','',0,0,'2026-03-31 10:41:28',31,1,'0.0.0.0',0,NULL,0);
/*!40000 ALTER TABLE `output` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `output_server_listen_ips`
--

DROP TABLE IF EXISTS `output_server_listen_ips`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `output_server_listen_ips` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `ip_address` varchar(45) NOT NULL,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  PRIMARY KEY (`id`),
  UNIQUE KEY `uniq_ip_address` (`ip_address`)
) ENGINE=MyISAM AUTO_INCREMENT=14 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `output_server_listen_ips`
--

LOCK TABLES `output_server_listen_ips` WRITE;
/*!40000 ALTER TABLE `output_server_listen_ips` DISABLE KEYS */;
INSERT INTO `output_server_listen_ips` VALUES
(1,'0.0.0.0','2026-10-05 21:28:44');
/*!40000 ALTER TABLE `output_server_listen_ips` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `output_tcp_connector_status`
--

DROP TABLE IF EXISTS `output_tcp_connector_status`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `output_tcp_connector_status` (
  `id` int(11) NOT NULL DEFAULT 0,
  `connector_ip` varchar(45) NOT NULL,
  `connector_port` int(11) NOT NULL,
  `role` enum('server','client') NOT NULL,
  `connection_type` enum('TCP','TLS') NOT NULL,
  `status` enum('online','offline','stale','connecting','failed') DEFAULT 'offline',
  `first_seen` datetime NOT NULL,
  `last_seen` datetime NOT NULL,
  `last_status_bin` varchar(32) DEFAULT NULL,
  `last_mapping_mask_bin` varchar(32) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `output_tcp_connector_status`
--

LOCK TABLES `output_tcp_connector_status` WRITE;
/*!40000 ALTER TABLE `output_tcp_connector_status` DISABLE KEYS */;
/*!40000 ALTER TABLE `output_tcp_connector_status` ENABLE KEYS */;
UNLOCK TABLES;


--
-- Table structure for table `pair_i`
--

DROP TABLE IF EXISTS `pair_i`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pair_i` (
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
-- Dumping data for table `pair_i`
--

LOCK TABLES `pair_i` WRITE;
/*!40000 ALTER TABLE `pair_i` DISABLE KEYS */;
INSERT INTO `pair_i` VALUES
(0,0,'192.168.1.203',6402,1,0,0);
/*!40000 ALTER TABLE `pair_i` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `pair_io`
--

DROP TABLE IF EXISTS `pair_io`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pair_io` (
  `link` tinyint(4) DEFAULT 0,
  `mode` tinyint(4) DEFAULT 0,
  `type` tinyint(4) DEFAULT 0,
  `pairip` varchar(16) NOT NULL,
  `port` int(11) DEFAULT NULL,
  `crypto` tinyint(4) DEFAULT NULL,
  `alarm` tinyint(4) DEFAULT NULL,
  `connection` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `pair_io`
--

LOCK TABLES `pair_io` WRITE;
/*!40000 ALTER TABLE `pair_io` DISABLE KEYS */;
INSERT INTO `pair_io` VALUES
(0,1,1,'192.168.1.203',6402,0,0,0);
/*!40000 ALTER TABLE `pair_io` ENABLE KEYS */;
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
(0,1,'',6402,1,0,0);
/*!40000 ALTER TABLE `pair_o` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `pub_allowed_ip`
--

DROP TABLE IF EXISTS `pub_allowed_ip`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pub_allowed_ip` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `ip` varchar(20) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=4 DEFAULT CHARSET=latin1;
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
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=utf8mb4;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `relay_status`
--

LOCK TABLES `relay_status` WRITE;
/*!40000 ALTER TABLE `relay_status` DISABLE KEYS */;
INSERT INTO `relay_status` VALUES
(1,1,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(2,2,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(3,3,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(4,4,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(5,5,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(6,6,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(7,7,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(8,8,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(9,9,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(10,10,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(11,11,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(12,12,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(13,13,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(14,14,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(15,15,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(16,16,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(17,17,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(18,18,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(19,19,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(20,20,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(21,21,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(22,22,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(23,23,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(24,24,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(25,25,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(26,26,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(27,27,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(28,28,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(29,29,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(30,30,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(31,31,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45'),
(32,32,0,'',NULL,'2026-06-11 02:37:45','2026-06-11 02:37:45');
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
) ENGINE=MyISAM AUTO_INCREMENT=11 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv3_user`
--

LOCK TABLES `snmpv3_user` WRITE;
/*!40000 ALTER TABLE `snmpv3_user` DISABLE KEYS */;
INSERT INTO `snmpv3_user` VALUES
(1,'rlh',1,1,'authPassword',1,'authPassword',2,'22',NULL);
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
(1,'rlhinput',0,'.1.3.6.1.4.1.38714');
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
) ENGINE=MyISAM AUTO_INCREMENT=13 DEFAULT CHARSET=latin1;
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
(1,0,1,1,1,1,NULL,0,0,5,'2026-09-25 22:16:41');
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
(1,0,'',NULL,'2026-08-11 02:31:21',NULL);
/*!40000 ALTER TABLE `system_alarm_status` ENABLE KEYS */;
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
  `auth_pass` varchar(20) DEFAULT NULL,
  `privacy` tinyint(4) NOT NULL DEFAULT 0,
  `pri_pass` varchar(20) DEFAULT NULL,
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
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap_alarm_off`
--

LOCK TABLES `trap_alarm_off` WRITE;
/*!40000 ALTER TABLE `trap_alarm_off` DISABLE KEYS */;
INSERT INTO `trap_alarm_off` VALUES
(1,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(2,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(5,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(6,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(7,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(8,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(9,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(10,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(11,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(12,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(13,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(14,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(15,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(16,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(17,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(18,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(19,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(20,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(21,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(22,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(23,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(24,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(25,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(26,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(27,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(28,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(29,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(30,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(31,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(32,0,0,'','',2,0,'','','',NULL,NULL,NULL);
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
) ENGINE=MyISAM AUTO_INCREMENT=33 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `trap_alarm_on`
--

LOCK TABLES `trap_alarm_on` WRITE;
/*!40000 ALTER TABLE `trap_alarm_on` DISABLE KEYS */;
INSERT INTO `trap_alarm_on` VALUES
(1,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(2,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(5,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(6,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(7,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(8,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(9,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(10,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(11,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(12,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(13,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(14,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(15,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(16,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(17,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(18,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(19,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(20,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(21,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(22,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(23,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(24,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(25,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(26,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(27,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(28,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(29,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(30,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(31,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(32,0,0,'','',2,0,'','','',NULL,NULL,NULL);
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
  `cert_self` tinyint(4) DEFAULT NULL,
  `cert_upload` tinyint(4) DEFAULT NULL,
  `cert_delete` tinyint(4) DEFAULT NULL,
  `network_eth1` tinyint(4) DEFAULT NULL,
  `hostname` tinyint(4) DEFAULT NULL,
  `restore_factory` tinyint(4) DEFAULT NULL,
  `set_file` tinyint(4) DEFAULT NULL,
  `trap_receiver` tinyint(4) DEFAULT NULL,
  `mqtt_broker` tinyint(4) DEFAULT NULL,
  `mqtt_pub` tinyint(4) DEFAULT NULL,
  `mqtt_sub` tinyint(4) DEFAULT NULL,
  `dds_pub` tinyint(4) DEFAULT NULL,
  `dds_sub` tinyint(4) DEFAULT NULL,
  `opcua_client` tinyint(4) NOT NULL DEFAULT 0,
  `opcua_server` tinyint(4) NOT NULL DEFAULT 0
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `updated`
--

LOCK TABLES `updated` WRITE;
/*!40000 ALTER TABLE `updated` DISABLE KEYS */;
INSERT INTO `updated` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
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
(1,1,1,443,80,0,'rlh-io.com','6fa096e5d640bb8064d3db5715e831fe');
/*!40000 ALTER TABLE `web` ENABLE KEYS */;
UNLOCK TABLES;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-10-07 11:29:57
