#ifndef PACKAGEWIDGET_H
#define PACKAGEWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QMenu>
#include <QAction>

#include "../../domain/package.h"
#include "../../service/packageservice.h"
#include "../../service/authservice.h"
#include "../../service/anomalyservice.h"
#include "../../service/statsservice.h"
#include "../../domain/anomaly.h"

QT_BEGIN_NAMESPACE
namespace Ui { class PackageWidget; }
QT_END_NAMESPACE

/**
 * @brief 快件管理界面组件
 * 
 * 提供快件的CRUD操作和查看功能，包括：
 * - 快件列表展示
 * - 快件搜索和过滤
 * - 快件状态管理
 * - 快件详情查看
 * - 快速操作功能
 */
class PackageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PackageWidget(QWidget *parent = nullptr);
    explicit PackageWidget(AuthService* authService, QWidget *parent = nullptr);
    ~PackageWidget();

    /**
     * @brief 设置认证服务
     * @param authService 认证服务实例
     */
    void setAuthService(AuthService* authService);

    /**
     * @brief 刷新包裹列表
     */
    void refreshPackageList();

    /**
     * @brief 设置当前用户并启动数据刷新
     * @param user 当前用户
     */
    void setCurrentUser(std::shared_ptr<User> user);

    /**
     * @brief 启动定时器并立即刷新数据（登录后调用）
     */
    void startRefreshAndTimer();

    /**
     * @brief 停止定时器（登出时调用）
     */
    void stopRefreshTimer();

public slots:
    /**
     * @brief 搜索快件
     */
    void searchPackages();

    /**
     * @brief 创建新快件
     */
    void createNewPackage();

    /**
     * @brief 更新快件状态
     */
    void updatePackageStatus();

    /**
     * @brief 显示快件详情
     */
    void showPackageDetails();

    /**
     * @brief 批量更新状态
     */
    void batchUpdateStatus();

    /**
     * @brief 打印快件标签
     */
    void printPackageLabel();

    /**
     * @brief 快速取件操作
     */
    void quickCollectPackage();

    /**
     * @brief 快速退件操作
     */
    // void quickReturnPackage();

    /**
     * @brief 删除快件
     */
    void deletePackage();

    /**
     * @brief 分页导航方法（已废弃，仅为兼容性保留）
     */
    void goToFirstPage();
    void goToPrevPage();
    void goToNextPage();
    void goToLastPage();

    /**
     * @brief 创建批量更新对话框
     */
    void createBatchUpdateDialog(const QList<Package>& selectedPackages);

    /**
     * @brief 执行选中包裹的批量更新
     */
    void performSelectedPackagesBatchUpdate(const QList<Package>& selectedPackages, Package::Status newStatus);

    /**
     * @brief 执行批量删除
     */
    void performBatchDelete(const QList<Package>& selectedPackages);

    /**
     * @brief 处理状态筛选变化
     */
    void onStatusFilterChanged();

    /**
     * @brief 处理快件类型筛选变化
     */
    void onTypeFilterChanged();

    /**
     * @brief 处理快递公司筛选变化
     */
    void onCompanyFilterChanged();

    /**
     * @brief 处理统计信息的快递公司筛选变化
     */
    void onStatisticsCompanyFilterChanged();

    /**
     * @brief 显示异常原因输入对话框
     * @param trackingNos 快件单号列表
     * @return 异常原因，如果取消则返回空字符串
     */
    QString showAnomalyReasonDialog(const QStringList& trackingNos);
    
    /**
     * @brief 处理单个包裹的异常状态更新
     * @param trackingNo 快件单号
     * @param reason 异常原因
     * @return 是否成功
     */
    bool updatePackageToAnomaly(const QString& trackingNo, const QString& reason);
    
    /**
     * @brief 处理批量包裹的异常状态更新
     * @param trackingNos 快件单号列表
     * @param reason 异常原因
     * @return 成功更新的数量
     */
    int batchUpdatePackagesToAnomaly(const QStringList& trackingNos, const QString& reason);

signals:
    /**
     * @brief 快件数据更新信号
     */
    void packageDataUpdated();

    /**
     * @brief 错误发生信号
     * @param error 错误信息
     */
    void errorOccurred(const QString& error);

    /**
     * @brief 快件状态更新信号
     * @param trackingNo 快件单号
     * @param oldStatus 旧状态
     * @param newStatus 新状态
     */
    void packageStatusChanged(const QString& trackingNo, Package::Status oldStatus, Package::Status newStatus);
    
    /**
     * @brief 快件被标记为异常信号
     * @param trackingNo 快件单号
     * @param reason 异常原因
     */
    void anomalyMarked(const QString& trackingNo, const QString& reason);

private slots:
    /**
     * @brief 处理表格选择变化
     */
    void onTableSelectionChanged();

    /**
     * @brief 处理表格右键菜单
     * @param pos 菜单位置
     */
    void onTableContextMenu(const QPoint& pos);

    /**
     * @brief 处理搜索文本变化
     */
    void onSearchTextChanged();

private:
    /**
     * @brief 设置状态过滤器
     */
    void setupStatusFilter();

    /**
     * @brief 设置表格列
     */
    void setupTableColumns();

    /**
     * @brief 连接信号槽
     */
    void connectSignals();

    /**
     * @brief 加载快件到表格
     * @param packages 快件列表
     */
    void loadPackagesToTable(const QList<Package>& packages);

    /**
     * @brief 更新表格行
     * @param row 行号
     * @param package 快件数据
     */
    void updateTableRow(int row, const Package& package);

    /**
     * @brief 更新统计信息
     * @param packages 快件列表
     */
    void updateStatistics(const QList<Package>& packages);

    /**
     * @brief 获取状态文本
     * @param status 状态枚举
     * @return 状态文本
     */
    QString getStatusText(Package::Status status) const;

    /**
     * @brief 获取状态样式类
     * @param status 状态枚举
     * @return 样式类名
     */
    QString getStatusStyleClass(Package::Status status) const;

    /**
     * @brief 获取选中的快件
     * @return 选中的快件列表
     */
    QList<Package> getSelectedPackages() const;

    /**
     * @brief 验证快件表单
     * @return 是否有效
     */
    bool validatePackageForm() const;

    /**
     * @brief 清空快件表单
     */
    void clearPackageForm();

    /**
     * @brief 显示操作结果
     * @param success 是否成功
     * @param message 结果信息
     */
    void showOperationResult(bool success, const QString& message);

    // UI文件
    Ui::PackageWidget *ui;

    // 右键菜单
    QMenu* m_contextMenu;
    QAction* m_viewDetailsAction;
    QAction* m_updateStatusAction;
    QAction* m_printLabelAction;
    QAction* m_deleteAction;

    // 业务逻辑
    PackageService* m_packageService;
    StatsService* m_statsService;
    AuthService* m_authService;
    std::shared_ptr<User> m_currentUser;

    // 定时器
    QTimer* m_refreshTimer;

    // 状态
    bool m_isLoading;

    // 当前数据
    QList<Package> m_currentPackages;
    
    // 当前快递公司筛选条件
    QString m_currentCompanyFilter;
};



#endif // PACKAGEWIDGET_H
