#ifndef USERWIDGET_H
#define USERWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QMenu>
#include <QAction>

#include "../../domain/user.h"
#include "../../service/userservice.h"
#include "../../service/authservice.h"

QT_BEGIN_NAMESPACE
namespace Ui { class UserWidget; }
QT_END_NAMESPACE

/**
 * @brief 用户管理界面组件
 * 
 * 提供用户的查看和管理功能，包括：
 * - 用户列表展示
 * - 用户搜索和过滤
 * - 用户状态管理
 * - 用户详情查看
 */
class UserWidget : public QWidget
{
    Q_OBJECT

public:
    explicit UserWidget(QWidget *parent = nullptr);
    explicit UserWidget(AuthService* authService, QWidget *parent = nullptr);
    ~UserWidget();

    /**
     * @brief 设置认证服务
     * @param authService 认证服务实例
     */
    void setAuthService(AuthService* authService);

    /**
     * @brief 刷新用户列表
     */
    void refreshUserList();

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
     * @brief 搜索用户
     */
    void searchUsers();

    /**
     * @brief 显示用户详情
     */
    void showUserDetails();

    /**
     * @brief 禁用用户
     */
    void disableUser();

    /**
     * @brief 处理角色筛选变化
     */
    void onRoleFilterChanged();

signals:
    /**
     * @brief 用户数据更新信号
     */
    void userDataUpdated();

    /**
     * @brief 错误发生信号
     * @param error 错误信息
     */
    void errorOccurred(const QString& error);

private slots:
    /**
     * @brief 处理表格选择变化
     */
    void onTableSelectionChanged();

    /**
     * @brief 处理搜索文本变化
     */
    void onSearchTextChanged();

private:
    /**
     * @brief 初始化UI界面
     */
    void initializeUI();

    /**
     * @brief 设置角色过滤器
     */
    void setupRoleFilter();

    /**
     * @brief 设置表格列
     */
    void setupTableColumns();

    /**
     * @brief 连接信号槽
     */
    void connectSignals();

    /**
     * @brief 加载用户到表格
     * @param users 用户列表
     */
    void loadUsersToTable(const QList<User>& users);

    /**
     * @brief 更新表格行
     * @param row 行号
     * @param user 用户对象
     */
    void updateTableRow(int row, const User& user);

    /**
     * @brief 更新统计信息
     * @param users 用户列表
     */
    void updateStatistics(const QList<User>& users);

    /**
     * @brief 获取角色文本
     * @param role 用户角色
     * @return 角色文本
     */
    QString getRoleText(User::Role role) const;

    /**
     * @brief 显示操作结果
     * @param success 是否成功
     * @param message 消息内容
     */
    void showOperationResult(bool success, const QString& message);

    /**
     * @brief 获取当前用户有权限管理的用户列表
     * @return 用户列表
     */
    QList<User> getManageableUsers();

private:
    Ui::UserWidget *ui;
    AuthService* m_authService;
    UserService m_userService;
    std::shared_ptr<User> m_currentUser;
    QTimer* m_refreshTimer;
    QList<User> m_currentUsers;
};

#endif // USERWIDGET_H 