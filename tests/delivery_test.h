#ifndef DELIVERY_TEST_H
#define DELIVERY_TEST_H

#include <QObject>
#include <QTest>
#include "user.h"
#include "package.h"
#include "dbconnector.h"
#include "authservice.h"
#include "packageservice.h"
#include "statsservice.h"

class DeliveryTest : public QObject
{
    Q_OBJECT

private slots:
    // 数据库连接测试
    void initTestCase();
    void cleanupTestCase();
    
    // 用户相关测试
    void testUserCreation();
    void testUserPasswordValidation();
    void testUserRoleManagement();
    
    // 包裹相关测试
    void testPackageCreation();
    void testPackageStatusUpdate();
    void testPackageLocation();

    // AuthService 测试
    void testAuthServiceLogin();
    void testAuthServiceRegister();
    void testAuthServicePasswordReset();
    void testAuthServiceRoleValidation();

    // PackageService 测试
    void testPackageServiceCreate();
    void testPackageServiceUpdate();
    void testPackageServiceQuery();
    void testPackageServiceLocation();
    void testPackageServiceAnomaly();

    // StatsService 测试
    void testStatsServicePackageStats();
    void testStatsServiceUserStats();
    void testStatsServiceShelfStats();
    void testStatsServiceSystemHealth();

    // 初始化测试
    void setUp();
    void initializeTestData();

private:
    void setupTestDatabase();
    void cleanupTestData();
    void cleanupConnections();

    // 测试数据
    User m_testUser;
    Package m_testPackage;
    AuthService m_authService;
    PackageService m_packageService;
    StatsService m_statsService;
};

#endif // DELIVERY_TEST_H 
