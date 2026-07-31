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
-- Table structure for table `analog_input`
--

DROP TABLE IF EXISTS `analog_input`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `pair` tinyint(4) DEFAULT NULL,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `threshold_low` float DEFAULT NULL,
  `threshold_high` float DEFAULT NULL,
  `threshold_start` time DEFAULT NULL,
  `threshold_end` time DEFAULT NULL,
  `cali_min` int(11) DEFAULT NULL,
  `cali_max` int(11) DEFAULT NULL,
  `real_value` int(11) DEFAULT NULL,
  `calibration` tinyint(4) DEFAULT NULL,
  `decimal_value` float DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=5 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input`
--

LOCK TABLES `analog_input` WRITE;
/*!40000 ALTER TABLE `analog_input` DISABLE KEYS */;
INSERT INTO `analog_input` VALUES
(1,'Input 1','Sensor 1 description',1,1,1,4,20,'00:00:00','23:59:59',7053,35219,84,1,0.041184),
(2,'Input 2','Sensor 2 description',1,1,1,10,150,'01:00:00','22:30:00',100,1200,0,2,0),
(3,'Input 3','Sensor 3 description',2,0,1,5,200,'02:00:00','21:00:00',200,1500,21,1,1.79692),
(4,'Input 4','Sensor 4 description',0,0,0,20,250,'03:00:00','20:00:00',7185,35680,140,1,0.044218);
/*!40000 ALTER TABLE `analog_input` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output`
--

DROP TABLE IF EXISTS `analog_output`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `source` tinyint(4) DEFAULT NULL,
  `selected_input` tinyint(4) DEFAULT NULL,
  `constant_output` float DEFAULT NULL,
  `offset_check` tinyint(4) DEFAULT NULL,
  `offset_adj` float DEFAULT 0,
  `gain_check` tinyint(4) DEFAULT NULL,
  `gain_adj` float DEFAULT 1,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `retain` tinyint(4) DEFAULT NULL,
  `trap_receiver` tinyint(4) DEFAULT NULL,
  `threshold_low` float DEFAULT NULL,
  `threshold_high` float DEFAULT NULL,
  `threshold_start` time DEFAULT NULL,
  `threshold_end` time DEFAULT NULL,
  `calibration` tinyint(4) DEFAULT NULL,
  `cali_set` tinyint(4) DEFAULT NULL,
  `cali_set_value` int(11) DEFAULT 0,
  `cali_min` int(11) DEFAULT NULL,
  `cali_max` int(11) DEFAULT NULL,
  `hex_value` int(11) DEFAULT NULL,
  `set_value` float DEFAULT 0,
  `actual_value` float DEFAULT 0,
  `mapping_protocol` tinyint(4) DEFAULT 1,
  `mapping_device` varchar(30) DEFAULT '0.0.0.0',
  `counter` int(10) unsigned DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=5 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output`
--

LOCK TABLES `analog_output` WRITE;
/*!40000 ALTER TABLE `analog_output` DISABLE KEYS */;
INSERT INTO `analog_output` VALUES
(1,'Output1','Analog Output 1123444',1,1,0,0,0,0,1,0,0,1,0,0,10,'00:00:00','23:59:00',0,0,32767,6527,32767,0,0,0,3,'eeeeeeeeeee',0),
(2,'Output2','Analog Output2',1,NULL,5,0,0,0,1,0,0,0,2,0,10,'00:00:00','23:59:00',0,0,0,100,900,16383,0,5,1,'0.0.0.0',0),
(3,'Output3','Analog Output 3',0,NULL,0,0,0,0,1,0,0,0,3,0,10,'00:00:00','23:59:59',0,0,0,50,1050,0,0,0,1,'0.0.0.0',0),
(4,'Output4','Analog Output 4',1,2,0,0,0,0,1,0,0,1,0,0,10,'00:00:00','23:59:00',0,0,0,50,1050,0,0,0,2,'1.2.3.4',0);
/*!40000 ALTER TABLE `analog_output` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output_ch1`
--

DROP TABLE IF EXISTS `analog_output_ch1`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output_ch1` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=186 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch1`
--

