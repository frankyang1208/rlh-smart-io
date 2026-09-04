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
(1,'Input 1','',1,0,0,4,10,'00:00:00','23:59:00',0,0,27,0,0.01648),
(2,'Input 2','Sensor 2 description',1,0,0,0,0,'00:00:00','23:59:59',0,0,0,0,0),
(3,'Input 3','Sensor 3 description',1,0,0,0,0,'00:00:00','23:59:59',0,0,9,0,0.005493),
(4,'Input 4','Sensor 4 description',1,0,0,0,0,'00:00:00','23:59:59',0,0,0,0,0);
/*!40000 ALTER TABLE `analog_input` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_input_ch1`
--

DROP TABLE IF EXISTS `analog_input_ch1`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input_ch1` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=69 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input_ch1`
--

LOCK TABLES `analog_input_ch1` WRITE;
/*!40000 ALTER TABLE `analog_input_ch1` DISABLE KEYS */;
INSERT INTO `analog_input_ch1` VALUES
(20,0.041,'2025-08-18 14:12:43'),
(21,0.041,'2025-08-22 14:35:42'),
(22,0.041,'2025-11-04 08:35:04'),
(23,0.041,'2025-08-11 10:43:47'),
(24,0.041,'2025-11-05 10:43:12'),
(26,0.041,'2026-01-27 06:25:24'),
(46,0.001,'2025-08-11 13:19:57'),
(47,0.003,'2025-08-11 13:31:57'),
(49,0.016,'2026-09-03 08:18:10'),
(54,0.014,'2026-09-03 08:33:43'),
(68,0.014,'2026-09-03 13:45:56'),
(33,0.001,'2025-08-11 10:43:55'),
(34,0,'2025-08-11 10:55:55'),
(35,0.003,'2025-08-11 11:07:55'),
(36,0,'2025-08-11 11:19:55'),
(37,0.003,'2025-08-11 11:31:55'),
(38,0.006,'2025-08-11 11:43:56'),
(39,0.002,'2025-08-11 11:55:56'),
(40,8.01,'2025-08-11 12:07:56'),
(41,8.01,'2025-08-11 12:19:56'),
(42,0.002,'2025-08-11 12:31:56'),
(43,0.001,'2025-08-11 12:43:56'),
(44,0.003,'2025-08-11 12:55:56'),
(45,0.002,'2025-08-11 13:07:56');
/*!40000 ALTER TABLE `analog_input_ch1` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_input_ch2`
--

DROP TABLE IF EXISTS `analog_input_ch2`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input_ch2` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=69 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input_ch2`
--

LOCK TABLES `analog_input_ch2` WRITE;
/*!40000 ALTER TABLE `analog_input_ch2` DISABLE KEYS */;
INSERT INTO `analog_input_ch2` VALUES
(20,0,'2025-08-18 14:12:43'),
(21,0,'2025-08-22 14:35:42'),
(22,0,'2025-11-04 08:35:04'),
(23,0,'2025-08-11 10:43:47'),
(24,0,'2025-11-05 10:43:12'),
(26,0,'2026-01-27 06:25:24'),
(46,0,'2025-08-11 13:19:57'),
(47,0,'2025-08-11 13:31:57'),
(49,0,'2026-09-03 08:18:10'),
(54,0,'2026-09-03 08:33:43'),
(68,0,'2026-09-03 13:45:57'),
(33,0,'2025-08-11 10:43:55'),
(34,0,'2025-08-11 10:55:55'),
(35,0,'2025-08-11 11:07:55'),
(36,0,'2025-08-11 11:19:55'),
(37,0,'2025-08-11 11:31:55'),
(38,0,'2025-08-11 11:43:56'),
(39,0,'2025-08-11 11:55:56'),
(40,0,'2025-08-11 12:07:56'),
(41,0,'2025-08-11 12:19:56'),
(42,0,'2025-08-11 12:31:56'),
(43,0,'2025-08-11 12:43:56'),
(44,0,'2025-08-11 12:55:56'),
(45,0,'2025-08-11 13:07:56');
/*!40000 ALTER TABLE `analog_input_ch2` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_input_ch3`
--

DROP TABLE IF EXISTS `analog_input_ch3`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input_ch3` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=70 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input_ch3`
--

LOCK TABLES `analog_input_ch3` WRITE;
/*!40000 ALTER TABLE `analog_input_ch3` DISABLE KEYS */;
INSERT INTO `analog_input_ch3` VALUES
(21,0.012,'2025-08-18 14:12:43'),
(22,0.012,'2025-08-22 14:35:42'),
(23,0.012,'2025-11-04 08:35:04'),
(24,0.012,'2025-08-11 10:43:47'),
(25,0.012,'2025-11-05 10:43:12'),
(27,0.012,'2026-01-27 06:25:24'),
(47,0.006,'2025-08-11 13:19:57'),
(48,0.005,'2025-08-11 13:31:57'),
(50,0.006,'2026-09-03 08:18:10'),
(55,0.005,'2026-09-03 08:33:43'),
(69,0.005,'2026-09-03 13:45:57'),
(34,0.004,'2025-08-11 10:43:55'),
(35,0.005,'2025-08-11 10:55:55'),
(36,0.006,'2025-08-11 11:07:55'),
(37,0.003,'2025-08-11 11:19:55'),
(38,0.004,'2025-08-11 11:31:56'),
(39,0.006,'2025-08-11 11:43:56'),
(40,0.004,'2025-08-11 11:55:56'),
(41,0.006,'2025-08-11 12:07:56'),
(42,0.005,'2025-08-11 12:19:56'),
(43,0.004,'2025-08-11 12:31:56'),
(44,0.005,'2025-08-11 12:43:56'),
(45,0.005,'2025-08-11 12:55:56'),
(46,0.003,'2025-08-11 13:07:56');
/*!40000 ALTER TABLE `analog_input_ch3` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_input_ch4`
--

DROP TABLE IF EXISTS `analog_input_ch4`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input_ch4` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `voltage_value` float NOT NULL,
  `record_time` datetime NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=68 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input_ch4`
--

LOCK TABLES `analog_input_ch4` WRITE;
/*!40000 ALTER TABLE `analog_input_ch4` DISABLE KEYS */;
INSERT INTO `analog_input_ch4` VALUES
(19,0.044,'2025-08-18 14:12:43'),
(20,0.044,'2025-08-22 14:35:42'),
(21,0.044,'2025-11-04 08:35:04'),
(22,0.044,'2025-08-11 10:43:47'),
(23,0.044,'2025-11-05 10:43:13'),
(25,0.044,'2026-01-27 06:25:24'),
(45,0,'2025-08-11 13:19:57'),
(46,0,'2025-08-11 13:31:57'),
(48,0,'2026-09-03 08:18:10'),
(53,0,'2026-09-03 08:33:43'),
(67,0,'2026-09-03 13:45:57'),
(32,0,'2025-08-11 10:43:55'),
(33,0,'2025-08-11 10:55:55'),
(34,0,'2025-08-11 11:07:55'),
(35,0,'2025-08-11 11:19:55'),
(36,0,'2025-08-11 11:31:56'),
(37,0,'2025-08-11 11:43:56'),
(38,0,'2025-08-11 11:55:56'),
(39,0,'2025-08-11 12:07:56'),
(40,0,'2025-08-11 12:19:56'),
(41,0,'2025-08-11 12:31:56'),
(42,0,'2025-08-11 12:43:56'),
(43,0,'2025-08-11 12:55:56'),
(44,0,'2025-08-11 13:07:56');
/*!40000 ALTER TABLE `analog_input_ch4` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `analog_input_trap`
--

DROP TABLE IF EXISTS `analog_input_trap`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `analog_input_trap` (
  `id` int(11) NOT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `value` float DEFAULT NULL,
  `type` tinyint(4) DEFAULT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_input_trap`
--

LOCK TABLES `analog_input_trap` WRITE;
/*!40000 ALTER TABLE `analog_input_trap` DISABLE KEYS */;
INSERT INTO `analog_input_trap` VALUES
(1,1,0.041,1),
(2,1,0,1),
(3,1,1.797,1),
(4,0,0,0),
(5,0,0,0),
(6,0,0,0),
(7,0,0,0),
(8,0,0,0);
/*!40000 ALTER TABLE `analog_input_trap` ENABLE KEYS */;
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
(1,0,0,0,0,0,'2025-08-11 17:32:04');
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
(1,0,42,'device/relay/1/state','int','RELIABLE','TRANSIENT_LOCAL',100,'Publisher123','Subscriber1','1237',1,'RTPS_UDP',0);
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
(1,0);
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
('smartanaloginput');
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
(1,'2026-09-03 17:57:03','System: The event log was cleared');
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
(1,0,'2026-09-03 13:48:12');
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
(0,NULL,1883,'publisher',0,'myuser','ykhmail',0,0,'analog/values',0,0,'general','a1b2c3d4e5f6-ats.iot.us-east-1.amazonaws.com','us-east-1','ssssiiii','/etc/ssl/mqtt/certs/aws/client.crt','/etc/ssl/mqtt/certs/aws/client.key','/etc/ssl/mqtt/certs/aws/root-CA.crt',NULL,NULL,NULL,NULL,NULL,'/etc/ssl/mqtt/certs/azure/client.crt','/etc/ssl/mqtt/certs/azure/client.key','/etc/ssl/mqtt/certs/azure/root-CA.crt');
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
) ENGINE=MyISAM AUTO_INCREMENT=2 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `mqtt_publisher_status`
--

