#include "delivery_test.h"
#include "userdao.h"
#include "packagedao.h"
#include "shelfdao.h"
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QSqlError>
#include <QJsonObject>
#include <QJsonDocument>
#include <QTest>
#include <QtTest/QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDateTime>
#include <QHash>
#include <QDebug>
#include <QFile>
#include <QThread>
#include <QDir>

void DeliveryTest::initTestCase()
{
    // 初始化测试数据库
    setupTestDatabase();
    
    // 初始化连接池
    QString dbPath = QString::fromUtf8(qgetenv("TEST_DB_PATH"));
    if (dbPath.isEmpty()) {
        QFAIL(QStringLiteral("测试数据库路径未设置").toUtf8().constData());
    }
    
    // 确保数据库文件存在
    QFile dbFile(dbPath);
    if (!dbFile.exists()) {
        QFAIL(QStringLiteral("测试数据库文件不存在: %1").arg(dbPath).toUtf8().constData());
    }
    
    // 初始化连接池
    DBConnector::initializePool(5, dbPath);
    
    // 验证数据库表是否创建成功
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        QFAIL(QStringLiteral("无法连接到测试数据库").toUtf8().constData());
    }

    QSqlQuery query(db);
    query.exec("SELECT name FROM sqlite_master WHERE type='table'");
    qDebug() << "已创建的表:";
    QStringList tables;
    while (query.next()) {
        QString tableName = query.value(0).toString();
        tables << tableName;
        qDebug() << " -" << tableName;
    }
    
    // 验证必要的表是否存在
    QStringList requiredTables = {"user", "package", "shelf_location", "role"};
    for (const QString &table : requiredTables) {
        if (!tables.contains(table)) {
            DBConnector::rollbackTransaction(db);
            QFAIL(QStringLiteral("必要的表 '%1' 不存在").arg(table).toUtf8().constData());
        }
    }
    
    DBConnector::commitTransaction(db);
    
    // 初始化测试数据
    initializeTestData();
}

void DeliveryTest::initializeTestData()
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        QFAIL("无法连接到测试数据库");
    }

    QSqlQuery query(db);
    
    // 检查是否已经存在测试数据
    query.exec("SELECT COUNT(*) FROM user");
    if (query.next() && query.value(0).toInt() > 0) {
        qDebug() << "测试数据已存在，跳过初始化";
        DBConnector::commitTransaction(db);
        return;
    }
    
    // 创建测试用户
    QStringList users = {
        "INSERT INTO user (username, password_hash, phone, role_id) VALUES ('testuser', 'pwd123', '13800138000', 4)",
        "INSERT INTO user (username, password_hash, phone, role_id) VALUES ('adminuser', 'pwd123', '13800138001', 1)",
        "INSERT INTO user (username, password_hash, phone, role_id) VALUES ('courieruser', 'pwd123', '13800138002', 3)",
        "INSERT INTO user (username, password_hash, phone, role_id) VALUES ('customeruser', 'pwd123', '13800138003', 4)"
    };

    for (const QString &sql : users) {
        if (!query.exec(sql)) {
            qWarning() << "创建测试用户失败:" << query.lastError().text();
        }
    }

    // 检查是否已经存在货架数据
    query.exec("SELECT COUNT(*) FROM shelf");
    if (query.next() && query.value(0).toInt() > 0) {
        qDebug() << "货架数据已存在，跳过初始化";
        DBConnector::commitTransaction(db);
        return;
    }

    // 创建货架
    QStringList shelves = {
        "INSERT INTO shelf (zone, max_layer) VALUES ('A', 3)",
        "INSERT INTO shelf (zone, max_layer) VALUES ('B', 3)",
        "INSERT INTO shelf (zone, max_layer) VALUES ('C', 4)"
    };

    for (const QString &sql : shelves) {
        if (!query.exec(sql)) {
            qWarning() << "创建货架失败:" << query.lastError().text();
        }
    }

    // 创建货架位置
    int currentShelfId = 1;
    QHash<QString, QPair<int, int>> zoneConfig = {
        {"A", {3, 5}},  // 3层，每层5个位置
        {"B", {3, 5}},  // 3层，每层5个位置
        {"C", {4, 6}}   // 4层，每层6个位置
    };

    for (auto it = zoneConfig.constBegin(); it != zoneConfig.constEnd(); ++it) {
        const int maxLayer = it.value().first;
        const int maxNumber = it.value().second;
        
        for (int layer = 1; layer <= maxLayer; layer++) {
            for (int number = 1; number <= maxNumber; number++) {
                query.prepare("INSERT INTO shelf_location (shelf_id, layer, number, is_occupied) VALUES (?, ?, ?, 0)");
                query.addBindValue(currentShelfId);
                query.addBindValue(layer);
                query.addBindValue(number);
                
                if (!query.exec()) {
                    qWarning() << "创建货架位置失败:" << query.lastError().text();
                }
            }
        }
        currentShelfId++;
    }

    DBConnector::commitTransaction(db);
}

