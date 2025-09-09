#include <QtTest/QtTest>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery>
#include "../src/lib/permissiondao.h"
#include "../src/domain/permission.h"
#include "../src/domain/user.h"
#include "../src/service/authservice.h"
#include "../src/core/database/dbconnector.h"

class PermissionTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void testPermissionTypes();
    void testRolePermissions();
    void testUserPermissions();
    void testCanManageRole();
    void cleanupTestCase();

private:
    void initTestDatabase();
    void createTestUsers();
};

void PermissionTest::initTestCase()
{
    // 初始化测试数据库
    initTestDatabase();
    createTestUsers();
}

void PermissionTest::initTestDatabase()
{
    // 创建内存数据库用于测试
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "PermissionTestDB");
    db.setDatabaseName(":memory:");
    
    QVERIFY(db.open());
    
    QSqlQuery query(db);
    
    // 创建权限表
    query.exec("CREATE TABLE permission (perm_id INTEGER PRIMARY KEY, perm_code VARCHAR(32) UNIQUE NOT NULL)");
    query.exec("INSERT INTO permission VALUES (1, 'manage_package_all')");
    query.exec("INSERT INTO permission VALUES (2, 'manage_package_pickup')");
    query.exec("INSERT INTO permission VALUES (3, 'manage_anomaly')");
    query.exec("INSERT INTO permission VALUES (4, 'manage_user_all')");
    query.exec("INSERT INTO permission VALUES (5, 'manage_user_limited')");
    query.exec("INSERT INTO permission VALUES (6, 'view_dashboard')");
    
    // 创建角色表
    query.exec("CREATE TABLE role (role_id INTEGER PRIMARY KEY, role_name VARCHAR(20) UNIQUE NOT NULL, description TEXT)");
    query.exec("INSERT INTO role VALUES (1, '系统管理员', '拥有系统所有权限')");
    query.exec("INSERT INTO role VALUES (2, '站点管理', '管理站点运营')");
    query.exec("INSERT INTO role VALUES (3, '快递员', '处理包裹收发')");
    query.exec("INSERT INTO role VALUES (4, '普通用户', '使用快递服务')");
    
    // 创建角色权限关联表
    query.exec("CREATE TABLE role_permission (role_id INTEGER NOT NULL, perm_id INTEGER NOT NULL, PRIMARY KEY (role_id, perm_id))");
    
    // 系统管理员权限
    query.exec("INSERT INTO role_permission VALUES (1, 1)"); // 包裹管理(全权限)
    query.exec("INSERT INTO role_permission VALUES (1, 3)"); // 异常管理
    query.exec("INSERT INTO role_permission VALUES (1, 4)"); // 用户管理(all用户)
    query.exec("INSERT INTO role_permission VALUES (1, 6)"); // 查看仪表盘
    
    // 站点管理员权限
    query.exec("INSERT INTO role_permission VALUES (2, 1)"); // 包裹管理(全权限)
    query.exec("INSERT INTO role_permission VALUES (2, 3)"); // 异常管理
    query.exec("INSERT INTO role_permission VALUES (2, 5)"); // 用户管理(除了总管理员)
    query.exec("INSERT INTO role_permission VALUES (2, 6)"); // 查看仪表盘
    
    // 快递员权限
    query.exec("INSERT INTO role_permission VALUES (3, 1)"); // 包裹管理(全权限)
    query.exec("INSERT INTO role_permission VALUES (3, 3)"); // 异常管理
    
    // 普通用户权限
    query.exec("INSERT INTO role_permission VALUES (4, 2)"); // 包裹管理(仅限取件和查看详细)
    
    // 创建用户表
    query.exec("CREATE TABLE user (user_id INTEGER PRIMARY KEY AUTOINCREMENT, username VARCHAR(32) UNIQUE NOT NULL, password_hash VARCHAR(64) NOT NULL, phone VARCHAR(20) NOT NULL, role_id INTEGER NOT NULL, created_at DATETIME DEFAULT CURRENT_TIMESTAMP)");
    
    qDebug() << "测试数据库初始化完成";
}

void PermissionTest::createTestUsers()
{
    QSqlDatabase db = QSqlDatabase::database("PermissionTestDB");
    QSqlQuery query(db);
    
    // 创建测试用户
    query.exec("INSERT INTO user (username, password_hash, phone, role_id) VALUES ('admin', 'test_hash', '13800000001', 1)");
    query.exec("INSERT INTO user (username, password_hash, phone, role_id) VALUES ('manager', 'test_hash', '13800000002', 2)");
    query.exec("INSERT INTO user (username, password_hash, phone, role_id) VALUES ('courier', 'test_hash', '13800000003', 3)");
    query.exec("INSERT INTO user (username, password_hash, phone, role_id) VALUES ('customer', 'test_hash', '13800000004', 4)");
    
    qDebug() << "测试用户创建完成";
}

