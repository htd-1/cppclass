/**
 * @file DashboardWidget.cpp
 * @brief 数据仪表盘界面组件实现文件
 * @details 实现系统数据可视化展示和实时监控功能
 * @author
 * @date
 * @version
 * 
 * 实现特性：
 * - 多维度数据统计展示
 * - 实时数据自动更新
 * - 快递公司筛选功能
 * - 统计图表数据缓存
 * - 用户友好的数据格式化
 * - 错误处理和状态提示
 * 
 * 数据模块：
 * - 快件状态统计（总数、待取、已取、异常）
 * - 用户角色分布统计
 * - 货架使用率统计
 * - 今日实时数据统计
 * - 活动日志列表
 * 
 * 技术实现：
 * - 双定时器机制（1分钟全量刷新+10秒实时数据）
 * - StatsService数据服务集成
 * - QHash数据缓存优化
 * - 数字格式化显示（K/M单位）
 * - 百分比精确计算
 * - 趋势指示器算法
 * 
 * 界面特性：
 * - UI文件驱动的界面布局
 * - 实时数据刷新动画
 * - 筛选条件联动更新
 * - 加载状态用户反馈
 */

#include "DashboardWidget.h"
#include "ui_DashboardWidget.h"
#include <QApplication>
#include <QDateTime>
#include <QStandardPaths>
#include <QJsonObject>
#include <QRandomGenerator>

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::DashboardWidget)
    , m_statsService(new StatsService())
    , m_authService(nullptr)
    , m_refreshTimer(new QTimer(this))
    , m_realTimeTimer(new QTimer(this))
    , m_isLoading(false)
    , m_currentCompanyFilter("全部")
{
    ui->setupUi(this);
    connectSignals();
    
    // 设置定时更新
    m_refreshTimer->setInterval(60000); // 1分钟刷新一次
    m_realTimeTimer->setInterval(10000); // 10秒更新实时数据
    
    m_refreshTimer->start();
    m_realTimeTimer->start();
    
    // 初始加载数据
    refreshDashboard();
}

DashboardWidget::DashboardWidget(AuthService* authService, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::DashboardWidget)
    , m_statsService(new StatsService())
    , m_authService(authService)
    , m_refreshTimer(new QTimer(this))
    , m_realTimeTimer(new QTimer(this))
    , m_isLoading(false)
    , m_currentCompanyFilter("全部")
{
    ui->setupUi(this);
    connectSignals();
    
    // 设置定时更新
    m_refreshTimer->setInterval(60000); // 1分钟刷新一次
    m_realTimeTimer->setInterval(10000); // 10秒更新实时数据
    
    m_refreshTimer->start();
    m_realTimeTimer->start();
    
    // 初始加载数据
    refreshDashboard();
}

DashboardWidget::~DashboardWidget()
{
    delete ui;
}

void DashboardWidget::connectSignals()
{
    // 控制栏信号
    connect(ui->refreshButton, &QPushButton::clicked, this, &DashboardWidget::refreshDashboard);
    
    // 快递公司筛选信号
    connect(ui->companyFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &DashboardWidget::onCompanyFilterChanged);
    
    // 定时器
    connect(m_refreshTimer, &QTimer::timeout, this, &DashboardWidget::refreshDashboard);
    connect(m_realTimeTimer, &QTimer::timeout, this, &DashboardWidget::updateRealTimeData);
}

void DashboardWidget::refreshDashboard()
{
    if (m_isLoading) return;
    
    setLoadingState(true);
    
    // 刷新各种统计数据
    refreshPackageStats();
    refreshUserStats();
    refreshShelfStats();
    
    // 更新活动列表
    updateActivityList();
    
    // 更新最后更新时间
    ui->lastUpdateLabel->setText("最后更新: " + QDateTime::currentDateTime().toString("hh:mm:ss"));
    
    setLoadingState(false);
    emit dataUpdated();
}

void DashboardWidget::refreshPackageStats()
{
    try {
        // 获取包裹统计数据 - 使用当前筛选条件
        auto statusStats = m_statsService->getPackageStatusStatsByCompany(m_currentCompanyFilter);
        
        int totalPackages = 0;
        int pendingPackages = statusStats.value(Package::ReadyForPick, 0);
        int collectedPackages = statusStats.value(Package::Collected, 0);
        
        for (auto it = statusStats.constBegin(); it != statusStats.constEnd(); ++it) {
            totalPackages += it.value();
        }
        
        // 获取今日新增和取件数据 - 使用当前筛选条件
        int todayNewPackages = m_statsService->getTodayNewPackagesByCompany(m_currentCompanyFilter);
        int todayCollectedPackages = m_statsService->getTodayCollectedPackagesByCompany(m_currentCompanyFilter);
        
        // 更新统计卡片 - 使用UI文件中定义的组件名
        ui->totalPackagesValue->setText(formatNumber(totalPackages));
        ui->totalPackagesSubtitle->setText(QString("今日新增: %1").arg(todayNewPackages));
        
        ui->pendingPackagesValue->setText(formatNumber(pendingPackages));
        ui->pendingPackagesSubtitle->setText(QString("占比: %1").arg(formatPercentage(totalPackages > 0 ? (double)pendingPackages/totalPackages*100 : 0)));
        
        ui->collectedPackagesValue->setText(formatNumber(collectedPackages));
        ui->collectedPackagesSubtitle->setText(QString("今日: %1").arg(todayCollectedPackages));
        
        // 缓存数据
        m_packageStatusData = statusStats;
        
    } catch (const std::exception& e) {
        emit errorOccurred(QString("刷新快件统计失败: %1").arg(e.what()));
    }
}

