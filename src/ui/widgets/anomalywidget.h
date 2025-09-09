#ifndef ANOMALYWIDGET_H
#define ANOMALYWIDGET_H

#include <QWidget>
#include <QMessageBox>
#include "../../domain/anomaly.h"
#include "../../domain/package.h"
#include "../../domain/User.h"
#include "../../service/authservice.h"

QT_BEGIN_NAMESPACE
class QTableWidget;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QLabel;
class QTableWidgetItem;
QT_END_NAMESPACE

namespace Ui {
class AnomalyWidget;
}

/**
 * @brief 异常件处理界面
 * 提供异常件的查看、处理和管理功能
 */
class AnomalyWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AnomalyWidget(QWidget *parent = nullptr);
    explicit AnomalyWidget(AuthService* authService, QWidget *parent = nullptr);
    ~AnomalyWidget();

    /**
     * @brief 设置当前用户
     * @param user 当前用户
     */
    void setCurrentUser(std::shared_ptr<User> user);

    /**
     * @brief 清空数据
     */
    void clearData();

public slots:
    /**
     * @brief 刷新异常件列表
     */
    void refreshAnomalyList();
    
    /**
     * @brief 静默刷新异常件列表（不显示消息框）
     */
    void refreshAnomalyListSilently();
    
    /**
     * @brief 标记单个快件为异常
     * @param trackingNo 快件单号
     */
    void markSingleAsAnomaly(const QString& trackingNo = QString());
    
    /**
     * @brief 批量标记快件为异常
     * @param trackingNos 快件单号列表
     */
    void batchMarkAsAnomaly(const QStringList& trackingNos);

signals:
    /**
     * @brief 异常件恢复正常信号
     * @param trackingNo 快件单号
     */
    void anomalyRestored(const QString& trackingNo);
    
    /**
     * @brief 快件被标记为异常信号
     * @param trackingNo 快件单号
     * @param reason 异常原因
     */
    void anomalyMarked(const QString& trackingNo, const QString& reason);
    
    /**
     * @brief 异常状态变化信号
     * @param trackingNo 快件单号
     * @param isHandled 是否已处理
     */
    void anomalyStatusChanged(const QString& trackingNo, bool isHandled);

private slots:
    /**
     * @brief 处理标记为异常按钮点击
     */
    void onMarkAnomalyClicked();
    
    /**
     * @brief 处理批量标记为异常按钮点击
     */
    void onBatchMarkAnomalyClicked();
    
    /**
     * @brief 处理恢复正常按钮点击
     */
    void onRestoreNormalClicked();
    
    /**
     * @brief 处理标记已处理按钮点击
     */
    void onMarkHandledClicked();
    
    /**
     * @brief 处理表格行选择变化
     */
    void onTableSelectionChanged();
    
    /**
     * @brief 处理表格项双击
     */
    void onTableItemDoubleClicked(QTableWidgetItem* item);
    
    /**
     * @brief 处理搜索
     */
    void onSearchClicked();

private:
    /**
     * @brief 初始化UI
     */
    void setupUI();
    
    /**
     * @brief 初始化表格
     */
    void setupTable();
    
    /**
     * @brief 加载异常件数据到表格
     */
    void loadAnomalyData();
    
    /**
     * @brief 显示异常件详细信息
     * @param row 表格行号
     */
    void showAnomalyDetails(int row);
    
    /**
     * @brief 获取选中行的快件单号
     * @return 快件单号列表
     */
    QStringList getSelectedTrackingNos();
    
    /**
     * @brief 显示标记异常对话框
     * @param trackingNos 快件单号列表
     * @return 异常原因，如果取消则返回空字符串
     */
    QString showMarkAnomalyDialog(const QStringList& trackingNos);
    
    /**
     * @brief 显示确认对话框
     * @param title 标题
     * @param message 消息
     * @return 用户是否确认
     */
    bool showConfirmDialog(const QString& title, const QString& message);

private:
    Ui::AnomalyWidget *ui;
    QList<QPair<Package, Anomaly>> m_anomalyData;
    AuthService* m_authService;
    std::shared_ptr<User> m_currentUser;
};

#endif // ANOMALYWIDGET_H 