void DeliveryTest::setUp()
{
    // 强制清理所有待处理的连接
    cleanupConnections();
    
    // 清理测试数据，但保留表结构
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        qWarning() << "无法连接到数据库进行清理";
        return;
    }

    QSqlQuery query(db);
    // 按照外键依赖关系的顺序清理表数据
    QStringList clearTables = {
        "UPDATE shelf_location SET package_id = NULL, is_occupied = 0", // 清理货架关联
        "DELETE FROM package",       // 删除包裹（依赖user和shelf_location）
        "DELETE FROM user WHERE user_id > 4" // 最后删除用户（保留初始测试用户）
    };

    for (const QString &sql : clearTables) {
        if (!query.exec(sql)) {
            qWarning() << "清理表失败:" << sql << query.lastError().text();
        }
    }

    DBConnector::commitTransaction(db);
    
    // 等待一小段时间确保数据库操作完成
    QThread::msleep(100);
}

void DeliveryTest::cleanupConnections()
{
    // 强制清理所有数据库连接，避免事务冲突
    QThread::msleep(50);
}

void DeliveryTest::cleanupTestCase()
{
    QString dbPath = QString::fromUtf8(qgetenv("TEST_DB_PATH"));
    if (dbPath.isEmpty()) {
        return;
    }
    
    // 确保所有连接都已关闭
    {
        QSqlDatabase db = QSqlDatabase::database("TEST_DB", false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase("TEST_DB");
    
    // 等待一小段时间确保文件句柄被释放
    QThread::msleep(100);
    
    // 删除测试数据库文件
    QFile dbFile(dbPath);
    if (dbFile.exists()) {
        // 尝试多次删除文件，因为有时Windows可能会延迟释放文件句柄
        for (int i = 0; i < 3; i++) {
            if (dbFile.remove()) {
                qDebug() << "成功删除测试数据库文件:" << dbPath;
                break;
            }
            if (i < 2) {
                QThread::msleep(100);
            } else {
                qWarning() << "无法删除测试数据库文件:" << dbPath;
            }
        }
    }
    
    // 清除环境变量
    qunsetenv("TEST_DB_PATH");
}

void DeliveryTest::setupTestDatabase()
{
    // 创建临时测试数据库
     QString dbPath = QDir::temp().filePath("delivery_test.db");
    //QString dbPath = "E:/qtclass/Delivery_management/lib/delivery.db";
    qDebug() << "创建测试数据库:" << dbPath;

    // 如果文件已存在，先删除
    QFile::remove(dbPath);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "TEST_DB");
    db.setDatabaseName(dbPath);
    
    if (!db.open()) {
        QFAIL("无法创建测试数据库");
    }

    // 启用外键约束
    QSqlQuery query(db);
    if (!query.exec("PRAGMA foreign_keys = ON")) {
        qWarning() << "启用外键约束失败:" << query.lastError().text();
    }

    // 创建测试表
    QStringList tables = {
        // 创建角色表
        "CREATE TABLE role ("
        "    role_id     INTEGER PRIMARY KEY,"
        "    role_name   VARCHAR(20) UNIQUE NOT NULL,"
        "    description TEXT"
        ")",

        // 创建用户表
        "CREATE TABLE user ("
        "    user_id       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    username      VARCHAR(32) UNIQUE NOT NULL,"
        "    password_hash VARCHAR(64) NOT NULL,"
        "    phone         VARCHAR(20) NOT NULL,"
        "    role_id       INTEGER NOT NULL,"
        "    created_at    DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "    FOREIGN KEY (role_id) REFERENCES role(role_id)"
        ")",

        // 创建用户索引
        "CREATE UNIQUE INDEX idx_user_username ON user(username)",
        "CREATE INDEX idx_user_phone ON user(phone)",

        // 创建货架表
        "CREATE TABLE shelf ("
        "    shelf_id     INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    zone         VARCHAR(10) NOT NULL,"
        "    max_layer    INTEGER CHECK (max_layer > 0)"
        ")",

        // 创建包裹表
        "CREATE TABLE package ("
        "    package_id   INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    tracking_no  VARCHAR(64) UNIQUE NOT NULL,"
        "    pickup_code  VARCHAR(32) NOT NULL,"
        "    weight       FLOAT CHECK (weight > 0),"
        "    category     VARCHAR(20) NOT NULL,"
        "    status       TINYINT DEFAULT 0,"
        "    receiver_id  INTEGER NOT NULL,"
        "    staff_id     INTEGER NOT NULL,"
        "    location_id  INTEGER NOT NULL,"
        "    created_at   DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "    FOREIGN KEY (receiver_id) REFERENCES user(user_id),"
        "    FOREIGN KEY (staff_id) REFERENCES user(user_id)"
        ")",

        // 创建包裹索引
        "CREATE UNIQUE INDEX idx_package_tracking_no ON package(tracking_no)",

        // 创建货架位置表
        "CREATE TABLE shelf_location ("
        "    location_id  INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    shelf_id     INTEGER NOT NULL,"
        "    layer        INTEGER CHECK (layer > 0),"
        "    number       INTEGER CHECK (number > 0),"
        "    package_id   INTEGER UNIQUE,"
        "    is_occupied  BOOLEAN DEFAULT 0,"
        "    FOREIGN KEY (shelf_id) REFERENCES shelf(shelf_id),"
        "    FOREIGN KEY (package_id) REFERENCES package(package_id),"
        "    UNIQUE (shelf_id, layer, number)"
        ")"
    };

    for (const QString &sql : tables) {
        QSqlQuery query(db);
        if (!query.exec(sql)) {
            qDebug() << "SQL错误:" << query.lastError().text();
            qDebug() << "执行的SQL:" << sql;
            QFAIL(QString("创建测试表失败: %1").arg(query.lastError().text()).toUtf8().constData());
        }
        qDebug() << "成功执行SQL:" << sql.left(50) << "...";
    }

    // 添加基本角色数据
    QStringList roles = {
        "INSERT INTO role (role_id, role_name, description) VALUES (1, 'Admin', '系统管理员')",
        "INSERT INTO role (role_id, role_name, description) VALUES (2, 'Manager', '站点管理')",
        "INSERT INTO role (role_id, role_name, description) VALUES (3, 'Courier', '快递员')",
        "INSERT INTO role (role_id, role_name, description) VALUES (4, 'Customer', '普通用户')"
    };

    for (const QString &sql : roles) {
        QSqlQuery query(db);
        if (!query.exec(sql)) {
            qDebug() << "SQL错误:" << query.lastError().text();
            qDebug() << "执行的SQL:" << sql;
            QFAIL(QString("创建角色失败: %1").arg(query.lastError().text()).toUtf8().constData());
        }
        qDebug() << "成功执行SQL:" << sql;
    }

    // 添加测试货架
    QStringList shelves = {
        "INSERT INTO shelf (zone, max_layer) VALUES ('A', 3)",
        "INSERT INTO shelf (zone, max_layer) VALUES ('B', 3)",
        "INSERT INTO shelf (zone, max_layer) VALUES ('C', 4)"
    };

    for (const QString &sql : shelves) {
        QSqlQuery query(db);
        if (!query.exec(sql)) {
            qDebug() << "SQL错误:" << query.lastError().text();
            qDebug() << "执行的SQL:" << sql;
            QFAIL(QString("创建货架失败: %1").arg(query.lastError().text()).toUtf8().constData());
        }
    }
    
    // 添加货架位置
    int currentShelfId = 1;
    QHash<QString, QPair<int, int>> zoneConfig = {
        {"A", {3, 5}},  // 3层，每层5个位置
        {"B", {3, 5}},  // 3层，每层5个位置
        {"C", {4, 6}}   // 4层，每层6个位置
    };

    for (auto it = zoneConfig.constBegin(); it != zoneConfig.constEnd(); ++it) {
        const int maxLayer = it.value().first;
        const int maxNumber = it.value().second;
        
        for (int layer = 1; layer <= maxLayer; layer++) {
            for (int number = 1; number <= maxNumber; number++) {
                QSqlQuery query(db);
                query.prepare("INSERT INTO shelf_location (shelf_id, layer, number, is_occupied) VALUES (?, ?, ?, 0)");
                query.addBindValue(currentShelfId);
                query.addBindValue(layer);
                query.addBindValue(number);
                
                if (!query.exec()) {
                    qDebug() << "SQL错误:" << query.lastError().text();
                    qDebug() << "参数:" << currentShelfId << layer << number;
                    QFAIL(QString("创建货架位置失败: %1").arg(query.lastError().text()).toUtf8().constData());
                }
            }
        }
        currentShelfId++;
    }

    db.close();
    
    // 保存数据库路径到环境变量
    qputenv("TEST_DB_PATH", dbPath.toUtf8());
    qDebug() << "测试数据库创建成功:" << dbPath;
}

void DeliveryTest::cleanupTestData()
{
    QSqlDatabase::removeDatabase("TEST_DB");
}

void DeliveryTest::testUserCreation()
{
    setUp(); // 清理数据

    // 测试创建用户 - 使用时间戳确保用户名唯一
    QString uniqueUsername = QString("testuser_%1").arg(QDateTime::currentMSecsSinceEpoch());
    User user;
    user.setUsername(uniqueUsername);
    user.setPasswordHash("password123");
    user.setPhone("13800138000");
    user.setRole(User::Customer);

    int userId = UserDao::createUser(user);
    QVERIFY(userId > 0);

    // 验证用户是否创建成功
    auto foundUser = UserDao::findByUserName(uniqueUsername);
    QVERIFY(foundUser.has_value());
    QCOMPARE(foundUser->username(), uniqueUsername);
    QCOMPARE(foundUser->phone(), QString("13800138000"));
    QCOMPARE(foundUser->role(), User::Customer);
}

void DeliveryTest::testUserPasswordValidation()
{
    setUp(); // 清理数据

    User user;
    user.setUsername("pwdtestuser");
    user.setPasswordHash("testpwd123");
    user.setPhone("13900139000");
    
    int userId = UserDao::createUser(user);
    QVERIFY(userId > 0);

    // 测试密码验证
    QVERIFY(user.validdatePassword("testpwd123"));
    QVERIFY(!user.validdatePassword("wrongpassword"));
}

void DeliveryTest::testUserRoleManagement()
{
    User admin;
    admin.setUsername("admin");
    admin.setPasswordHash("admin123");
    admin.setRole(User::Admin);
    
    QVERIFY(admin.canManageCustomer());
    QVERIFY(admin.canManageManager());
    QVERIFY(admin.canManagePackage());

    User customer;
    customer.setUsername("customer");
    customer.setPasswordHash("customer123");
    customer.setRole(User::Customer);
    
    QVERIFY(!customer.canManageCustomer());
    QVERIFY(!customer.canManageManager());
    QVERIFY(!customer.canManagePackage());
}

void DeliveryTest::testPackageCreation()
{
    setUp(); // 清理数据

    // 首先创建一个测试用户作为收件人
    User receiver;
    receiver.setUsername("receiver");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    // 创建一个测试用户作为工作人员
    User staff;
    staff.setUsername("staff");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 先获取一个可用的货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    // 创建包裹
    Package package;
    package.setTrackingNo("TEST123456");
    package.setType("Regular");
    package.setWeight(1.5);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(receiverId);
    package.setSender(staffId);
    package.setPickupCode("123456"); // 添加取件码
    
    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    package.setLocationId(locationId.value());

    QString trackingNo = PackageDao::createPackage(package);
    QVERIFY(!trackingNo.isEmpty());
    
    auto foundPackage = PackageDao::findByTrackingNo(trackingNo);
    QVERIFY(foundPackage.has_value());
    QCOMPARE(foundPackage->trackingNo(), QString("TEST123456"));
    QCOMPARE(foundPackage->type(), QString("Regular"));
    QCOMPARE(foundPackage->status(), Package::ReadyForPick);
}

void DeliveryTest::testPackageStatusUpdate()
{
    setUp(); // 清理数据

    // 首先创建一个测试用户作为收件人
    User receiver;
    receiver.setUsername("receiver2");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138001");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    // 创建一个测试用户作为工作人员
    User staff;
    staff.setUsername("staff2");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139001");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 先获取一个可用的货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    Package package;
    package.setTrackingNo("TEST789012");
    package.setType("Regular");
    package.setWeight(1.5);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(receiverId);
    package.setSender(staffId);
    package.setPickupCode("789012");
    
    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    package.setLocationId(locationId.value());
    
    QString trackingNo = PackageDao::createPackage(package);
    QVERIFY(!trackingNo.isEmpty());
    
    // 测试状态更新
    QVERIFY(PackageDao::updateStatus(trackingNo, Package::Collected));
    
    auto updatedPackage = PackageDao::findByTrackingNo(trackingNo);
    QVERIFY(updatedPackage.has_value());
    QCOMPARE(updatedPackage->status(), Package::Collected);
}

void DeliveryTest::testPackageLocation()
{
    setUp(); // 清理数据

    // 首先创建一个测试用户作为收件人
    User receiver;
    receiver.setUsername("receiver3");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138002");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    // 创建一个测试用户作为工作人员
    User staff;
    staff.setUsername("staff3");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139002");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 先获取一个可用的货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    Package package;
    package.setTrackingNo("TEST345678");
    package.setType("Regular");
    package.setWeight(1.5);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(receiverId);
    package.setSender(staffId);
    package.setPickupCode("345678");
    
    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    package.setLocationId(locationId.value());
    
    QString trackingNo = PackageDao::createPackage(package);
    QVERIFY(!trackingNo.isEmpty());

    // 测试货架状态查询
    auto shelfStatus = ShelfDao::getShelfStatus();
    QVERIFY(!shelfStatus.isEmpty());
    
    // 测试释放货架位置
    QVERIFY(ShelfDao::releaseLocation(locationId.value()));
}

// AuthService 测试
void DeliveryTest::testAuthServiceLogin()
{
    // 准备测试数据 - 使用时间戳确保用户名唯一
    QString uniqueUsername = QString("testuser_%1").arg(QDateTime::currentMSecsSinceEpoch());
    User testUser;
    testUser.setUsername(uniqueUsername);
    testUser.setPasswordHash("password123");
    testUser.setPhone("13800138000");
    testUser.setRole(User::Customer);
    
    // 注册用户
    int userId = UserDao::createUser(testUser);
    QVERIFY(userId > 0);
    
    // 测试登录
    QVERIFY(m_authService.login(uniqueUsername, "password123"));
    QVERIFY(m_authService.isLoggedIn());
    QCOMPARE(m_authService.getCurrentUser()->role(), User::Customer);
    
    // 测试错误密码
    QVERIFY(!m_authService.login(uniqueUsername, "wrongpassword"));
}

void DeliveryTest::testAuthServiceRegister()
{
    // 测试正常注册
    User newUser;
    newUser.setUsername("newuser");
    newUser.setPasswordHash("password123");
    newUser.setPhone("13800138001");
    newUser.setRole(User::Customer);
    
    int userId = UserDao::createUser(newUser);
    QVERIFY(userId > 0);
    
    // 测试重复用户名
    User duplicateUser;
    duplicateUser.setUsername("newuser");
    duplicateUser.setPasswordHash("password123");
    duplicateUser.setPhone("13800138002");
    duplicateUser.setRole(User::Customer);
    
    int duplicateId = UserDao::createUser(duplicateUser);
    QVERIFY(duplicateId <= 0);
}

void DeliveryTest::testAuthServicePasswordReset()
{
    // 准备测试数据
    User testUser;
    testUser.setUsername("resetuser");
    testUser.setPasswordHash("oldpassword");
    testUser.setPhone("13800138003");
    testUser.setRole(User::Customer);
    
    int userId = UserDao::createUser(testUser);
    QVERIFY(userId > 0);
    
    // 先登录
    QVERIFY(m_authService.login("resetuser", "oldpassword"));
    
    // 测试密码重置
    QVERIFY(m_authService.changePassword(userId, "oldpassword", "newpassword"));
    
    // 登出
    m_authService.logout();
    
    // 验证新密码
    QVERIFY(m_authService.login("resetuser", "newpassword"));
}

void DeliveryTest::testAuthServiceRoleValidation()
{
    // 准备测试数据
    User adminUser;
    adminUser.setUsername("admin");
    adminUser.setPasswordHash("admin123");
    adminUser.setPhone("13800138004");
    adminUser.setRole(User::Admin);
    
    int userId = UserDao::createUser(adminUser);
    QVERIFY(userId > 0);
    
    // 测试角色验证
    QVERIFY(m_authService.login("admin", "admin123"));
    QVERIFY(m_authService.canManageCustomer());
    QVERIFY(m_authService.canManageManager());
    QVERIFY(m_authService.canManagePackage());
}

// PackageService 测试
void DeliveryTest::testPackageServiceCreate()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户 - 使用时间戳确保用户名唯一
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    User receiver;
    receiver.setUsername(QString("receiver_%1").arg(timestamp));
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername(QString("staff_%1").arg(timestamp));
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 获取可用货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    // 准备测试数据
    Package newPackage;
    newPackage.setTrackingNo("TEST123456");
    newPackage.setType("Regular");
    newPackage.setWeight(1.5);
    newPackage.setStatus(Package::ReadyForPick);
    newPackage.setReceiver(receiverId);
    newPackage.setSender(staffId);
    newPackage.setPickupCode("123456");
    
    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    newPackage.setLocationId(locationId.value());
    
    // 测试创建包裹
    Package trackingNo = m_packageService.createPackageByCompany(newPackage, "圆通");
    QVERIFY(!trackingNo.trackingNo().isEmpty());
    
    // 验证包裹信息
    auto package = m_packageService.findByTrackingNo(trackingNo.trackingNo());
    QVERIFY(package != nullptr);
    QCOMPARE(package->type(), "Regular");
    QCOMPARE(package->weight(), 1.5);
}