void DashboardWidget::refreshUserStats()
{
    try {
        int totalUsers = m_statsService->getTotalUsers();
        auto roleStats = m_statsService->getUserRoleDistribution();
        
        m_userRoleData = roleStats;
        
    } catch (const std::exception& e) {
        emit errorOccurred(QString("刷新用户统计失败: %1").arg(e.what()));
    }
}

void DashboardWidget::refreshShelfStats()
{
    try {
        // 使用实际货架使用率（排除虚拟位置）
        double realUsageRate = m_statsService->getRealShelfUsageRate();
        int availablePositions = m_statsService->getAvailablePositions();
        auto zoneDistribution = m_statsService->getZoneDistribution();
        
        ui->shelfUsageValue->setText(formatPercentage(realUsageRate));
        ui->shelfUsageSubtitle->setText(QString("可用位置: %1").arg(availablePositions));
        
        m_shelfUsageData = zoneDistribution;
        
    } catch (const std::exception& e) {
        emit errorOccurred(QString("刷新货架统计失败: %1").arg(e.what()));
    }
}

void DashboardWidget::updateActivityList()
{
    ui->activityList->clear();
    
    // TODO: 实现真实的活动日志功能
    // 暂时显示系统状态信息
    ui->activityList->addItem(QDateTime::currentDateTime().toString("hh:mm ") + "数据仪表盘已更新");
    
    /* 注释掉陈旧的硬编码活动示例
    // 添加一些示例活动
    QStringList activities = {
        "新快件 PKG001 已入库",
        "快件 PKG002 已被取走",
        "用户 张三 登录系统",
        "系统自动清理过期数据",
        "快件 PKG003 状态更新为异常"
    };
    
    for (const QString& activity : activities) {
        ui->activityList->addItem(QDateTime::currentDateTime().toString("hh:mm ") + activity);
    }
    */
}

QString DashboardWidget::formatNumber(int number) const
{
    if (number >= 1000000) {
        return QString("%1M").arg(number / 1000000.0, 0, 'f', 1);
    } else if (number >= 1000) {
        return QString("%1K").arg(number / 1000.0, 0, 'f', 1);
    }
    return QString::number(number);
}

QString DashboardWidget::formatPercentage(double percentage) const
{
    return QString("%1%").arg(percentage, 0, 'f', 1);
}

void DashboardWidget::setCurrentUser(std::shared_ptr<User> user)
{
    m_currentUser = user;
    // 根据用户权限调整界面
}

void DashboardWidget::setLoadingState(bool loading)
{
    m_isLoading = loading;
    ui->refreshButton->setEnabled(!loading);
}

// 槽函数实现
void DashboardWidget::updateRealTimeData() {
    // 仅更新关键的实时数据，避免频繁的数据库操作
    if (m_isLoading) return;
    
    try {
        // 更新今日新增和取件数量
        int todayNewPackages = m_statsService->getTodayNewPackages();
        int todayCollectedPackages = m_statsService->getTodayCollectedPackages();
        
        // 更新包裹状态统计（用于计算占比）
        auto statusStats = m_statsService->getPackageStatusStats();
        int totalPackages = 0;
        int pendingPackages = statusStats.value(Package::ReadyForPick, 0);
        
        for (auto it = statusStats.constBegin(); it != statusStats.constEnd(); ++it) {
            totalPackages += it.value();
        }
        
        // 更新UI显示
        ui->totalPackagesSubtitle->setText(QString("今日新增: %1").arg(todayNewPackages));
        ui->pendingPackagesSubtitle->setText(QString("占比: %1").arg(formatPercentage(totalPackages > 0 ? (double)pendingPackages/totalPackages*100 : 0)));
        ui->collectedPackagesSubtitle->setText(QString("今日: %1").arg(todayCollectedPackages));
        
        // 更新可用位置数
        int availablePositions = m_statsService->getAvailablePositions();
        ui->shelfUsageSubtitle->setText(QString("可用位置: %1").arg(availablePositions));
        
        // 更新最后更新时间
        ui->lastUpdateLabel->setText("最后更新: " + QDateTime::currentDateTime().toString("hh:mm:ss"));
        
    } catch (const std::exception& e) {
        // 实时更新失败不影响主功能，仅记录日志
        qWarning() << "实时数据更新失败:" << e.what();
    }
}

QString DashboardWidget::getTrendIndicator(int current, int previous) const {
    if (current > previous) return "↑";
    else if (current < previous) return "↓";
    else return "→";
}

void DashboardWidget::setAuthService(AuthService* authService)
{
    m_authService = authService;
}

void DashboardWidget::onCompanyFilterChanged()
{
    // 获取当前选择的快递公司
    m_currentCompanyFilter = ui->companyFilterCombo->currentText();
    
    // 刷新所有数据以应用新的筛选条件
    refreshDashboard();
} 
 
