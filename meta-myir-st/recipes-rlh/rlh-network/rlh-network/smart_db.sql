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
  `http` tinyint(1) NOT NULL,
  `input` tinyint(1) NOT NULL,
  `dnp` tinyint(1) NOT NULL,
  `radius` tinyint(1) NOT NULL,
  `http1` tinyint(1) NOT NULL,
  `input1` tinyint(1) NOT NULL,
  `dnp1` tinyint(1) NOT NULL,
  `radius1` tinyint(1) NOT NULL,
  `wpa` tinyint(4) DEFAULT NULL,
  `wpa1` tinyint(4) DEFAULT NULL,
  `http2` tinyint(4) DEFAULT NULL,
  `input2` tinyint(4) DEFAULT NULL,
  `dnp2` tinyint(4) DEFAULT NULL,
  `radius2` tinyint(4) DEFAULT NULL,
  `wpa2` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `certificate`
--

LOCK TABLES `certificate` WRITE;
/*!40000 ALTER TABLE `certificate` DISABLE KEYS */;
INSERT INTO `certificate` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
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
('smart_input');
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
  `crypto` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `dnp`
--

LOCK TABLES `dnp` WRITE;
/*!40000 ALTER TABLE `dnp` DISABLE KEYS */;
INSERT INTO `dnp` VALUES
(0,60000,3,4,5000,3,1,1,1,2,0);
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
) ENGINE=MyISAM AUTO_INCREMENT=128 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `event_log`
--