void DeliveryTest::testPackageServiceUpdate()
{
    // 准备测试数据
    Package package;
    package.setTrackingNo("UPDATE123456");
    package.setType("Regular");
    package.setWeight(2.0);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(1);
    package.setSender(2);
    
    Package trackingNo = m_packageService.createPackageByCompany(package, "圆通");
    QVERIFY(!trackingNo.trackingNo().isEmpty());
    
    // 更新包裹状态
    QVERIFY(m_packageService.updateStatus(trackingNo.trackingNo(), Package::Collected));
    
    // 验证更新结果
    auto updatedPackage = m_packageService.findByTrackingNo(trackingNo.trackingNo());
    QVERIFY(updatedPackage != nullptr);
    QCOMPARE(updatedPackage->status(), Package::Collected);
}

void DeliveryTest::testPackageServiceQuery()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户 - 使用时间戳确保用户名唯一
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    User receiver;
    receiver.setUsername(QString("queryreceiver_%1").arg(timestamp));
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername(QString("querystaff_%1").arg(timestamp));
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 获取可用货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        DBConnector::rollbackTransaction(db);
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    // 准备测试数据 - 使用唯一的追踪号
    Package package1;
    package1.setTrackingNo(QString("QUERY123456_%1").arg(timestamp));
    package1.setType("Regular");
    package1.setWeight(1.5);
    package1.setStatus(Package::ReadyForPick);
    package1.setReceiver(receiverId);
    package1.setSender(staffId);
    package1.setPickupCode("123456");
    package1.setLocationId(locationId.value());
    
    Package package2;
    package2.setTrackingNo(QString("QUERY789012_%1").arg(timestamp));
    package2.setType("Regular");
    package2.setWeight(2.0);
    package2.setStatus(Package::ReadyForPick);
    package2.setReceiver(receiverId);
    package2.setSender(staffId);
    package2.setPickupCode("789012");
    package2.setLocationId(locationId.value());
    
    QString trackingNo1 = PackageDao::createPackage(package1);
    QString trackingNo2 = PackageDao::createPackage(package2);
    QVERIFY(!trackingNo1.isEmpty());
    QVERIFY(!trackingNo2.isEmpty());
    
    // 等待数据库更新完成
    QThread::msleep(200);
    
    // 测试查询 - 验证我们只创建了2个新包裹
    auto packages = PackageDao::findPendingPackage();
    qDebug() << "找到的pending包裹数量:" << packages.size();
    
    // 打印包裹信息以便调试
    for (const auto& pkg : packages) {
        qDebug() << "包裹:" << pkg.trackingNo() << "状态:" << pkg.status();
    }
    
    // 至少应该有我们刚创建的2个包裹
    QVERIFY(packages.size() >= 2);
    
    // 验证我们创建的包裹确实存在
    bool found1 = false, found2 = false;
    for (const auto& pkg : packages) {
        if (pkg.trackingNo() == trackingNo1) found1 = true;
        if (pkg.trackingNo() == trackingNo2) found2 = true;
    }
    QVERIFY(found1);
    QVERIFY(found2);
}