LOCK TABLES `analog_output_ch1` WRITE;
/*!40000 ALTER TABLE `analog_output_ch1` DISABLE KEYS */;
INSERT INTO `analog_output_ch1` VALUES
(179,0,'2026-07-31 10:40:49'),
(180,0,'2026-07-31 10:50:49'),
(181,0,'2026-07-31 11:00:49'),
(182,0,'2026-07-31 11:10:49'),
(183,0,'2026-07-31 11:20:50'),
(184,0,'2026-07-31 11:30:50'),
(185,0,'2026-07-31 11:40:50'),
(162,0,'2026-07-31 07:50:47'),
(163,0,'2026-07-31 08:00:47'),
(164,0,'2026-07-31 08:10:48'),
(165,0,'2026-07-31 08:20:48'),
(166,0,'2026-07-31 08:30:48'),
(167,0,'2026-07-31 08:40:48'),
(168,0,'2026-07-31 08:50:48'),
(169,0,'2026-07-31 09:00:48'),
(170,0,'2026-07-31 09:10:48'),
(171,0,'2026-07-31 09:20:48'),
(172,0,'2026-07-31 09:30:48'),
(173,0,'2026-07-31 09:40:48'),
(174,0,'2026-07-31 09:50:49'),
(175,0,'2026-07-31 10:00:49'),
(176,0,'2026-07-31 10:10:49'),
(177,0,'2026-07-31 10:20:49'),
(178,0,'2026-07-31 10:30:49');
/*!40000 ALTER TABLE `analog_output_ch1` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output_ch2`
--

DROP TABLE IF EXISTS `analog_output_ch2`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output_ch2` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=186 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch2`
--

LOCK TABLES `analog_output_ch2` WRITE;
/*!40000 ALTER TABLE `analog_output_ch2` DISABLE KEYS */;
INSERT INTO `analog_output_ch2` VALUES
(179,5,'2026-07-31 10:40:49'),
(180,5,'2026-07-31 10:50:49'),
(181,5,'2026-07-31 11:00:49'),
(182,5,'2026-07-31 11:10:49'),
(183,5,'2026-07-31 11:20:50'),
(184,5,'2026-07-31 11:30:50'),
(185,5,'2026-07-31 11:40:50'),
(162,5,'2026-07-31 07:50:47'),
(163,5,'2026-07-31 08:00:47'),
(164,5,'2026-07-31 08:10:48'),
(165,5,'2026-07-31 08:20:48'),
(166,5,'2026-07-31 08:30:48'),
(167,5,'2026-07-31 08:40:48'),
(168,5,'2026-07-31 08:50:48'),
(169,5,'2026-07-31 09:00:48'),
(170,5,'2026-07-31 09:10:48'),
(171,5,'2026-07-31 09:20:48'),
(172,5,'2026-07-31 09:30:48'),
(173,5,'2026-07-31 09:40:48'),
(174,5,'2026-07-31 09:50:49'),
(175,5,'2026-07-31 10:00:49'),
(176,5,'2026-07-31 10:10:49'),
(177,5,'2026-07-31 10:20:49'),
(178,5,'2026-07-31 10:30:49');
/*!40000 ALTER TABLE `analog_output_ch2` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output_ch3`
--

DROP TABLE IF EXISTS `analog_output_ch3`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output_ch3` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=186 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch3`
--

LOCK TABLES `analog_output_ch3` WRITE;
/*!40000 ALTER TABLE `analog_output_ch3` DISABLE KEYS */;
INSERT INTO `analog_output_ch3` VALUES
(179,0,'2026-07-31 10:40:49'),
(180,0,'2026-07-31 10:50:49'),
(181,0,'2026-07-31 11:00:49'),
(182,0,'2026-07-31 11:10:49'),
(183,0,'2026-07-31 11:20:50'),
(184,0,'2026-07-31 11:30:50'),
(185,0,'2026-07-31 11:40:50'),
(162,0,'2026-07-31 07:50:47'),
(163,0,'2026-07-31 08:00:47'),
(164,0,'2026-07-31 08:10:48'),
(165,0,'2026-07-31 08:20:48'),
(166,0,'2026-07-31 08:30:48'),
(167,0,'2026-07-31 08:40:48'),
(168,0,'2026-07-31 08:50:48'),
(169,0,'2026-07-31 09:00:48'),
(170,0,'2026-07-31 09:10:48'),
(171,0,'2026-07-31 09:20:48'),
(172,0,'2026-07-31 09:30:48'),
(173,0,'2026-07-31 09:40:48'),
(174,0,'2026-07-31 09:50:49'),
(175,0,'2026-07-31 10:00:49'),
(176,0,'2026-07-31 10:10:49'),
(177,0,'2026-07-31 10:20:49'),
(178,0,'2026-07-31 10:30:49');
/*!40000 ALTER TABLE `analog_output_ch3` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output_ch4`
--

DROP TABLE IF EXISTS `analog_output_ch4`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output_ch4` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=186 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch4`
--

LOCK TABLES `analog_output_ch4` WRITE;
/*!40000 ALTER TABLE `analog_output_ch4` DISABLE KEYS */;
INSERT INTO `analog_output_ch4` VALUES
(179,0,'2026-07-31 10:40:49'),
(180,0,'2026-07-31 10:50:49'),
(181,0,'2026-07-31 11:00:49'),
(182,0,'2026-07-31 11:10:49'),
(183,0,'2026-07-31 11:20:50'),
(184,0,'2026-07-31 11:30:50'),
(185,0,'2026-07-31 11:40:50'),
(162,0,'2026-07-31 07:50:47'),
(163,0,'2026-07-31 08:00:47'),
(164,0,'2026-07-31 08:10:48'),
(165,0,'2026-07-31 08:20:48'),
(166,0,'2026-07-31 08:30:48'),
(167,0,'2026-07-31 08:40:48'),
(168,0,'2026-07-31 08:50:48'),
(169,0,'2026-07-31 09:00:48'),
(170,0,'2026-07-31 09:10:48'),
(171,0,'2026-07-31 09:20:48'),
(172,0,'2026-07-31 09:30:48'),
(173,0,'2026-07-31 09:40:48'),
(174,0,'2026-07-31 09:50:49'),
(175,0,'2026-07-31 10:00:49'),
(176,0,'2026-07-31 10:10:49'),
(177,0,'2026-07-31 10:20:49'),
(178,0,'2026-07-31 10:30:49');
/*!40000 ALTER TABLE `analog_output_ch4` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_output_trap`
--

DROP TABLE IF EXISTS `analog_output_trap`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_output_trap` (
  `id` int(11) NOT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `value` float DEFAULT NULL,
  `type` tinyint(4) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_trap`
--

LOCK TABLES `analog_output_trap` WRITE;
/*!40000 ALTER TABLE `analog_output_trap` DISABLE KEYS */;
INSERT INTO `analog_output_trap` VALUES
(1,0,0,0),
(2,0,0,0),
(3,0,0,0),
(4,0,0,0),
(5,0,0,0),
(6,0,0,0),
(7,0,0,0),
(8,0,0,0);
/*!40000 ALTER TABLE `analog_output_trap` ENABLE KEYS */;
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
) ENGINE=MyISAM AUTO_INCREMENT=31 DEFAULT CHARSET=utf8mb4 COMMENT='Conditions for each rule';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_conditions`
--

LOCK TABLES `cle_conditions` WRITE;
/*!40000 ALTER TABLE `cle_conditions` DISABLE KEYS */;
INSERT INTO `cle_conditions` VALUES
(30,28,'mqtt','temperature','==','20','string');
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
) ENGINE=MyISAM AUTO_INCREMENT=816 DEFAULT CHARSET=latin1 COMMENT='All incoming messages from MQTT/DDS/OPC-UA subscribers';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_incoming_messages`
--