void PermissionTest::testPermissionTypes()
{
    // 测试权限类型转换
    QCOMPARE(Permission::stringToType("manage_package_all"), Permission::ManagePackageAll);
    QCOMPARE(Permission::stringToType("manage_user_limited"), Permission::ManageUserLimited);
    QCOMPARE(Permission::stringToType("view_dashboard"), Permission::ViewDashboard);
    
    QCOMPARE(Permission::typeToString(Permission::ManagePackageAll), QString("包裹管理"));
    QCOMPARE(Permission::typeToString(Permission::ViewDashboard), QString("查看仪表盘"));
    
    qDebug() << "权限类型转换测试通过";
}

void PermissionTest::testRolePermissions()
{
    // 初始化数据库连接池（使用测试数据库）
    DBConnector::initializePool(1, ":memory:");
    
    // 测试角色权限
    QSet<Permission::Type> adminPerms = PermissionDao::getRolePermissions(User::Admin);
    QVERIFY(adminPerms.contains(Permission::ManagePackageAll));
    QVERIFY(adminPerms.contains(Permission::ManageUserAll));
    QVERIFY(adminPerms.contains(Permission::ViewDashboard));
    QVERIFY(!adminPerms.contains(Permission::ManageUserLimited)); // 总管理员不需要受限权限
    
    QSet<Permission::Type> managerPerms = PermissionDao::getRolePermissions(User::Manager);
    QVERIFY(managerPerms.contains(Permission::ManagePackageAll));
    QVERIFY(managerPerms.contains(Permission::ManageUserLimited));
    QVERIFY(managerPerms.contains(Permission::ViewDashboard));
    QVERIFY(!managerPerms.contains(Permission::ManageUserAll)); // 站点管理员没有全用户管理权限
    
    QSet<Permission::Type> courierPerms = PermissionDao::getRolePermissions(User::Courier);
    QVERIFY(courierPerms.contains(Permission::ManagePackageAll));
    QVERIFY(courierPerms.contains(Permission::ManageAnomaly));
    QVERIFY(!courierPerms.contains(Permission::ViewDashboard)); // 快递员不能查看仪表盘
    
    QSet<Permission::Type> customerPerms = PermissionDao::getRolePermissions(User::Customer);
    QVERIFY(customerPerms.contains(Permission::ManagePackagePickup));
    QVERIFY(!customerPerms.contains(Permission::ManagePackageAll)); // 普通用户只有查看取件权限
    
    qDebug() << "角色权限测试通过";
}

void PermissionTest::testUserPermissions()
{
    // 测试用户权限检查
    QVERIFY(PermissionDao::hasPermission(User::Admin, Permission::ManageUserAll));
    QVERIFY(PermissionDao::hasPermission(User::Manager, Permission::ManageUserLimited));
    QVERIFY(!PermissionDao::hasPermission(User::Manager, Permission::ManageUserAll));
    QVERIFY(!PermissionDao::hasPermission(User::Courier, Permission::ViewDashboard));
    QVERIFY(PermissionDao::hasPermission(User::Customer, Permission::ManagePackagePickup));
    
    qDebug() << "用户权限检查测试通过";
}

void PermissionTest::testCanManageRole()
{
    // 创建测试用户对象
    User adminUser;
    adminUser.setUserId(1);
    adminUser.setRole(User::Admin);
    
    User managerUser;
    managerUser.setUserId(2);
    managerUser.setRole(User::Manager);
    
    // 测试管理权限
    QVERIFY(adminUser.canManageRole(User::Admin));   // 总管理员可以管理总管理员
    QVERIFY(adminUser.canManageRole(User::Manager)); // 总管理员可以管理站点管理员
    
    QVERIFY(!managerUser.canManageRole(User::Admin));  // 站点管理员不能管理总管理员
    QVERIFY(managerUser.canManageRole(User::Manager)); // 站点管理员可以管理站点管理员
    QVERIFY(managerUser.canManageRole(User::Courier)); // 站点管理员可以管理快递员
    
    qDebug() << "角色管理权限测试通过";
}

void PermissionTest::cleanupTestCase()
{
    QSqlDatabase::removeDatabase("PermissionTestDB");
    qDebug() << "权限测试清理完成";
}

#include "permission_test.moc" 