LOCK TABLES `mqtt_publisher_status` WRITE;
/*!40000 ALTER TABLE `mqtt_publisher_status` DISABLE KEYS */;
INSERT INTO `mqtt_publisher_status` VALUES
(1,'192.168.1.203',42,'input/status',136,255,'online','2026-05-12 09:35:47','2026-05-12 08:33:28',3038,'10001000','11111111',0);
/*!40000 ALTER TABLE `mqtt_publisher_status` ENABLE KEYS */;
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
(1,0,0,'192.168.2.204','255.255.255.0','192.168.2.1','192.168.2.15','46:85:DA:38:73:3D',6,'TLS','CHAP','testing','leapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.204','255.255.255.0','192.168.1.1','192.168.1.15','0E:53:B8:A9:6F:18',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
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
(1,-5,'0.pool.ntp.org',NULL,'1.pool.ntp.org',NULL,'2025-08-11','10:32:00',1,'2025-12-24','03:40:00','2025-04-10','02:37:00');
/*!40000 ALTER TABLE `ntp` ENABLE KEYS */;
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
INSERT INTO `opcua_client_connections` VALUES
(1,'GatewayClient123','offline','2026-06-30 00:59:34','2025-08-11 09:32:04');
/*!40000 ALTER TABLE `opcua_client_connections` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `opcua_config`
--

DROP TABLE IF EXISTS `opcua_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_config` (
  `id` int(11) NOT NULL DEFAULT 1,
  `enabled` tinyint(4) DEFAULT 0,
  `client_endpoint` varchar(255) DEFAULT 'opc.tcp://192.168.1.100:4840',
  `client_appname` varchar(255) DEFAULT 'GatewayClient',
  `client_security` varchar(50) DEFAULT 'None',
  `client_security_mode` varchar(50) DEFAULT 'None',
  `client_auth_type` varchar(50) DEFAULT 'Anonymous',
  `client_username` varchar(100) DEFAULT '',
  `client_password` varchar(100) DEFAULT '',
  `client_timeout` int(11) DEFAULT 10000,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp(),
  `updated_at` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_config`
--

LOCK TABLES `opcua_config` WRITE;
/*!40000 ALTER TABLE `opcua_config` DISABLE KEYS */;
INSERT INTO `opcua_config` VALUES
(1,0,'opc.tcp://192.168.1.201:4840','GatewayClient','None','None','Anonymous','','',10000,'2026-06-13 03:16:01','2026-06-13 03:16:01');
/*!40000 ALTER TABLE `opcua_config` ENABLE KEYS */;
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
) ENGINE=MyISAM AUTO_INCREMENT=127 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_channel_history`
--

LOCK TABLES `opcua_server_channel_history` WRITE;
/*!40000 ALTER TABLE `opcua_server_channel_history` DISABLE KEYS */;
INSERT INTO `opcua_server_channel_history` VALUES
(1,1,0,1,'system','2026-06-29 23:53:41'),
(2,2,0,1,'system','2026-06-29 23:53:41'),
(3,1,1,0,'system','2026-06-29 23:53:49'),
(4,1,0,1,'system','2026-06-29 23:53:49'),
(5,1,1,0,'system','2026-06-29 23:53:51'),
(6,1,0,1,'system','2026-06-29 23:53:51'),
(7,1,1,0,'system','2026-06-29 23:53:53'),
(8,1,0,1,'system','2026-06-29 23:53:54'),
(9,1,1,0,'system','2026-06-29 23:58:22'),
(10,1,0,1,'system','2026-06-29 23:58:22'),
(11,1,1,0,'system','2026-06-30 00:00:48'),
(12,1,0,1,'system','2026-06-30 00:00:49'),
(13,1,1,0,'system','2026-06-30 00:00:50'),
(14,1,0,1,'system','2026-06-30 00:00:51'),
(15,1,1,0,'system','2026-06-30 00:00:53'),
(16,1,0,1,'system','2026-06-30 00:00:53'),
(17,2,1,0,'system','2026-06-30 00:00:55'),
(18,2,0,1,'system','2026-06-30 00:00:56'),
(19,2,1,0,'system','2026-06-30 00:00:57'),
(20,2,0,1,'system','2026-06-30 00:00:57'),
(21,2,1,0,'system','2026-06-30 00:00:58'),
(22,2,0,1,'system','2026-06-30 00:00:58'),
(23,2,1,0,'system','2026-06-30 00:01:06'),
(24,2,0,1,'system','2026-06-30 00:01:11'),
(25,2,1,0,'system','2026-06-30 00:01:11'),
(26,2,0,1,'system','2026-06-30 00:01:11'),
(27,1,1,0,'system','2026-06-30 00:01:14'),
(28,1,0,1,'system','2026-06-30 00:01:15'),
(29,1,1,0,'system','2026-06-30 00:02:04'),
(30,1,0,1,'system','2026-06-30 00:02:05'),
(31,2,1,0,'system','2026-06-30 00:02:29'),
(32,2,0,1,'system','2026-06-30 00:02:29'),
(33,2,1,0,'system','2026-06-30 00:02:30'),
(34,2,0,1,'system','2026-06-30 00:02:31'),
(35,1,1,0,'system','2026-06-30 00:03:51'),
(36,1,0,1,'system','2026-06-30 00:03:52'),
(37,1,1,0,'system','2026-06-30 00:03:54'),
(38,1,0,1,'system','2026-06-30 00:03:54'),
(39,1,1,0,'system','2026-06-30 01:17:45'),
(40,1,0,1,'system','2026-06-30 01:17:46'),
(41,1,1,0,'system','2026-06-30 02:22:50'),
(42,1,0,1,'system','2026-06-30 02:22:50'),
(43,1,1,0,'system','2026-06-30 02:22:50'),
(44,1,0,1,'system','2026-06-30 02:22:50'),
(45,1,1,0,'system','2026-06-30 02:22:51'),
(46,1,0,1,'system','2026-07-15 05:18:40'),
(47,1,1,0,'system','2026-07-16 04:55:34'),
(48,1,0,1,'system','2026-07-17 04:50:52'),
(49,1,1,0,'system','2026-07-17 04:50:54'),
(50,1,0,1,'system','2026-07-17 04:50:55'),
(51,1,1,0,'system','2026-07-17 04:57:27'),
(52,1,0,1,'system','2026-07-17 06:02:21'),
(53,1,1,0,'system','2026-07-17 06:02:25'),
(54,1,0,1,'system','2026-07-17 06:02:25'),
(55,1,1,0,'system','2026-07-17 06:02:27'),
(56,2,1,0,'system','2026-07-17 06:02:28'),
(57,2,0,1,'system','2026-07-17 06:02:29'),
(58,2,1,0,'system','2026-07-17 06:02:30'),
(59,2,0,1,'system','2026-07-17 06:02:30'),
(60,2,1,0,'system','2026-07-17 06:02:31'),
(61,2,0,1,'system','2026-07-17 06:02:31'),
(62,2,1,0,'system','2026-07-17 06:02:31'),
(63,2,0,1,'system','2026-07-17 06:02:31'),
(64,2,1,0,'system','2026-07-17 06:02:31'),
(65,2,0,1,'system','2026-07-17 06:02:32'),
(66,2,1,0,'system','2026-07-17 06:02:32'),
(67,2,0,1,'system','2026-07-17 06:02:32'),
(68,2,1,0,'system','2026-07-17 06:02:32'),
(69,1,0,1,'system','2026-07-17 06:42:52'),
(70,2,0,1,'system','2026-07-17 06:42:54'),
(71,2,1,0,'system','2026-07-17 06:42:55'),
(72,2,0,1,'system','2026-07-17 06:42:55'),
(73,2,1,0,'system','2026-07-17 06:42:57'),
(74,2,0,1,'system','2026-07-17 06:42:57'),
(75,2,1,0,'system','2026-07-18 01:03:06'),
(76,2,0,1,'system','2026-07-18 01:03:06'),
(77,2,1,0,'system','2026-07-18 01:03:08'),
(78,2,0,1,'system','2026-07-18 01:03:08'),
(79,2,1,0,'system','2026-07-18 01:03:08'),
(80,2,0,1,'system','2026-07-18 01:03:09'),
(81,2,1,0,'system','2026-07-18 01:03:09'),
(82,2,0,1,'system','2026-07-18 01:03:09'),
(83,2,1,0,'system','2026-07-18 01:03:09'),
(84,2,0,1,'system','2026-07-18 01:03:10'),
(85,2,1,0,'system','2026-07-18 01:03:10'),
(86,2,0,1,'system','2026-07-18 01:03:10'),
(87,2,1,0,'system','2026-07-18 01:03:11'),
(88,2,0,1,'system','2026-07-18 01:03:11'),
(89,2,1,0,'system','2026-07-18 01:03:11'),
(90,2,0,1,'system','2026-07-18 01:03:11'),
(91,2,1,0,'system','2026-07-18 01:03:11'),
(92,2,0,1,'system','2026-07-18 01:03:12'),
(93,2,1,0,'system','2026-07-18 01:03:13'),
(94,2,0,1,'system','2026-07-18 01:04:02'),
(95,1,1,0,'system','2026-07-18 01:41:49'),
(96,1,0,1,'system','2026-07-18 01:41:49'),
(97,1,1,0,'system','2026-07-18 01:41:50'),
(98,1,0,1,'system','2026-07-18 01:41:51'),
(99,2,1,0,'system','2026-07-18 01:41:52'),
(100,2,0,1,'system','2026-07-18 01:41:52'),
(101,1,1,0,'system','2026-07-18 03:11:34'),
(102,1,0,1,'system','2026-07-18 03:11:35'),
(103,2,1,0,'system','2026-07-18 03:11:37'),
(104,2,0,1,'system','2026-07-18 03:11:38'),
(105,2,1,0,'system','2026-07-18 04:33:02'),
(106,2,0,1,'system','2026-07-18 04:33:03'),
(107,2,1,0,'system','2026-07-18 05:26:19'),
(108,2,0,1,'system','2026-07-18 05:26:20'),
(109,2,1,0,'system','2026-07-18 05:26:22'),
(110,2,0,1,'system','2026-07-18 05:26:22'),
(111,2,1,0,'system','2026-07-18 05:26:24'),
(112,2,0,1,'system','2026-07-18 05:26:24'),
(113,2,1,0,'system','2026-07-18 05:26:27'),
(114,2,0,1,'system','2026-07-18 05:26:27'),
(115,2,1,0,'system','2026-07-18 05:26:41'),
(116,2,0,1,'system','2026-07-18 05:26:43'),
(117,2,1,0,'system','2026-07-18 05:26:44'),
(118,2,0,1,'system','2026-07-18 05:27:58'),
(119,2,1,0,'system','2026-07-18 06:03:55'),
(120,2,0,1,'system','2026-07-18 06:03:56'),
(121,3,0,1,'system','2026-07-18 06:05:47'),
(122,3,1,0,'system','2026-07-18 06:05:49'),
(123,2,1,0,'system','2026-07-18 06:05:50'),
(124,2,0,1,'system','2026-07-18 06:05:51'),
(125,2,1,0,'system','2026-07-18 06:05:53'),
(126,2,0,1,'system','2026-07-18 06:05:54');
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
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_channels`
--