LOCK TABLES `cle_incoming_messages` WRITE;
/*!40000 ALTER TABLE `cle_incoming_messages` DISABLE KEYS */;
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
  `action` enum('set_value','set_with_delay','ramp','increment','decrement') NOT NULL DEFAULT 'set_value',
  `action_value` varchar(50) DEFAULT NULL COMMENT 'For pulse duration in seconds',
  `delay_seconds` float DEFAULT 0,
  `ramp_duration` float DEFAULT 0,
  `step_value` float DEFAULT 0,
  `priority` int(11) NOT NULL DEFAULT 0 COMMENT 'Higher = executes first',
  `is_enabled` tinyint(1) NOT NULL DEFAULT 1,
  `cooldown_seconds` int(11) NOT NULL DEFAULT 0 COMMENT 'Min seconds between triggers',
  `last_triggered_at` timestamp NULL DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_output_id` (`output_id`),
  KEY `idx_enabled` (`is_enabled`),
  KEY `idx_priority` (`priority`),
  KEY `idx_protocol` (`source_protocol`)
) ENGINE=MyISAM AUTO_INCREMENT=29 DEFAULT CHARSET=utf8mb4 COMMENT='CLE Rules';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `cle_rules`
--

LOCK TABLES `cle_rules` WRITE;
/*!40000 ALTER TABLE `cle_rules` DISABLE KEYS */;
INSERT INTO `cle_rules` VALUES
(27,1,'mqtt','AND','set_value','5',0,0,0,1,1,0,NULL),
(28,1,'mqtt','AND','increment','1.2',0,0,0,1,1,0,NULL);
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
(1,0,0,0,0,0,'2026-07-22 05:58:50');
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
(1,1,42,'device/relay/1/state','int','RELIABLE','TRANSIENT_LOCAL',100,'Publisher1','Subscriber456','1237',1,'RTPS_UDP',0);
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
-- Table structure for table `device`
--

DROP TABLE IF EXISTS `device`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `device` (
  `id` int(11) NOT NULL,
  `device_type` tinyint(4) NOT NULL COMMENT '0 = 4~20mA, 1 = 0~10VDC',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `device`
--

LOCK TABLES `device` WRITE;
/*!40000 ALTER TABLE `device` DISABLE KEYS */;
INSERT INTO `device` VALUES
(1,1);
/*!40000 ALTER TABLE `device` ENABLE KEYS */;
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
('smartanalogoutput');
/*!40000 ALTER TABLE `device_hosts` ENABLE KEYS */;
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
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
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
) ENGINE=MyISAM AUTO_INCREMENT=29 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `event_log`
--

LOCK TABLES `event_log` WRITE;
/*!40000 ALTER TABLE `event_log` DISABLE KEYS */;
INSERT INTO `event_log` VALUES
(1,'2026-07-30 23:08:52','System: The event log was cleared'),
(2,'2026-07-31 14:40:09','System: User web interface login (IP: 192.168.1.252)'),
(3,'2026-07-31 15:00:10','System: User web interface login (IP: 192.168.1.252)'),
(4,'2026-07-31 15:12:42','System: User web interface login (IP: 192.168.1.252)'),
(5,'2026-07-31 15:55:58','System: User web interface login (IP: 192.168.1.252)'),
(6,'2026-07-31 15:58:23','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(7,'2026-07-31 15:58:32','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(8,'2026-07-31 15:59:19','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(9,'2026-07-31 15:59:33','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(10,'2026-07-31 15:59:37','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(11,'2026-07-31 16:01:16','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(12,'2026-07-31 16:01:20','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(13,'2026-07-31 16:01:30','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(14,'2026-07-31 16:02:10','System: Configuration change submitted from web interface Analog Output 1 configuration page'),
(15,'2026-07-31 16:07:14','System: Configuration change submitted from web interface Analog Output 4 configuration page'),
(16,'2026-07-31 16:07:32','System: Configuration change submitted from web interface Analog Output 4 configuration page'),
(17,'2026-07-31 16:55:46','System: Configuration change submitted from web interface MQTT Subscriber page'),
(18,'2026-07-31 16:55:50','System: User web interface login (IP: 192.168.1.252)'),
(19,'2026-07-31 16:56:04','System: Configuration change submitted from web interface MQTT Subscriber page'),
(20,'2026-07-31 17:09:28','System: Configuration change submitted from web interface MQTT Subscriber page'),
(21,'2026-07-31 17:25:51','System: User web interface login (IP: 192.168.1.252)'),
(22,'2026-07-31 17:41:59','System: Configuration change submitted from web interface MQTT Subscriber page'),
(23,'2026-07-31 17:58:51','System: OPC UA Client configuration changed from web interface'),
(24,'2026-07-31 18:03:42','System: OPC UA Client (Analog Output) configuration changed'),
(25,'2026-07-31 18:03:48','System: OPC UA Client (Analog Output) configuration changed'),
(26,'2026-07-31 18:29:42','System: User web interface login (IP: 192.168.1.252)'),
(27,'2026-07-31 18:42:29','System: User web interface login (IP: 192.168.1.252)'),
(28,'2026-07-31 19:39:07','System: User web interface login (IP: 192.168.1.252)');
/*!40000 ALTER TABLE `event_log` ENABLE KEYS */;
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
(1,0,'2026-07-31 11:39:07');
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
  `modbus_port` int(11) DEFAULT 502,
  `coil` int(11) DEFAULT NULL,
  `discret_input` int(11) DEFAULT NULL,
  `input_reg` int(11) DEFAULT NULL,
  `holding_reg` int(11) DEFAULT NULL,
  `display_format` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `modbus_conf`
--

LOCK TABLES `modbus_conf` WRITE;
/*!40000 ALTER TABLE `modbus_conf` DISABLE KEYS */;
INSERT INTO `modbus_conf` VALUES
(0,502,NULL,NULL,400,300,3);
/*!40000 ALTER TABLE `modbus_conf` ENABLE KEYS */;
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
(1,0,8883,100,0,'admin','adminpass',1);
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
  `connection` tinyint(4) DEFAULT NULL,
  `broker_type` enum('general','aws') DEFAULT 'general',
  `aws_endpoint` varchar(255) DEFAULT '',
  `aws_region` varchar(50) DEFAULT '',
  `aws_thing_name` varchar(100) DEFAULT '',
  `aws_client_cert` varchar(255) DEFAULT '',
  `aws_private_key` varchar(255) DEFAULT '',
  `aws_ca_cert` varchar(255) DEFAULT ''
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_sub_conf`
--