void DeliveryTest::testPackageServiceLocation()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户
    User receiver;
    receiver.setUsername("locreceiver");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername("locstaff");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 获取可用货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    // 准备测试数据
    Package package;
    package.setTrackingNo("LOC123456");
    package.setType("Regular");
    package.setWeight(1.5);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(receiverId);
    package.setSender(staffId);
    package.setPickupCode("123456");
    package.setLocationId(locationId.value());
    
     Package trackingNo = m_packageService.createPackageByCompany(package, "圆通");
    QVERIFY(!trackingNo.trackingNo().isEmpty());
    
    // 测试货架状态
    auto shelfStatus = ShelfDao::getShelfStatus();
    QVERIFY(!shelfStatus.isEmpty());
    
    // 测试区域列表
    auto zones = ShelfDao::getAllShelfZones();
    QVERIFY(!zones.isEmpty());
    
    setUp(); // 清理数据
}

void DeliveryTest::testPackageServiceAnomaly()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户
    User receiver;
    receiver.setUsername("anomalyreceiver");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername("anomalystaff");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 获取可用货架位置
    auto locationId = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId.has_value());

    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId.value());
    if (!query.exec() || !query.next()) {
        DBConnector::rollbackTransaction(db);
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    // 准备测试数据
    Package package;
    package.setTrackingNo("ANOMALY123456");
    package.setType("Regular");
    package.setWeight(1.5);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(receiverId);
    package.setSender(staffId);
    package.setPickupCode("123456");
    package.setLocationId(locationId.value());
    
    QString trackingNo = PackageDao::createPackage(package);
    QVERIFY(!trackingNo.isEmpty());
    
    // 报告异常
    QVERIFY(PackageDao::updateStatus(trackingNo, Package::Anomaly));
    
    // 验证异常状态
    auto updatedPackage = PackageDao::findByTrackingNo(trackingNo);
    QVERIFY(updatedPackage.has_value());
    QCOMPARE(updatedPackage->status(), Package::Anomaly);
    
    setUp(); // 清理数据
}

