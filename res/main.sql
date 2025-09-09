/*
 Navicat Premium Dump SQL

 Source Server         : managment
 Source Server Type    : SQLite
 Source Server Version : 3045000 (3.45.0)
 Source Schema         : main

 Target Server Type    : SQLite
 Target Server Version : 3045000 (3.45.0)
 File Encoding         : 65001

 Date: 22/06/2025 23:47:03
*/

PRAGMA foreign_keys = false;

-- ----------------------------
-- Table structure for anomaly
-- ----------------------------
DROP TABLE IF EXISTS "anomaly";
CREATE TABLE "anomaly" (
  "anomaly_id" INTEGER PRIMARY KEY AUTOINCREMENT,
  "package_id" INTEGER NOT NULL,
  "reason" VARCHAR(64) NOT NULL,
  "handled" BOOLEAN DEFAULT 0,
  "handled_by" INTEGER,
  FOREIGN KEY ("package_id") REFERENCES "package" ("package_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  FOREIGN KEY ("handled_by") REFERENCES "user" ("user_id") ON DELETE NO ACTION ON UPDATE NO ACTION
);

-- ----------------------------
-- Records of anomaly
-- ----------------------------
INSERT INTO "anomaly" VALUES (1, 2, '损坏', 1, 1);
INSERT INTO "anomaly" VALUES (2, 4, '损坏', 0, NULL);

-- ----------------------------
-- Table structure for code_rule
-- ----------------------------
DROP TABLE IF EXISTS "code_rule";
CREATE TABLE "code_rule" (
  "rule_id" INTEGER,
  "pattern" VARCHAR(32) NOT NULL,
  "active" BOOLEAN DEFAULT 1,
  PRIMARY KEY ("rule_id")
);

-- ----------------------------
-- Records of code_rule
-- ----------------------------
INSERT INTO "code_rule" VALUES (1, 'YTO{YYYYMMDD}{NNNN}', 1);
INSERT INTO "code_rule" VALUES (2, 'SF{YYYYMMDD}{NNNN}', 0);
INSERT INTO "code_rule" VALUES (3, 'ZTO{YYYYMMDD}{NNNN}', 0);

-- ----------------------------
-- Table structure for package
-- ----------------------------
DROP TABLE IF EXISTS "package";
CREATE TABLE "package" (
  "package_id" INTEGER PRIMARY KEY AUTOINCREMENT,
  "tracking_no" VARCHAR(64) NOT NULL,
  "pickup_code" VARCHAR(32) NOT NULL,
  "weight" FLOAT,
  "category" VARCHAR(20) NOT NULL,
  "status" TINYINT DEFAULT 0,
  "receiver_id" INTEGER NOT NULL,
  "staff_id" INTEGER NOT NULL,
  "location_id" INTEGER NOT NULL,
  "created_at" DATETIME DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY ("receiver_id") REFERENCES "user" ("user_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  FOREIGN KEY ("staff_id") REFERENCES "user" ("user_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  FOREIGN KEY ("location_id") REFERENCES "shelf_location" ("location_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  UNIQUE ("tracking_no" ASC),
   (weight > 0)
);

-- ----------------------------
-- Records of package
-- ----------------------------
INSERT INTO "package" VALUES (1, 'YTO202506220001', '072865', 1.0, 'Regular', 0, 1, 1, 1, '2025-06-22T23:26:07.253');
INSERT INTO "package" VALUES (2, 'YTO202506220002', '125148', 1.0, 'Regular', 2, 1, 1, 165, '2025-06-22T23:27:12.314');
INSERT INTO "package" VALUES (3, 'ZTO202506220003', '311907', 1.0, 'Regular', 1, 1, 1, 165, '2025-06-22T23:28:31.306');
INSERT INTO "package" VALUES (4, 'SF202506220004', '357927', 1.0, 'Regular', 2, 1, 1, 165, '2025-06-22T23:28:35.555');

-- ----------------------------
-- Table structure for permission
-- ----------------------------
DROP TABLE IF EXISTS "permission";
CREATE TABLE "permission" (
  "perm_id" INTEGER,
  "perm_code" VARCHAR(32) NOT NULL,
  PRIMARY KEY ("perm_id"),
  UNIQUE ("perm_code" ASC)
);

-- ----------------------------
-- Records of permission
-- ----------------------------
INSERT INTO "permission" VALUES (1, 'manage_package_all');
INSERT INTO "permission" VALUES (2, 'manage_package_pickup');
INSERT INTO "permission" VALUES (3, 'manage_anomaly');
INSERT INTO "permission" VALUES (4, 'manage_user_all');
INSERT INTO "permission" VALUES (5, 'manage_user_limited');
INSERT INTO "permission" VALUES (6, 'view_dashboard');

-- ----------------------------
-- Table structure for role
-- ----------------------------
DROP TABLE IF EXISTS "role";
CREATE TABLE "role" (
  "role_id" INTEGER,
  "role_name" VARCHAR(20) NOT NULL,
  "description" TEXT,
  PRIMARY KEY ("role_id"),
  UNIQUE ("role_name" ASC)
);

-- ----------------------------
-- Records of role
-- ----------------------------
INSERT INTO "role" VALUES (1, '系统管理员', '拥有系统所有权限');
INSERT INTO "role" VALUES (2, '站点管理', '管理站点运营');
INSERT INTO "role" VALUES (3, '快递员', '处理包裹收发');
INSERT INTO "role" VALUES (4, '普通用户', '使用快递服务');

-- ----------------------------
-- Table structure for role_permission
-- ----------------------------
DROP TABLE IF EXISTS "role_permission";
CREATE TABLE "role_permission" (
  "role_id" INTEGER NOT NULL,
  "perm_id" INTEGER NOT NULL,
  PRIMARY KEY ("role_id", "perm_id"),
  FOREIGN KEY ("role_id") REFERENCES "role" ("role_id") ON DELETE CASCADE ON UPDATE NO ACTION,
  FOREIGN KEY ("perm_id") REFERENCES "permission" ("perm_id") ON DELETE CASCADE ON UPDATE NO ACTION
);

-- ----------------------------
-- Records of role_permission
-- ----------------------------
INSERT INTO "role_permission" VALUES (1, 1);
INSERT INTO "role_permission" VALUES (1, 3);
INSERT INTO "role_permission" VALUES (1, 4);
INSERT INTO "role_permission" VALUES (1, 6);
INSERT INTO "role_permission" VALUES (2, 1);
INSERT INTO "role_permission" VALUES (2, 3);
INSERT INTO "role_permission" VALUES (2, 5);
INSERT INTO "role_permission" VALUES (2, 6);
INSERT INTO "role_permission" VALUES (3, 1);
INSERT INTO "role_permission" VALUES (3, 3);
INSERT INTO "role_permission" VALUES (4, 2);

-- ----------------------------
-- Table structure for shelf
-- ----------------------------
DROP TABLE IF EXISTS "shelf";
CREATE TABLE "shelf" (
  "shelf_id" INTEGER PRIMARY KEY AUTOINCREMENT,
  "zone" VARCHAR(10) NOT NULL,
  "max_layer" INTEGER,
   (max_layer > 0)
);

-- ----------------------------
-- Records of shelf
-- ----------------------------
INSERT INTO "shelf" VALUES (1, 'A', 5);
INSERT INTO "shelf" VALUES (2, 'B', 5);
INSERT INTO "shelf" VALUES (3, 'C', 4);
INSERT INTO "shelf" VALUES (4, 'D', 4);
INSERT INTO "shelf" VALUES (5, 'VIRTUAL', 999999);

-- ----------------------------
-- Table structure for shelf_location
-- ----------------------------
DROP TABLE IF EXISTS "shelf_location";
CREATE TABLE "shelf_location" (
  "location_id" INTEGER PRIMARY KEY AUTOINCREMENT,
  "shelf_id" INTEGER NOT NULL,
  "layer" INTEGER,
  "number" INTEGER,
  "package_id" INTEGER,
  "is_occupied" BOOLEAN DEFAULT 0,
  FOREIGN KEY ("shelf_id") REFERENCES "shelf" ("shelf_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  FOREIGN KEY ("package_id") REFERENCES "package" ("package_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  UNIQUE ("package_id" ASC),
  UNIQUE ("shelf_id" ASC, "layer" ASC, "number" ASC),
   (layer > 0),
   (number > 0)
);

-- ----------------------------
-- Records of shelf_location
-- ----------------------------
INSERT INTO "shelf_location" VALUES (1, 1, 1, 1, 1, 1);
INSERT INTO "shelf_location" VALUES (2, 1, 1, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (3, 1, 1, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (4, 1, 1, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (5, 1, 1, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (6, 1, 1, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (7, 1, 1, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (8, 1, 1, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (9, 1, 1, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (10, 1, 1, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (11, 1, 2, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (12, 1, 2, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (13, 1, 2, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (14, 1, 2, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (15, 1, 2, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (16, 1, 2, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (17, 1, 2, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (18, 1, 2, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (19, 1, 2, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (20, 1, 2, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (21, 1, 3, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (22, 1, 3, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (23, 1, 3, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (24, 1, 3, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (25, 1, 3, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (26, 1, 3, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (27, 1, 3, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (28, 1, 3, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (29, 1, 3, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (30, 1, 3, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (31, 1, 4, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (32, 1, 4, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (33, 1, 4, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (34, 1, 4, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (35, 1, 4, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (36, 1, 4, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (37, 1, 4, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (38, 1, 4, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (39, 1, 4, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (40, 1, 4, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (41, 1, 5, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (42, 1, 5, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (43, 1, 5, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (44, 1, 5, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (45, 1, 5, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (46, 1, 5, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (47, 1, 5, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (48, 1, 5, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (49, 1, 5, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (50, 1, 5, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (51, 2, 1, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (52, 2, 1, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (53, 2, 1, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (54, 2, 1, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (55, 2, 1, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (56, 2, 1, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (57, 2, 1, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (58, 2, 1, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (59, 2, 1, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (60, 2, 1, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (61, 2, 2, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (62, 2, 2, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (63, 2, 2, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (64, 2, 2, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (65, 2, 2, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (66, 2, 2, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (67, 2, 2, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (68, 2, 2, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (69, 2, 2, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (70, 2, 2, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (71, 2, 3, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (72, 2, 3, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (73, 2, 3, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (74, 2, 3, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (75, 2, 3, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (76, 2, 3, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (77, 2, 3, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (78, 2, 3, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (79, 2, 3, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (80, 2, 3, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (81, 2, 4, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (82, 2, 4, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (83, 2, 4, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (84, 2, 4, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (85, 2, 4, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (86, 2, 4, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (87, 2, 4, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (88, 2, 4, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (89, 2, 4, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (90, 2, 4, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (91, 2, 5, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (92, 2, 5, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (93, 2, 5, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (94, 2, 5, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (95, 2, 5, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (96, 2, 5, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (97, 2, 5, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (98, 2, 5, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (99, 2, 5, 9, NULL, 0);
INSERT INTO "shelf_location" VALUES (100, 2, 5, 10, NULL, 0);
INSERT INTO "shelf_location" VALUES (101, 3, 1, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (102, 3, 1, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (103, 3, 1, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (104, 3, 1, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (105, 3, 1, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (106, 3, 1, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (107, 3, 1, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (108, 3, 1, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (109, 3, 2, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (110, 3, 2, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (111, 3, 2, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (112, 3, 2, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (113, 3, 2, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (114, 3, 2, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (115, 3, 2, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (116, 3, 2, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (117, 3, 3, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (118, 3, 3, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (119, 3, 3, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (120, 3, 3, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (121, 3, 3, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (122, 3, 3, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (123, 3, 3, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (124, 3, 3, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (125, 3, 4, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (126, 3, 4, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (127, 3, 4, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (128, 3, 4, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (129, 3, 4, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (130, 3, 4, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (131, 3, 4, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (132, 3, 4, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (133, 4, 1, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (134, 4, 1, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (135, 4, 1, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (136, 4, 1, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (137, 4, 1, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (138, 4, 1, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (139, 4, 1, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (140, 4, 1, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (141, 4, 2, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (142, 4, 2, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (143, 4, 2, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (144, 4, 2, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (145, 4, 2, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (146, 4, 2, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (147, 4, 2, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (148, 4, 2, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (149, 4, 3, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (150, 4, 3, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (151, 4, 3, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (152, 4, 3, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (153, 4, 3, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (154, 4, 3, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (155, 4, 3, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (156, 4, 3, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (157, 4, 4, 1, NULL, 0);
INSERT INTO "shelf_location" VALUES (158, 4, 4, 2, NULL, 0);
INSERT INTO "shelf_location" VALUES (159, 4, 4, 3, NULL, 0);
INSERT INTO "shelf_location" VALUES (160, 4, 4, 4, NULL, 0);
INSERT INTO "shelf_location" VALUES (161, 4, 4, 5, NULL, 0);
INSERT INTO "shelf_location" VALUES (162, 4, 4, 6, NULL, 0);
INSERT INTO "shelf_location" VALUES (163, 4, 4, 7, NULL, 0);
INSERT INTO "shelf_location" VALUES (164, 4, 4, 8, NULL, 0);
INSERT INTO "shelf_location" VALUES (165, 5, 999999, 999999, NULL, 0);

-- ----------------------------
-- Table structure for sqlite_sequence
-- ----------------------------
DROP TABLE IF EXISTS "sqlite_sequence";
CREATE TABLE "sqlite_sequence" (
  "name",
  "seq"
);

-- ----------------------------
-- Records of sqlite_sequence
-- ----------------------------
INSERT INTO "sqlite_sequence" VALUES ('shelf', 5);
INSERT INTO "sqlite_sequence" VALUES ('shelf_location', 165);
INSERT INTO "sqlite_sequence" VALUES ('user', 4);
INSERT INTO "sqlite_sequence" VALUES ('package', 4);
INSERT INTO "sqlite_sequence" VALUES ('anomaly', 2);

-- ----------------------------
-- Table structure for user
-- ----------------------------
DROP TABLE IF EXISTS "user";
CREATE TABLE "user" (
  "user_id" INTEGER PRIMARY KEY AUTOINCREMENT,
  "username" VARCHAR(32) NOT NULL,
  "password_hash" VARCHAR(64) NOT NULL,
  "phone" VARCHAR(20) NOT NULL,
  "role_id" INTEGER NOT NULL,
  "created_at" DATETIME DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY ("role_id") REFERENCES "role" ("role_id") ON DELETE NO ACTION ON UPDATE NO ACTION,
  UNIQUE ("username" ASC)
);

-- ----------------------------
-- Records of user
-- ----------------------------
INSERT INTO "user" VALUES (1, 'admin', 'OY5ip4gOorSugNCEWl/8lA==$y3Lp0HHhFl6Xx3ACw9aNeEkLGYp5DELvN1GrqNTB9w1IEya+HTcPqXNfxZGDwes9HHayy36h0TtuTw2c7yCoZg==', '13800000000', 1, '2025-06-22 15:24:23');
INSERT INTO "user" VALUES (3, '222', '2eNkBgJV512ha+gL0iVbzQ==$PASwqx/fHdodckwYn1+IztdcyIvWFRJK43YcfKXxj4Q+cA8EqpA7Oiu72qA6fI5gX1XzQ+kazXQNmmopBE972A==', '13113131313', 3, '2025-06-22 15:30:35');
INSERT INTO "user" VALUES (4, '444', 'WF45COcSYPZbBLbddOwQqg==$r9lfFbcJPniUxQ4Le6NeIU8rauSnnl+g1ge1DjiJ9HuT8lrRQOIkAZKkFF03rld5Z8NR095UgaYjIqRBVxug6Q==', '13131313131', 2, '2025-06-22 15:30:50');

-- ----------------------------
-- Auto increment value for anomaly
-- ----------------------------
UPDATE "sqlite_sequence" SET seq = 2 WHERE name = 'anomaly';

-- ----------------------------
-- Auto increment value for package
-- ----------------------------
UPDATE "sqlite_sequence" SET seq = 4 WHERE name = 'package';

-- ----------------------------
-- Indexes structure for table package
-- ----------------------------
CREATE UNIQUE INDEX "idx_package_tracking_no"
ON "package" (
  "tracking_no" ASC
);

-- ----------------------------
-- Auto increment value for shelf
-- ----------------------------
UPDATE "sqlite_sequence" SET seq = 5 WHERE name = 'shelf';

-- ----------------------------
-- Auto increment value for shelf_location
-- ----------------------------
UPDATE "sqlite_sequence" SET seq = 165 WHERE name = 'shelf_location';

-- ----------------------------
-- Auto increment value for user
-- ----------------------------
UPDATE "sqlite_sequence" SET seq = 4 WHERE name = 'user';

-- ----------------------------
-- Indexes structure for table user
-- ----------------------------
CREATE INDEX "idx_user_phone"
ON "user" (
  "phone" ASC
);
CREATE UNIQUE INDEX "idx_user_username"
ON "user" (
  "username" ASC
);

PRAGMA foreign_keys = true;