LOCK TABLES `mqtt_sub_conf` WRITE;
/*!40000 ALTER TABLE `mqtt_sub_conf` DISABLE KEYS */;
INSERT INTO `mqtt_sub_conf` VALUES
(1,'192.168.1.209',8883,NULL,1,'admin','123456',0,0,'input/status',0,1,'general','a1b2c3d4e5f6-ats.iot.us-east-1.amazonaws.com','us-east-1','ssssiiii','/etc/ssl/mqtt/certs/aws/client.crt','/etc/ssl/mqtt/certs/aws/client.key','/etc/ssl/mqtt/certs/aws/root-CA.crt');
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
(1,0,0,'192.168.2.205','255.255.255.0','192.168.2.1','192.168.2.15','BB:1B:2C:27:B3:4B',6,'TLS','CHAP','testing','leapleapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.205','255.255.255.0','192.168.1.1','192.168.1.15','F0:BA:7B:10:B0:18',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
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
(1,-8,'0.pool.ntp.org',123,'1.pool.ntp.org',123,'2025-07-27','16:49:00',0,NULL,NULL,NULL,NULL);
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
(1,1,'opc.tcp://192.168.1.201:4840','GatewayClient204','urn:opcua:client204','None','None','UserName','admin','admin',10000,'2026-06-11 05:01:09','2026-07-31 18:03:42');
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
) ENGINE=MyISAM AUTO_INCREMENT=13 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_variables`
--

LOCK TABLES `opcua_variables` WRITE;
/*!40000 ALTER TABLE `opcua_variables` DISABLE KEYS */;
INSERT INTO `opcua_variables` VALUES
(1,1,'ns=2;s=Channel1','Float','Relay 1 control','','','2026-06-11 05:01:09','2026-07-31 18:03:48'),
(2,2,'ns=2;s=Channel2','Double','Relay 2 control','','','2026-06-11 05:01:09','2026-07-31 17:58:51'),
(3,3,'ns=2;s=Channel3','Double','Relay 3 control','','','2026-06-11 05:01:09','2026-07-31 17:58:51'),
(4,4,'ns=2;s=Channel4','Double','Relay 4 control','','','2026-06-11 05:01:09','2026-07-31 17:58:51');
/*!40000 ALTER TABLE `opcua_variables` ENABLE KEYS */;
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
(1,0,'192.168.2.204',6402,0,0,0);
/*!40000 ALTER TABLE `pair_o` ENABLE KEYS */;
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
-- Table structure for table `record_period`
--

DROP TABLE IF EXISTS `record_period`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `record_period` (
  `value` int(11) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `record_period`
--

LOCK TABLES `record_period` WRITE;
/*!40000 ALTER TABLE `record_period` DISABLE KEYS */;
INSERT INTO `record_period` VALUES
(10);
/*!40000 ALTER TABLE `record_period` ENABLE KEYS */;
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
('public','private','49');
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
) ENGINE=MyISAM AUTO_INCREMENT=26 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv3_user`
--