// StatsService 测试
void DeliveryTest::testStatsServicePackageStats()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户
    User receiver;
    receiver.setUsername("statsreceiver");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername("statsstaff");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 等待用户创建完成
    QThread::msleep(300);

    // 获取多个可用货架位置，为每个包裹分配不同位置
    auto locationId1 = ShelfDao::assignAvailableLocation();
    QThread::msleep(100); // 在每次分配之间等待
    auto locationId2 = ShelfDao::assignAvailableLocation();
    QThread::msleep(100);
    auto locationId3 = ShelfDao::assignAvailableLocation();
    QThread::msleep(100);
    
    QVERIFY(locationId1.has_value());
    QVERIFY(locationId2.has_value());
    QVERIFY(locationId3.has_value());

    // 获取货架位置信息，使用单独的事务
    QString locationCode1, locationCode2, locationCode3;
    
    // 获取第一个位置
    {
        QSqlDatabase db = DBConnector::beginTransaction();
        QSqlQuery query(db);
        query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                     "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                     "WHERE sl.location_id = ?");
        query.addBindValue(locationId1.value());
        if (!query.exec() || !query.next()) {
            DBConnector::rollbackTransaction(db);
            QFAIL("无法获取货架位置信息1");
        }
        locationCode1 = QString("%1-%2-%3")
            .arg(query.value(0).toString())
            .arg(query.value(1).toInt())
            .arg(query.value(2).toInt());
        DBConnector::commitTransaction(db);
        QThread::msleep(100);
    }
    
    // 获取第二个位置
    {
        QSqlDatabase db = DBConnector::beginTransaction();
        QSqlQuery query(db);
        query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                     "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                     "WHERE sl.location_id = ?");
        query.addBindValue(locationId2.value());
        if (!query.exec() || !query.next()) {
            DBConnector::rollbackTransaction(db);
            QFAIL("无法获取货架位置信息2");
        }
        locationCode2 = QString("%1-%2-%3")
            .arg(query.value(0).toString())
            .arg(query.value(1).toInt())
            .arg(query.value(2).toInt());
        DBConnector::commitTransaction(db);
        QThread::msleep(100);
    }
    
    // 获取第三个位置
    {
        QSqlDatabase db = DBConnector::beginTransaction();
        QSqlQuery query(db);
        query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                     "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                     "WHERE sl.location_id = ?");
        query.addBindValue(locationId3.value());
        if (!query.exec() || !query.next()) {
            DBConnector::rollbackTransaction(db);
            QFAIL("无法获取货架位置信息3");
        }
        locationCode3 = QString("%1-%2-%3")
            .arg(query.value(0).toString())
            .arg(query.value(1).toInt())
            .arg(query.value(2).toInt());
        DBConnector::commitTransaction(db);
        QThread::msleep(100);
    }
    
    // 准备测试数据，每个包裹使用不同位置
    Package package1, package2, package3;
    package1.setTrackingNo("STATS123456");
    package1.setType("Regular");
    package1.setWeight(1.0);
    package1.setStatus(Package::ReadyForPick);
    package1.setReceiver(receiverId);
    package1.setSender(staffId);
    package1.setPickupCode("123456");
    package1.setLocationId(locationId1.value());
    
    package2.setTrackingNo("STATS789012");
    package2.setType("Regular");
    package2.setWeight(2.0);
    package2.setStatus(Package::ReadyForPick);
    package2.setReceiver(receiverId);
    package2.setSender(staffId);
    package2.setPickupCode("789012");
    package2.setLocationId(locationId2.value());
    
    package3.setTrackingNo("STATS345678");
    package3.setType("Regular");
    package3.setWeight(3.0);
    package3.setStatus(Package::ReadyForPick);
    package3.setReceiver(receiverId);
    package3.setSender(staffId);
    package3.setPickupCode("345678");
    package3.setLocationId(locationId3.value());
    
    // 逐个创建包裹，避免事务冲突
    QString trackingNo1 = PackageDao::createPackage(package1);
    QVERIFY(!trackingNo1.isEmpty());
    QThread::msleep(200); // 等待第一个包裹创建完成
    
    QString trackingNo2 = PackageDao::createPackage(package2);
    QVERIFY(!trackingNo2.isEmpty());
    QThread::msleep(200); // 等待第二个包裹创建完成
    
    QString trackingNo3 = PackageDao::createPackage(package3);
    QVERIFY(!trackingNo3.isEmpty());
    QThread::msleep(200); // 等待第三个包裹创建完成
    
    // 逐个更新包裹状态，增加更长的等待时间
    QVERIFY(PackageDao::updateStatus(trackingNo2, Package::Collected));
    QThread::msleep(300); // 增加等待时间
    
    QVERIFY(PackageDao::updateStatus(trackingNo3, Package::Anomaly));
    QThread::msleep(300); // 增加等待时间
    
    // 测试包裹统计
    auto statusStats = PackageDao::getStatusStats();
    QCOMPARE(statusStats[Package::ReadyForPick], 1);
    QCOMPARE(statusStats[Package::Collected], 1);
    QCOMPARE(statusStats[Package::Anomaly], 1);
    
    auto typeStats = PackageDao::getTypeStats();
    QCOMPARE(typeStats["Regular"], 3);
    
    auto anomalyPackages = PackageDao::getAnomalyPackages();
    QCOMPARE(anomalyPackages.size(), 1);
    
    setUp(); // 清理数据
}

