/*
SQLyog Ultimate v12.09 (64 bit)
MySQL - 8.0.27 : Database - sim_trade
*********************************************************************
*/

/*!40101 SET NAMES utf8 */;

/*!40101 SET SQL_MODE=''*/;

/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;
CREATE DATABASE /*!32312 IF NOT EXISTS*/`sim_trade` /*!40100 DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci */ /*!80016 DEFAULT ENCRYPTION='N' */;

USE `sim_trade`;

/*Table structure for table `t_account_fund_info` */

DROP TABLE IF EXISTS `t_account_fund_info`;

CREATE TABLE `t_account_fund_info` (
  `account_id` varchar(20) NOT NULL COMMENT '账号ID',
  `static_fund` float DEFAULT NULL COMMENT '静态权益',
  `variable_fund` float DEFAULT NULL COMMENT '动态权益',
  `available_funds` float DEFAULT NULL COMMENT '可用资金',
  `margin_occupancy` float DEFAULT NULL COMMENT '保证金占用',
  `frozen_margin_occupancy` float DEFAULT NULL,
  `position_profit` float DEFAULT NULL COMMENT '持仓盈亏',
  `variable_profit` float DEFAULT NULL COMMENT '浮动盈亏',
  `close_profit` float DEFAULT NULL COMMENT '平仓盈亏',
  `commission` float DEFAULT NULL COMMENT '当日手续费',
  PRIMARY KEY (`account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_account_settle_info` */

DROP TABLE IF EXISTS `t_account_settle_info`;

CREATE TABLE `t_account_settle_info` (
  `account_id` varchar(20) NOT NULL,
  `trade_date` varchar(10) NOT NULL,
  `code` varchar(15) NOT NULL,
  `trade_id` varchar(20) NOT NULL,
  `settle_profit` double DEFAULT NULL,
  `settle_status` int DEFAULT '1',
  PRIMARY KEY (`account_id`,`trade_date`,`trade_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_code` */

DROP TABLE IF EXISTS `t_code`;

CREATE TABLE `t_code` (
  `code` varchar(20) DEFAULT NULL,
  `code_class` int DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_code_info` */

DROP TABLE IF EXISTS `t_code_info`;

CREATE TABLE `t_code_info` (
  `code` varchar(20) NOT NULL,
  `exchange_id` varchar(10) DEFAULT NULL,
  `margin_ratio_money` double DEFAULT NULL,
  `volume_multiple` int DEFAULT NULL,
  `price_tick` double DEFAULT NULL,
  `open_ration_by_money` double DEFAULT NULL,
  `open_ration_by_volume` double DEFAULT NULL,
  `close_ration_by_money` double DEFAULT NULL,
  `close_ration_by_volume` double DEFAULT NULL,
  `close_today_ration_by_money` double DEFAULT NULL,
  `close_today_ration_by_volume` double DEFAULT NULL,
  `begin_day` varchar(10) DEFAULT NULL,
  `end_day` varchar(10) DEFAULT NULL,
  PRIMARY KEY (`code`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_order` */

DROP TABLE IF EXISTS `t_order`;

CREATE TABLE `t_order` (
  `order_id` varchar(20) NOT NULL,
  `account_id` varchar(20) DEFAULT NULL,
  `code` varchar(20) DEFAULT NULL,
  `trade_date` varchar(15) DEFAULT NULL,
  `order_price` float DEFAULT NULL,
  `trade_price` float DEFAULT NULL,
  `order_status` int DEFAULT NULL,
  `offset_flag` varchar(15) DEFAULT NULL,
  `direction` varchar(10) DEFAULT NULL,
  `volume` int DEFAULT NULL,
  `order_time` varchar(10) DEFAULT NULL,
  `trade_time` varchar(10) DEFAULT NULL,
  PRIMARY KEY (`order_id`),
  KEY `index_ordrt_account_query` (`account_id`,`trade_date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_position` */

DROP TABLE IF EXISTS `t_position`;

CREATE TABLE `t_position` (
  `account_id` varchar(20) NOT NULL,
  `code` varchar(15) NOT NULL,
  `direction` varchar(10) NOT NULL,
  `volume` int DEFAULT NULL,
  `freeze_volume` int DEFAULT NULL,
  `margin_occupancy` double DEFAULT NULL,
  `avg_price` float DEFAULT NULL,
  PRIMARY KEY (`account_id`,`code`,`direction`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_position_detail` */

DROP TABLE IF EXISTS `t_position_detail`;

CREATE TABLE `t_position_detail` (
  `account_id` varchar(20) DEFAULT NULL,
  `trade_id` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  `trade_date` varchar(10) DEFAULT NULL,
  `time` varchar(10) DEFAULT NULL,
  `code` varchar(15) DEFAULT NULL,
  `direction` varchar(10) DEFAULT NULL,
  `volume` int DEFAULT NULL,
  `position_price` float DEFAULT NULL,
  `close_volume` float DEFAULT NULL,
  `close_profit` float DEFAULT NULL,
  `status` int DEFAULT NULL,
  `last_settle_day` varchar(10) DEFAULT NULL,
  PRIMARY KEY (`trade_id`),
  KEY `index_for_account_query` (`account_id`,`code`,`status`),
  FULLTEXT KEY `index_for_trade` (`account_id`,`code`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_settle_price` */

DROP TABLE IF EXISTS `t_settle_price`;

CREATE TABLE `t_settle_price` (
  `trade_date` varchar(15) NOT NULL,
  `code` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  `settle_price` double DEFAULT NULL,
  `open_price` double DEFAULT NULL,
  `close_price` double DEFAULT NULL,
  `lowest_price` double DEFAULT NULL,
  `highest_price` double DEFAULT NULL,
  `volume` double DEFAULT NULL,
  `open_interest` double DEFAULT NULL,
  `turnover` double DEFAULT NULL,
  PRIMARY KEY (`trade_date`,`code`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*Table structure for table `t_trade` */

DROP TABLE IF EXISTS `t_trade`;

CREATE TABLE `t_trade` (
  `account_id` varchar(20) DEFAULT NULL,
  `trade_id` varchar(20) NOT NULL,
  `order_id` varchar(20) DEFAULT NULL,
  `code` varchar(15) DEFAULT NULL,
  `trade_date` varchar(15) DEFAULT NULL,
  `trade_time` varchar(10) DEFAULT NULL,
  `direction` varchar(10) DEFAULT NULL,
  `offset_flag` varchar(15) DEFAULT NULL,
  `Price` float DEFAULT NULL,
  `volume` int DEFAULT NULL,
  `commission` float DEFAULT NULL,
  `close_profit` float DEFAULT NULL,
  `close_all_profit` float DEFAULT NULL,
  PRIMARY KEY (`trade_id`),
  KEY `index_trade_account_query` (`account_id`,`trade_date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
