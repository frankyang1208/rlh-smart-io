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
  `map_input` smallint(6) DEFAULT NULL,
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
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=5 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output`
--

LOCK TABLES `analog_output` WRITE;
/*!40000 ALTER TABLE `analog_output` DISABLE KEYS */;
INSERT INTO `analog_output` VALUES
(1,'AO1','Analog Output 1',0,1,1.5,0,0,0,1,0,0,0,1,1,5,'08:00:00','18:00:00',0,0,32767,6527,32767,0,0,0),
(2,'AO2','Analog Output 2',0,2,1,0,0,0,1,0,0,0,2,0.5,4.5,'06:00:00','22:00:00',0,0,0,100,900,0,0,0),
(3,'AO3','Analog Output 3',0,3,3.3,0,0,0,1,0,0,0,3,2,6,'00:00:00','23:59:59',0,0,0,50,1050,0,0,0),
(4,'AO4','Analog Output 4',0,4,0,0,0,0,1,0,0,0,0,NULL,NULL,NULL,NULL,0,0,16383,NULL,NULL,0,0,0);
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
) ENGINE=MyISAM AUTO_INCREMENT=57 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch1`
--

LOCK TABLES `analog_output_ch1` WRITE;
/*!40000 ALTER TABLE `analog_output_ch1` DISABLE KEYS */;
INSERT INTO `analog_output_ch1` VALUES
(52,0,'2025-08-25 09:59:06'),
(53,0,'2025-08-25 10:20:40'),
(54,0,'2025-11-03 14:50:59'),
(55,0,'2025-11-05 10:54:50'),
(56,0,'2026-01-20 02:23:38');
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
) ENGINE=MyISAM AUTO_INCREMENT=57 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch2`
--

LOCK TABLES `analog_output_ch2` WRITE;
/*!40000 ALTER TABLE `analog_output_ch2` DISABLE KEYS */;
INSERT INTO `analog_output_ch2` VALUES
(52,0,'2025-08-25 09:59:06'),
(53,0,'2025-08-25 10:20:40'),
(54,0,'2025-11-03 14:50:59'),
(55,0,'2025-11-05 10:54:51'),
(56,0,'2026-01-20 02:23:38');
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
) ENGINE=MyISAM AUTO_INCREMENT=57 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch3`
--

LOCK TABLES `analog_output_ch3` WRITE;
/*!40000 ALTER TABLE `analog_output_ch3` DISABLE KEYS */;
INSERT INTO `analog_output_ch3` VALUES
(52,0,'2025-08-25 09:59:06'),
(53,0,'2025-08-25 10:20:40'),
(54,0,'2025-11-03 14:50:59'),
(55,0,'2025-11-05 10:54:51'),
(56,0,'2026-01-20 02:23:38');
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
) ENGINE=MyISAM AUTO_INCREMENT=57 DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `analog_output_ch4`
--

LOCK TABLES `analog_output_ch4` WRITE;
/*!40000 ALTER TABLE `analog_output_ch4` DISABLE KEYS */;
INSERT INTO `analog_output_ch4` VALUES
(52,0,'2025-08-25 09:59:06'),
(53,0,'2025-08-25 10:20:40'),
(54,0,'2025-11-03 14:50:59'),
(55,0,'2025-11-05 10:54:51'),
(56,0,'2026-01-20 02:23:38');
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
(1,1,0.041,1),
(2,1,0,1),
(3,1,1.797,1),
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
  `broker2` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `certificate`
--

LOCK TABLES `certificate` WRITE;
/*!40000 ALTER TABLE `certificate` DISABLE KEYS */;
INSERT INTO `certificate` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
/*!40000 ALTER TABLE `certificate` ENABLE KEYS */;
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
(1,'2026-01-19 18:27:05','System: The event log was cleared');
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
(1,0,'2026-01-20 02:26:02');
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
(0,NULL,1883,NULL,0,NULL,NULL,0,0,'analog/value',0,1);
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
(1,0,0,'192.168.2.205','255.255.255.0','192.168.2.1','192.168.2.15','F0:DA:7C:7D:9A:29',4,'TLS','CHAP','testing','leapleapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.205','255.255.255.0','192.168.1.1','192.168.1.15','F0:DA:7C:FD:E8:DE',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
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
(1,0,0,'1.3.6.3.4.6891.1','192.168.1.1',2,0,'1.1.1.1','','192.168.1.17',NULL,7,NULL),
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
  `mqtt_sub` tinyint(4) DEFAULT NULL,
  `mqtt_pub` tinyint(4) DEFAULT NULL,
  `period` tinyint(4) DEFAULT 0
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `updated`
--

LOCK TABLES `updated` WRITE;
/*!40000 ALTER TABLE `updated` DISABLE KEYS */;
INSERT INTO `updated` VALUES
(0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0);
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

-- Dump completed on 2026-01-19 10:28:34