LOCK TABLES `snmpv3_user` WRITE;
/*!40000 ALTER TABLE `snmpv3_user` DISABLE KEYS */;
INSERT INTO `snmpv3_user` VALUES
(25,'rlh',0,0,'',0,'',0,'49',NULL);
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
) ENGINE=MyISAM AUTO_INCREMENT=50 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `snmpv3_view`
--

LOCK TABLES `snmpv3_view` WRITE;
/*!40000 ALTER TABLE `snmpv3_view` DISABLE KEYS */;
INSERT INTO `snmpv3_view` VALUES
(49,'rlh-input',0,'.1.3.6.1.4.1.38714');
/*!40000 ALTER TABLE `snmpv3_view` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `sub_allowed_ip`
--

DROP TABLE IF EXISTS `sub_allowed_ip`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `sub_allowed_ip` (
  `ip` varchar(20) DEFAULT NULL,
  `id` int(11) NOT NULL AUTO_INCREMENT,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=7 DEFAULT CHARSET=latin1;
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
(1,0,0,0,0,1,NULL,0,0,5,'2026-07-21 05:37:05');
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
(1,0,'CH1,CH2,CH3,CH4,CH5,CH6,CH7,CH8','2026-05-19 12:44:58','2026-07-21 14:00:17',NULL);
/*!40000 ALTER TABLE `system_alarm_status` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `system_counter`
--

DROP TABLE IF EXISTS `system_counter`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `system_counter` (
  `id` int(11) NOT NULL,
  `value` int(10) unsigned DEFAULT 0,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `system_counter`
--

LOCK TABLES `system_counter` WRITE;
/*!40000 ALTER TABLE `system_counter` DISABLE KEYS */;
INSERT INTO `system_counter` VALUES
(1,1);
/*!40000 ALTER TABLE `system_counter` ENABLE KEYS */;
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
-- Table structure for table `trap_analog_output`
--

