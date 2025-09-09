#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QDate>

#include "../../service/statsservice.h"
#include "../../service/authservice.h"
#include "../../domain/package.h"

QT_BEGIN_NAMESPACE
namespace Ui { class DashboardWidget; }
QT_END_NAMESPACE

/**
 * @brief 数据仪表盘界面组件
 * 
 * 提供系统数据的可视化展示，包括：
 * - 快件统计概览
 * - 用户统计信息
 * - 货架使用情况
 * - 实时数据更新
 */
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    explicit DashboardWidget(AuthService* authService, QWidget *parent = nullptr);
    ~DashboardWidget();

    /**
     * @brief 设置认证服务
     * @param authService 认证服务实例
     */
    void setAuthService(AuthService* authService);

    /**
     * @brief 刷新仪表盘数据
     */
    void refreshDashboard();

    /**
     * @brief 设置当前用户
     * @param user 当前登录用户
     */
    void setCurrentUser(std::shared_ptr<User> user);

public slots:
    /**
     * @brief 更新实时数据
     */
    void updateRealTimeData();

    /**
     * @brief 快递公司筛选变化处理
     */
    void onCompanyFilterChanged();

signals:
    /**
     * @brief 数据更新完成信号
     */
    void dataUpdated();

    /**
     * @brief 错误发生信号
     * @param error 错误信息
     */
    void errorOccurred(const QString& error);

private slots:
    // 暂未实现的功能，注释掉避免混淆
    // void onStatCardClicked();

private:
    /**
     * @brief 连接信号槽
     */
    void connectSignals();

    /**
     * @brief 刷新快件统计
     */
    void refreshPackageStats();

    /**
     * @brief 刷新用户统计
     */
    void refreshUserStats();

    /**
     * @brief 刷新货架统计
     */
    void refreshShelfStats();

    /**
     * @brief 更新活动列表
     */
    void updateActivityList();

    /**
     * @brief 格式化数字显示
     * @param number 数字
     * @return 格式化后的字符串
     */
    QString formatNumber(int number) const;

    /**
     * @brief 格式化百分比显示
     * @param percentage 百分比
     * @return 格式化后的字符串
     */
    QString formatPercentage(double percentage) const;

    /**
     * @brief 获取趋势指示器
     * @param current 当前值
     * @param previous 前一个值
     * @return 趋势字符串（上升/下降/持平）
     */
    QString getTrendIndicator(int current, int previous) const;

    /**
     * @brief 显示加载状态
     * @param loading 是否加载中
     */
    void setLoadingState(bool loading);

    // UI文件
    Ui::DashboardWidget *ui;

    // 业务逻辑
    StatsService* m_statsService;
    AuthService* m_authService;
    std::shared_ptr<User> m_currentUser;

    // 定时器
    QTimer* m_refreshTimer;
    QTimer* m_realTimeTimer;

    // 状态
    bool m_isLoading;

    // 当前筛选状态
    QString m_currentCompanyFilter;

    // 缓存数据
    QHash<Package::Status, int> m_packageStatusData;
    QHash<QString, int> m_userRoleData;
    QHash<QString, double> m_shelfUsageData;
};

#endif // DASHBOARDWIDGET_H 
 