void DeliveryTest::testStatsServiceUserStats()
{
    setUp(); // 清理数据
    
    // 创建测试用户 - 使用时间戳确保用户名唯一
    QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    User admin;
    admin.setUsername(QString("adminuser_%1").arg(timestamp));
    admin.setPasswordHash("pwd123");
    admin.setPhone("13800138001");
    admin.setRole(User::Admin);
    int adminId = UserDao::createUser(admin);
    QVERIFY(adminId > 0);

    User courier;
    courier.setUsername(QString("courieruser_%1").arg(timestamp));
    courier.setPasswordHash("pwd123");
    courier.setPhone("13800138002");
    courier.setRole(User::Courier);
    int courierId = UserDao::createUser(courier);
    QVERIFY(courierId > 0);

    User customer;
    customer.setUsername(QString("customeruser_%1").arg(timestamp));
    customer.setPasswordHash("pwd123");
    customer.setPhone("13800138003");
    customer.setRole(User::Customer);
    int customerId = UserDao::createUser(customer);
    QVERIFY(customerId > 0);

    // 等待一小段时间确保数据库更新完成
    QThread::msleep(100);

    // 测试用户总数 - 应该至少包含我们刚创建的用户
    auto adminUsers = UserDao::findUsersByRole(User::Admin);
    auto courierUsers = UserDao::findUsersByRole(User::Courier);
    auto customerUsers = UserDao::findUsersByRole(User::Customer);
    
    // 验证至少有我们创建的用户（可能还有其他测试残留的用户）
    QVERIFY(adminUsers.size() >= 1);
    QVERIFY(courierUsers.size() >= 1);
    QVERIFY(customerUsers.size() >= 1);

    setUp(); // 清理数据
}