DROP TABLE IF EXISTS `trap_analog_output`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap_analog_output` (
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
-- Dumping data for table `trap_analog_output`
--

LOCK TABLES `trap_analog_output` WRITE;
/*!40000 ALTER TABLE `trap_analog_output` DISABLE KEYS */;
INSERT INTO `trap_analog_output` VALUES
(1,0,0,'1.3.6.3.4.6891.1555','192.168.1.1',2,0,'2.2.2.2','','192.168.1.17',NULL,7,NULL),
(2,0,0,'1.3.6.3.4.6891.1','192.168.1.3',2,0,'1.1.1.1.5','','192.168.1.106','',6,NULL),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,0,0,'','',2,0,'','','',NULL,NULL,NULL);
/*!40000 ALTER TABLE `trap_analog_output` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `trap_conf_analog`
--

DROP TABLE IF EXISTS `trap_conf_analog`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `trap_conf_analog` (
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
-- Dumping data for table `trap_conf_analog`
--

LOCK TABLES `trap_conf_analog` WRITE;
/*!40000 ALTER TABLE `trap_conf_analog` DISABLE KEYS */;
INSERT INTO `trap_conf_analog` VALUES
(0,0,162,'192.168.1.100','',0,'',2,1,'',0,'');
/*!40000 ALTER TABLE `trap_conf_analog` ENABLE KEYS */;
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
(0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,1,0,0,0,0,0,NULL,0,0,0,0,0,0,1,1);
/*!40000 ALTER TABLE `updated` ENABLE KEYS */;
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
(0,1,1,443,80,0,'rlh-output.com','53565675907e6549ae3681c87a0a813c');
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

-- Dump completed on 2026-07-31 12:46:35