LOCK TABLES `event_log` WRITE;
/*!40000 ALTER TABLE `event_log` DISABLE KEYS */;
INSERT INTO `event_log` VALUES
(1,'2024-12-09 18:56:52','System: The event log was cleared'),
(2,'2024-12-09 18:57:36','System: User web interface login (IP: 192.168.1.120)'),
(3,'2024-12-09 18:57:48','System: User web interface login (IP: 192.168.1.120)'),
(4,'2024-12-09 18:58:31','System: User web interface login (IP: 192.168.1.120)'),
(5,'2024-12-09 19:10:46','System: User web interface login (IP: 192.168.1.120)'),
(6,'2024-12-09 19:11:26','System: User web interface login (IP: 192.168.1.120)'),
(7,'2024-12-09 19:14:13','System: User web interface login (IP: 192.168.1.120)'),
(8,'2024-12-09 22:09:44','System: User web interface login (IP: 192.168.1.120)'),
(9,'2024-12-09 22:31:11','System: User web interface login (IP: 192.168.1.120)'),
(10,'2024-12-09 22:42:33','System: User web interface login (IP: 192.168.1.120)'),
(11,'2024-12-09 22:52:29','System: User web interface login (IP: 192.168.1.120)'),
(12,'2024-12-09 23:13:50','System: User web interface login (IP: 192.168.1.120)'),
(13,'2024-12-10 16:42:12','System: User web interface login (IP: 192.168.1.120)'),
(14,'2024-12-10 16:54:36','System: User web interface login (IP: 192.168.1.120)'),
(15,'2024-12-10 17:08:51','System: User web interface login (IP: 192.168.1.120)'),
(16,'2024-12-11 20:20:54','Input_2 status changed to On'),
(17,'2024-12-11 20:20:54','Input_4 status changed to On'),
(18,'2024-12-11 20:20:54','Input_6 status changed to On'),
(19,'2024-12-11 20:20:54','Input_7 status changed to On'),
(20,'2024-12-11 20:29:44','System: User web interface login (IP: 192.168.1.120)'),
(21,'2024-12-11 20:30:11','System: Configuration change submitted from web interface Modbus TCP page'),
(22,'2024-12-11 20:54:12','Input_2 status changed to On'),
(23,'2024-12-11 20:54:12','Input_4 status changed to On'),
(24,'2024-12-11 20:54:12','Input_6 status changed to On'),
(25,'2024-12-11 20:54:12','Input_7 status changed to On'),
(26,'2024-12-11 20:54:56','System: User web interface login (IP: 192.168.1.120)'),
(27,'2024-12-11 21:48:27','System: User web interface login (IP: 192.168.1.120)'),
(28,'2024-12-11 22:37:51','System: User web interface login (IP: 192.168.1.120)'),
(29,'2024-12-11 22:44:49','System: User web interface login (IP: 192.168.1.120)'),
(30,'2024-12-12 17:18:38','System: User web interface login (IP: 192.168.1.120)'),
(31,'2024-12-12 17:28:29','System: User web interface login (IP: 192.168.1.120)'),
(32,'2024-12-12 17:45:12','System: User web interface login (IP: 192.168.1.120)'),
(33,'2024-12-12 18:29:28','System: User web interface login (IP: 192.168.1.120)'),
(34,'2024-12-12 18:48:36','System: User web interface login (IP: 192.168.1.120)'),
(35,'2024-12-12 18:59:27','System: User web interface login (IP: 192.168.1.120)'),
(36,'2024-12-12 20:06:47','System: User web interface login (IP: 192.168.1.120)'),
(37,'2024-12-13 22:28:23','System: User web interface login (IP: 192.168.1.120)'),
(38,'2024-12-16 16:58:46','System: User web interface login (IP: 192.168.1.120)'),
(39,'2024-12-16 19:21:48','System: User web interface login (IP: 192.168.1.120)'),
(40,'2024-12-16 19:58:34','System: User web interface login (IP: 192.168.1.120)'),
(41,'2024-12-16 20:20:43','System: User web interface login (IP: 192.168.1.120)'),
(42,'2024-12-16 21:20:40','System: User web interface login (IP: 192.168.1.120)'),
(43,'2024-12-16 21:57:11','System: User web interface login (IP: 192.168.1.120)'),
(44,'2024-12-16 21:57:22','System: Configuration change submitted from web interface SNMP page'),
(45,'2024-12-16 21:57:26','System: Configuration change submitted from web interface SNMP page'),
(46,'2024-12-17 17:51:11','Input_2 status changed to On'),
(47,'2024-12-17 17:51:11','Input_4 status changed to On'),
(48,'2024-12-17 17:51:11','Input_6 status changed to On'),
(49,'2024-12-17 17:51:11','Input_7 status changed to On'),
(50,'2024-12-17 18:37:39','System: User web interface login (IP: 192.168.1.120)'),
(51,'2024-12-17 18:51:11','System: User web interface login (IP: 192.168.1.120)'),
(52,'2024-12-17 18:59:21','System: User web interface login (IP: 192.168.1.120)'),
(53,'2024-12-18 16:51:46','Input_2 status changed to On'),
(54,'2024-12-18 16:51:46','Input_4 status changed to On'),
(55,'2024-12-18 16:51:46','Input_6 status changed to On'),
(56,'2024-12-18 16:51:46','Input_7 status changed to On'),
(57,'2024-12-19 21:34:56','Input_2 status changed to On'),
(58,'2024-12-19 21:34:56','Input_4 status changed to On'),
(59,'2024-12-19 21:34:56','Input_6 status changed to On'),
(60,'2024-12-19 21:34:56','Input_7 status changed to On'),
(61,'2024-12-19 21:54:44','System: User web interface login (IP: 192.168.1.120)'),
(62,'2024-12-19 21:56:07','System: Configuration change submitted from web interface SNMP Traps page'),
(63,'2024-12-19 21:56:14','System: Configuration change submitted from web interface SNMP Traps page'),
(64,'2024-12-20 17:22:11','System: User web interface login (IP: 192.168.1.120)'),
(65,'2024-12-20 17:28:15','System: User web interface login (IP: 192.168.1.120)'),
(66,'2024-12-20 17:36:15','System: User web interface login (IP: 192.168.1.120)'),
(67,'2024-12-20 20:29:39','Input_2 status changed to On'),
(68,'2024-12-20 20:29:39','Input_4 status changed to On'),
(69,'2024-12-20 20:29:39','Input_6 status changed to On'),
(70,'2024-12-20 20:29:39','Input_7 status changed to On'),
(71,'2024-12-20 20:33:24','Input_2 status changed to On'),
(72,'2024-12-20 20:33:24','Input_4 status changed to On'),
(73,'2024-12-20 20:33:24','Input_6 status changed to On'),
(74,'2024-12-20 20:33:24','Input_7 status changed to On'),
(75,'2024-12-20 20:36:07','System: User web interface login (IP: 192.168.1.120)'),
(76,'2024-12-20 20:59:03','System: User web interface login (IP: 192.168.1.120)'),
(77,'2024-12-20 21:06:39','System: User web interface login (IP: 192.168.1.120)'),
(78,'2024-12-20 21:11:06','System: Configuration change submitted from web interface SNMP Traps page'),
(79,'2024-12-20 21:11:34','System: Configuration change submitted from web interface SNMP Traps page'),
(80,'2024-12-20 21:12:47','System: User web interface login (IP: 192.168.1.120)'),
(81,'2024-12-20 21:12:54','System: Configuration change submitted from web interface SNMP Traps page'),
(82,'2024-12-20 21:13:00','System: Configuration change submitted from web interface SNMP Traps page'),
(83,'2024-12-20 21:16:08','System: Configuration change submitted from web interface SNMP Traps page'),
(84,'2024-12-20 21:16:21','System: Configuration change submitted from web interface SNMP Traps page'),
(85,'2024-12-20 21:21:52','System: Configuration change submitted from web interface SNMP Traps page'),
(86,'2024-12-20 21:21:56','System: User web interface login (IP: 192.168.1.120)'),
(87,'2024-12-20 21:22:07','System: Configuration change submitted from web interface SNMP Traps page'),
(88,'2024-12-20 21:26:19','System: Configuration change submitted from web interface SNMP Traps page'),
(89,'2024-12-20 21:26:48','System: Configuration change submitted from web interface SNMP Traps page'),
(90,'2024-12-20 21:28:09','System: User web interface login (IP: 192.168.1.120)'),
(91,'2024-12-20 21:29:52','System: Configuration change submitted from web interface SNMP Traps page'),
(92,'2024-12-20 21:31:00','System: Configuration change submitted from web interface SNMP Traps page'),
(93,'2025-01-02 15:46:53','Input_2 status changed to On'),
(94,'2025-01-02 15:46:53','Input_4 status changed to On'),
(95,'2025-01-02 15:46:53','Input_6 status changed to On'),
(96,'2025-01-02 15:46:53','Input_7 status changed to On'),
(97,'2025-01-02 16:18:56','Input_2 status changed to On'),
(98,'2025-01-02 16:18:56','Input_4 status changed to On'),
(99,'2025-01-02 16:18:56','Input_6 status changed to On'),
(100,'2025-01-02 16:18:57','Input_7 status changed to On'),
(101,'2025-01-02 17:00:48','Input_2 status changed to On'),
(102,'2025-01-02 17:00:48','Input_4 status changed to On'),
(103,'2025-01-02 17:00:48','Input_6 status changed to On'),
(104,'2025-01-02 17:00:48','Input_7 status changed to On'),
(105,'2025-01-03 16:34:53','System: User web interface login (IP: 192.168.1.120)'),
(106,'2025-01-03 16:35:08','System: User web interface login (IP: 192.168.1.120)'),
(107,'2025-01-03 17:00:22','System: User web interface login (IP: 192.168.1.120)'),
(108,'2025-01-03 18:30:35','System: User web interface login (IP: 192.168.1.120)'),
(109,'2025-01-03 18:37:23','System: User web interface login (IP: 192.168.1.120)'),
(110,'2025-01-03 18:44:54','System: User web interface login (IP: 192.168.1.120)'),
(111,'2025-01-03 18:45:05','System: Configuration change submitted from web interface SNMP page'),
(112,'2025-01-03 18:45:17','System: Configuration change submitted from web interface SNMP page'),
(113,'2025-01-03 18:46:07','System: Configuration change submitted from web interface SNMP page'),
(114,'2025-01-03 18:46:11','System: User web interface login (IP: 192.168.1.120)'),
(115,'2025-01-03 18:46:24','System: User web interface login (IP: 192.168.1.120)'),
(116,'2025-01-03 21:23:16','System: User web interface login (IP: 192.168.1.120)'),
(117,'2025-01-03 21:23:25','System: Configuration change submitted from web interface SNMP page'),
(118,'2025-01-03 21:45:44','System: User web interface login (IP: 192.168.1.120)'),
(119,'2025-01-03 21:53:59','System: User web interface login (IP: 192.168.1.120)'),
(120,'2025-01-03 21:54:31','System: Configuration change submitted from web interface SNMP Traps page'),
(121,'2025-01-03 21:55:30','System: Configuration change submitted from web interface SNMP Traps page'),
(122,'2025-01-03 22:02:51','System: User web interface login (IP: 192.168.1.120)'),
(123,'2025-01-03 23:09:27','Input_2 status changed to On'),
(124,'2025-01-03 23:09:27','Input_4 status changed to On'),
(125,'2025-01-03 23:09:27','Input_6 status changed to On'),
(126,'2025-01-03 23:09:27','Input_7 status changed to On'),
(127,'2025-01-03 23:12:39','System: User web interface login (IP: 192.168.1.120)');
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
(1,0,'2025-01-04 07:12:39');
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
(1000,1,2000,1,3000,1,4000,1,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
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
(1,0,0,'192.168.1.202','255.255.255.0','192.168.1.1','192.168.1.15','B6:B3:A0:5E:AB:D4',5,'TLS','CHAP','testing','leapleapleap123','frankpeap','Inactived','clientpassword'),
(2,0,0,'192.168.1.203','255.255.255.0','192.168.1.1','192.168.1.15','1E:DE:ED:54:55:7B',5,'TTLS','MSCHAPV2','testuser','1234567890',NULL,'Inactived',NULL);
/*!40000 ALTER TABLE `network` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `ntp`
--

DROP TABLE IF EXISTS `ntp`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `ntp` (
  `sync` tinyint(4) NOT NULL DEFAULT 1,
  `zone` tinyint(4) DEFAULT NULL,
  `primary_ntpserver` varchar(100) DEFAULT NULL,
  `pri_port` int(11) DEFAULT NULL,
  `secondary_ntpserver` varchar(100) DEFAULT NULL,
  `sec_port` int(11) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `ntp`
--

LOCK TABLES `ntp` WRITE;
/*!40000 ALTER TABLE `ntp` DISABLE KEYS */;
INSERT INTO `ntp` VALUES
(1,-8,'pool.ntp.org',123,'pool.ntp.org',NULL);
/*!40000 ALTER TABLE `ntp` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `output`
--

DROP TABLE IF EXISTS `output`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `output` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `email` tinyint(4) DEFAULT NULL,
  `trap` tinyint(4) DEFAULT NULL,
  `control` tinyint(4) DEFAULT NULL,
  `name` varchar(80) DEFAULT NULL,
  `note` varchar(300) DEFAULT NULL,
  `retain` tinyint(4) DEFAULT NULL,
  `status` tinyint(4) DEFAULT NULL,
  `t` timestamp NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(),
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=16 DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `output`
--

LOCK TABLES `output` WRITE;
/*!40000 ALTER TABLE `output` DISABLE KEYS */;
INSERT INTO `output` VALUES
(0,0,1,2,'relay_1','this is the relay 1',0,1,'2020-12-22 20:49:29'),
(1,0,1,2,'','',0,1,'2020-12-22 20:49:29'),
(2,0,1,2,'','',0,0,'1970-01-01 00:00:16'),
(3,0,1,2,'','',0,1,'2020-12-22 22:03:44'),
(4,0,1,2,'','This is the fifth relay',0,1,'2020-12-22 20:49:03'),
(5,0,1,2,'','',0,1,'2020-12-22 20:49:03'),
(6,0,1,2,'','',0,0,'2020-12-22 22:46:13'),
(7,0,1,2,'','',0,0,'2020-10-19 22:21:55');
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
(0,0,'192.168.1.203',6402,0,0,0);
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
(0,'192.168.1.251',6402,0,0,0);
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
  `retain` tinyint(4) DEFAULT NULL,
  `connection` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `pair_o`
--

LOCK TABLES `pair_o` WRITE;
/*!40000 ALTER TABLE `pair_o` DISABLE KEYS */;
INSERT INTO `pair_o` VALUES
(1,0,'192.168.1.251',6402,0,0,0,1);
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
) ENGINE=MyISAM AUTO_INCREMENT=10 DEFAULT CHARSET=latin1;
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
(0,0,'',NULL,'',NULL,'','','',0,0,'',0,'','',162,'8000000201098401');
/*!40000 ALTER TABLE `trap` ENABLE KEYS */;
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
  `set_file` tinyint(4) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `updated`
--

LOCK TABLES `updated` WRITE;
/*!40000 ALTER TABLE `updated` DISABLE KEYS */;
INSERT INTO `updated` VALUES
(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,NULL,0);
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
  `webserver_name` varchar(100) DEFAULT NULL
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `web`
--

LOCK TABLES `web` WRITE;
/*!40000 ALTER TABLE `web` DISABLE KEYS */;
INSERT INTO `web` VALUES
(1,1,1,443,80,0,'rlh-input123.com');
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

-- Dump completed on 2025-01-03 15:20:35