LOCK TABLES `opcua_server_channels` WRITE;
/*!40000 ALTER TABLE `opcua_server_channels` DISABLE KEYS */;
INSERT INTO `opcua_server_channels` VALUES
(1,1,'Channel 1','ns=2;s=Channel1','Float',0,1,'Digital Input Channel 1','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(2,2,'Channel 2','ns=2;s=Channel2','Float',0,1,'Digital Input Channel 2','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(3,3,'Channel 3','ns=2;s=Channel3','Float',0,0,'Digital Input Channel 3','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(4,4,'Channel 4','ns=2;s=Channel4','Float',0,0,'Digital Input Channel 4','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(5,5,'Channel 5','ns=2;s=Channel5','Boolean',0,0,'','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(6,6,'Channel 6','ns=2;s=Channel6','Boolean',0,0,'','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(7,7,'Channel 7','ns=2;s=Channel7','Boolean',0,0,'','2026-06-13 03:16:01','2025-08-11 19:11:33'),
(8,8,'Channel 8','ns=2;s=Channel8','Boolean',0,0,'','2026-06-13 03:16:01','2025-08-11 19:11:33');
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
        INSERT INTO opcua_server_channel_history (channel_number, previous_state, new_state, changed_by)
        VALUES (NEW.channel_number, OLD.current_state, NEW.current_state, 'system');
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
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_server_config`
--

LOCK TABLES `opcua_server_config` WRITE;
/*!40000 ALTER TABLE `opcua_server_config` DISABLE KEYS */;
INSERT INTO `opcua_server_config` VALUES
(1,0,'opc.tcp://0.0.0.0:4840','OPC UA Server','urn:opcua:server','None','None','Anonymous','','',10000,1000,'2026-06-13 03:16:01','2026-09-03 17:56:27');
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
-- Table structure for table `opcua_variables`
--

DROP TABLE IF EXISTS `opcua_variables`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `opcua_variables` (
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
) ENGINE=MyISAM AUTO_INCREMENT=9 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `opcua_variables`
--

LOCK TABLES `opcua_variables` WRITE;
/*!40000 ALTER TABLE `opcua_variables` DISABLE KEYS */;
INSERT INTO `opcua_variables` VALUES
(1,1,'ns=2;s=Relay1','Boolean','true','false','Relay 1 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(2,2,'ns=2;s=Relay2','Boolean','true','false','Relay 2 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(3,3,'ns=2;s=Relay3','Boolean','true','false','Relay 3 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(4,4,'ns=2;s=Relay4','Boolean','true','false','Relay 4 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(5,5,'ns=2;s=Relay5','Boolean','true','false','Relay 5 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(6,6,'ns=2;s=Relay6','Boolean','true','false','Relay 6 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(7,7,'ns=2;s=Relay7','Boolean','true','false','Relay 7 control','2026-06-13 03:16:01','2026-06-13 03:16:01'),
(8,8,'ns=2;s=Relay8','Boolean','true','false','Relay 8 control','2026-06-13 03:16:01','2026-06-13 03:16:01');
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
(0,0,'192.168.2.205',6402,0,0,0);
/*!40000 ALTER TABLE `pair_i` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `pub_allowed_ip`
--

DROP TABLE IF EXISTS `pub_allowed_ip`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `pub_allowed_ip` (
  `ip` varchar(20) DEFAULT NULL,
  `id` int(11) NOT NULL AUTO_INCREMENT,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=6 DEFAULT CHARSET=latin1;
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
(12);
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
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `server_listen_ips`
--

LOCK TABLES `server_listen_ips` WRITE;
/*!40000 ALTER TABLE `server_listen_ips` DISABLE KEYS */;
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
(1,0,0,0,0,1,NULL,0,0,5,'2026-07-18 01:09:26');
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
(1,0,'',NULL,'2026-09-03 13:57:03',NULL);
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
) ENGINE=MyISAM AUTO_INCREMENT=10 DEFAULT CHARSET=latin1;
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
(1,1,162,'192.168.1.100','',0,'',2,1,'',0,'');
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
(1,1,0,'','',2,0,'','','',NULL,7,NULL),
(2,1,0,'','',2,0,'','','','',6,NULL),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,1,0,'','',2,0,'','','',NULL,NULL,NULL),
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
(1,1,0,'','',2,0,'','','','55',5,1),
(2,1,0,'','',2,0,'','','','12345',NULL,4),
(3,0,0,'','',2,0,'','','',NULL,NULL,NULL),
(4,1,0,'','',2,0,'','','',NULL,NULL,NULL),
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
  `opcua` tinyint(4) NOT NULL DEFAULT 0
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `updated`
--

LOCK TABLES `updated` WRITE;
/*!40000 ALTER TABLE `updated` DISABLE KEYS */;
INSERT INTO `updated` VALUES
(0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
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
(1,1,1,443,80,0,'rlh-analoginput.com','257be71d9e01afbaf2a659b0bf8c3225');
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

-- Dump completed on 2026-09-03 13:57:07