void DeliveryTest::testStatsServiceShelfStats()
{
    setUp(); // 清理数据
    
    // 首先创建必要的用户
    User receiver;
    receiver.setUsername("shelfreceiver");
    receiver.setPasswordHash("pwd123");
    receiver.setPhone("13800138000");
    receiver.setRole(User::Customer);
    int receiverId = UserDao::createUser(receiver);
    QVERIFY(receiverId > 0);

    User staff;
    staff.setUsername("shelfstaff");
    staff.setPasswordHash("pwd123");
    staff.setPhone("13900139000");
    staff.setRole(User::Courier);
    int staffId = UserDao::createUser(staff);
    QVERIFY(staffId > 0);

    // 获取可用货架位置
    auto locationId1 = ShelfDao::assignAvailableLocation();
    auto locationId2 = ShelfDao::assignAvailableLocation();
    QVERIFY(locationId1.has_value());
    QVERIFY(locationId2.has_value());

    // 获取货架位置信息
    QSqlDatabase db = DBConnector::beginTransaction();
    QSqlQuery query(db);
    query.prepare("SELECT s.zone, sl.layer, sl.number FROM shelf_location sl "
                 "JOIN shelf s ON s.shelf_id = sl.shelf_id "
                 "WHERE sl.location_id = ?");
    query.addBindValue(locationId1.value());
    if (!query.exec() || !query.next()) {
        DBConnector::rollbackTransaction(db);
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode1 = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    
    query.addBindValue(locationId2.value());
    if (!query.exec() || !query.next()) {
        DBConnector::rollbackTransaction(db);
        QFAIL("无法获取货架位置信息");
    }
    QString locationCode2 = QString("%1-%2-%3")
        .arg(query.value(0).toString())
        .arg(query.value(1).toInt())
        .arg(query.value(2).toInt());
    DBConnector::commitTransaction(db);
    
    // 准备测试数据
    Package package1, package2;
    package1.setTrackingNo("SHELF123456");
    package1.setType("Regular");
    package1.setWeight(1.0);
    package1.setStatus(Package::ReadyForPick);
    package1.setReceiver(receiverId);
    package1.setSender(staffId);
    package1.setPickupCode("123456");
    package1.setLocationId(locationId1.value());
    
    package2.setTrackingNo("SHELF789012");
    package2.setType("Regular");
    package2.setWeight(2.0);
    package2.setStatus(Package::ReadyForPick);
    package2.setReceiver(receiverId);
    package2.setSender(staffId);
    package2.setPickupCode("789012");
    package2.setLocationId(locationId2.value());
    
    Package trackingNo1 = m_packageService.createPackageByCompany(package1, "圆通");
    Package trackingNo2 = m_packageService.createPackageByCompany(package2, "圆通");
    QVERIFY(!trackingNo1.trackingNo().isEmpty());
    QVERIFY(!trackingNo2.trackingNo().isEmpty());
    
    // 等待一小段时间确保数据库更新完成
    QThread::msleep(100);
    
    // 测试货架统计
    double usageRate = m_statsService.getShelfUsageRate();
    QVERIFY(usageRate > 0.0 && usageRate <= 100.0);
    
    auto zoneDist = m_statsService.getZoneDistribution();
    QVERIFY(!zoneDist.isEmpty());
    
    // 验证区域分布
    for (auto it = zoneDist.constBegin(); it != zoneDist.constEnd(); ++it) {
        QVERIFY(it.value() >= 0.0 && it.value() <= 100.0);
    }
    
    setUp(); // 清理数据
}

void DeliveryTest::testStatsServiceSystemHealth()
{
    setUp(); // 清理数据
    
    // 准备测试数据
    User user;
    user.setUsername("healthuser");
    user.setPasswordHash("password123");
    user.setPhone("13800138008");
    user.setRole(User::Customer);
    
    int userId = UserDao::createUser(user);
    QVERIFY(userId > 0);
    
    Package package;
    package.setTrackingNo("HEALTH123456");
    package.setType("Regular");
    package.setWeight(1.0);
    package.setStatus(Package::ReadyForPick);
    package.setReceiver(userId);
    package.setSender(userId);
    package.setPickupCode("123456");
    
    Package trackingNo = m_packageService.createPackageByCompany(package, "圆通");
    QVERIFY(!trackingNo.trackingNo().isEmpty());
    
    // 测试系统健康统计
    auto healthStats = m_statsService.getSystemHealthStats();
    QVERIFY(!healthStats.isEmpty());
    
    QJsonObject stats = healthStats.object();
    QVERIFY(stats.contains("package_status"));
    QVERIFY(stats.contains("user_stats"));
    QVERIFY(stats.contains("shelf_stats"));
    
    // 测试每日统计
    auto dailyStats = m_statsService.getDailyPackageStats(
        QDate::currentDate().addDays(-7),
        QDate::currentDate()
    );
    QVERIFY(!dailyStats.isEmpty());
    
    setUp(); // 清理数据
} 
