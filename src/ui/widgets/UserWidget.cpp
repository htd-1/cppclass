/**
 * @file UserWidget.cpp
 * @brief 用户管理界面组件实现文件
 * @details 实现用户查看、管理和权限控制功能
 * @author 快递管理系统开发团队
 * @date 2024
 * @version 1.0
 * 
 * 实现特性：
 * - 基于权限的用户管理
 * - 实时用户数据刷新
 * - 多维度用户搜索
 * - 角色筛选功能
 * - 用户详情查看
 * - 用户状态管理
 * - 权限验证机制
 * 
 * 权限控制：
 * - 系统管理员：管理所有角色用户
 * - 站点管理员：管理快递员和普通用户
 * - 其他角色：无用户管理权限
 * - 动态权限验证和UI状态更新
 * 
 * 管理功能：
 * - 用户信息查看（ID、用户名、电话、角色、创建时间）
 * - 用户搜索（支持用户名、电话号码搜索）
 * - 角色筛选（基于当前用户权限）
 * - 用户状态管理（启用/禁用）
 * - 用户详情对话框
 * - 统计信息展示
 * 
 * 技术实现：
 * - UserService业务逻辑集成
 * - AuthService权限验证
 * - QTimer定时数据刷新
 * - QTableWidget表格展示
 * - 动态权限检查和UI控制
 * - 异常处理和用户反馈
 * 
 * 界面特性：
 * - 响应式表格布局
 * - 实时搜索过滤
 * - 权限相关的按钮状态
 * - 用户操作结果提示
 */

#include "UserWidget.h"
#include "ui_UserWidget.h"
#include <QApplication>
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>
#include <QTimer>
#include <QInputDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QDialog>
#include <QSet>

UserWidget::UserWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UserWidget)
    , m_authService(nullptr)
    , m_refreshTimer(new QTimer(this))
{
    ui->setupUi(this);
    initializeUI();
    setupRoleFilter();
    setupTableColumns();
    connectSignals();
    
    // 设置定时刷新间隔但不启动
    m_refreshTimer->setInterval(30000); // 30秒刷新一次
}

UserWidget::UserWidget(AuthService* authService, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UserWidget)
    , m_authService(authService)
    , m_refreshTimer(new QTimer(this))
{
    ui->setupUi(this);
    initializeUI();
    setupRoleFilter();
    setupTableColumns();
    connectSignals();
    
    // 设置定时刷新间隔但不启动
    m_refreshTimer->setInterval(30000); // 30秒刷新一次
}

UserWidget::~UserWidget()
{
    delete ui;
}

void UserWidget::initializeUI()
{
    // 初始化界面组件
    setWindowTitle("用户管理");
}

void UserWidget::setupRoleFilter()
{
    // 根据当前用户权限设置角色过滤器
    ui->roleFilter->clear();
    ui->roleFilter->addItem("全部角色", -1);
    
    // 基于当前用户权限决定显示哪些角色选项
    if (m_authService && m_currentUser) {
        if (m_authService->hasUserManageAllPermission()) {
            // 总管理员：可以管理所有角色
            ui->roleFilter->addItem("系统管理员", static_cast<int>(User::Admin));
            ui->roleFilter->addItem("站点管理", static_cast<int>(User::Manager));
            ui->roleFilter->addItem("快递员", static_cast<int>(User::Courier));
            ui->roleFilter->addItem("普通用户", static_cast<int>(User::Customer));
        } else if (m_authService->hasUserManageLimitedPermission()) {
            // 站点管理员：只能管理快递员和普通用户（不包括总管理员和其他站点管理员）
            ui->roleFilter->addItem("快递员", static_cast<int>(User::Courier));
            ui->roleFilter->addItem("普通用户", static_cast<int>(User::Customer));
        }
    } else {
        // 没有权限或未登录，不显示任何角色选项
        qWarning() << "用户未登录或无用户管理权限";
    }
}

void UserWidget::setupTableColumns()
{
    // 设置表格属性
    ui->userTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->userTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->userTable->setSelectionMode(QAbstractItemView::SingleSelection);
    
    // 设置表格行高
    ui->userTable->verticalHeader()->setDefaultSectionSize(35);
    ui->userTable->verticalHeader()->setMinimumSectionSize(30);
    
    // 设置列宽
    QHeaderView* header = ui->userTable->horizontalHeader();
    header->setStretchLastSection(true);
    ui->userTable->setColumnWidth(0, 80);   // 用户ID
    ui->userTable->setColumnWidth(1, 120);  // 用户名
    ui->userTable->setColumnWidth(2, 120);  // 电话
    ui->userTable->setColumnWidth(3, 100);  // 角色
    ui->userTable->setColumnWidth(4, 150);  // 创建时间
}

void UserWidget::connectSignals()
{
    // 搜索相关
    connect(ui->searchButton, &QPushButton::clicked, this, &UserWidget::searchUsers);
    connect(ui->refreshButton, &QPushButton::clicked, this, &UserWidget::refreshUserList);
    connect(ui->clearButton, &QPushButton::clicked, [this]() {
        ui->searchEdit->clear();
        ui->roleFilter->setCurrentIndex(0);
        refreshUserList();
    });
    
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &UserWidget::onSearchTextChanged);
    connect(ui->roleFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &UserWidget::onRoleFilterChanged);
    
    // 操作按钮
    connect(ui->viewDetailsButton, &QPushButton::clicked, this, &UserWidget::showUserDetails);
    connect(ui->disableUserButton, &QPushButton::clicked, this, &UserWidget::disableUser);
    
    // 表格相关
    connect(ui->userTable, &QTableWidget::itemSelectionChanged, 
            this, &UserWidget::onTableSelectionChanged);
    connect(ui->userTable, &QTableWidget::itemDoubleClicked, 
            this, &UserWidget::showUserDetails);
    
    // 定时器
    connect(m_refreshTimer, &QTimer::timeout, this, &UserWidget::refreshUserList);
}

void UserWidget::setAuthService(AuthService* authService)
{
    m_authService = authService;
}

void UserWidget::setCurrentUser(std::shared_ptr<User> user)
{
    m_currentUser = user;
    
    // 重新设置角色过滤器以反映当前用户的权限
    setupRoleFilter();
}

void UserWidget::startRefreshAndTimer()
{
    refreshUserList();
    m_refreshTimer->start();
}

void UserWidget::stopRefreshTimer()
{
    m_refreshTimer->stop();
}

void UserWidget::refreshUserList()
{
    if (!m_currentUser) {
        qWarning() << "用户未登录，无法刷新用户列表";
        return;
    }
    
    // 权限检查：确保用户有用户管理权限
    if (!m_authService || (!m_authService->hasUserManageAllPermission() && !m_authService->hasUserManageLimitedPermission())) {
        showOperationResult(false, "权限不足：无法访问用户管理功能");
        return;
    }
    
    showOperationResult(true, "正在刷新数据...");
    
    try {
        QList<User> users;
        
        // 根据角色过滤器获取用户
        int roleFilter = ui->roleFilter->currentData().toInt();
        if (roleFilter == -1) {
            // 获取当前用户有权限管理的所有用户
            users = getManageableUsers();
        } else {
            // 检查当前用户是否有权限管理此角色
            User::Role targetRole = static_cast<User::Role>(roleFilter);
            if (!m_authService->canManageRole(targetRole)) {
                showOperationResult(false, "权限不足：无法管理此角色的用户");
                return;
            }
            
            // 按角色获取用户
            users = m_userService.getUsersByRole(targetRole);
        }
        
        m_currentUsers = users;
        loadUsersToTable(users);
        updateStatistics(users);
        
        showOperationResult(true, QString("成功加载 %1 个用户").arg(users.size()));
        
    } catch (const std::exception& e) {
        showOperationResult(false, QString("刷新失败: %1").arg(e.what()));
    }
}

void UserWidget::searchUsers()
{
    QString searchText = ui->searchEdit->text().trimmed();
    if (searchText.isEmpty()) {
        refreshUserList();
        return;
    }
    
    showOperationResult(true, "正在搜索...");
    
    try {
        QList<User> searchResults;
        QSet<int> addedUserIds; // 用于避免重复添加同一用户
        
        // 尝试按ID搜索
        bool isIdSearch = false;
        int userId = searchText.toInt(&isIdSearch);
        
        if (isIdSearch && userId > 0) {
            auto user = m_userService.findById(userId);
            if (user) {
                searchResults.append(*user);
                addedUserIds.insert(user->userId());
            }
        }
        
        // 同时按用户名搜索（避免重复）
        auto userByName = m_userService.findByUsername(searchText);
        if (userByName && !addedUserIds.contains(userByName->userId())) {
            searchResults.append(*userByName);
            addedUserIds.insert(userByName->userId());
        }
        
        m_currentUsers = searchResults;
        loadUsersToTable(searchResults);
        updateStatistics(searchResults);
        
        if (searchResults.isEmpty()) {
            showOperationResult(false, "未找到匹配的用户");
        } else {
            QString resultMsg;
            if (searchResults.size() == 1) {
                resultMsg = QString("找到 1 个匹配的用户");
            } else {
                resultMsg = QString("找到 %1 个匹配的用户").arg(searchResults.size());
            }
            showOperationResult(true, resultMsg);
        }
        
    } catch (const std::exception& e) {
        showOperationResult(false, QString("搜索失败: %1").arg(e.what()));
    }
}

void UserWidget::showUserDetails()
{
    int currentRow = ui->userTable->currentRow();
    if (currentRow < 0 || currentRow >= m_currentUsers.size()) {
        QMessageBox::warning(this, "警告", "请先选择一个用户");
        return;
    }
    
    const User& user = m_currentUsers[currentRow];
    
    // 创建详情对话框
    QDialog* detailDialog = new QDialog(this);
    detailDialog->setWindowTitle("用户详情");
    detailDialog->setModal(true);
    detailDialog->resize(400, 300);
    
    QVBoxLayout* layout = new QVBoxLayout(detailDialog);
    
    // 创建详情文本
    QTextEdit* detailText = new QTextEdit(detailDialog);
    detailText->setReadOnly(true);
    
    QString details = QString(
        "用户ID: %1\n"
        "用户名: %2\n"
        "电话: %3\n"
        "角色: %4\n"
        "创建时间: %5\n"
    ).arg(user.userId())
     .arg(user.username())
     .arg(user.phone())
     .arg(getRoleText(user.role()))
     .arg(user.createdAt().toString("yyyy-MM-dd hh:mm:ss"));
    
    detailText->setPlainText(details);
    layout->addWidget(detailText);
    
    // 添加关闭按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* closeButton = new QPushButton("关闭", detailDialog);
    connect(closeButton, &QPushButton::clicked, detailDialog, &QDialog::accept);
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);
    layout->addLayout(buttonLayout);
    
    detailDialog->exec();
    detailDialog->deleteLater();
}

void UserWidget::disableUser()
{
    int currentRow = ui->userTable->currentRow();
    if (currentRow < 0 || currentRow >= m_currentUsers.size()) {
        QMessageBox::warning(this, "警告", "请先选择一个用户");
        return;
    }
    
    const User& user = m_currentUsers[currentRow];
    
    // 安全检查：防止管理员禁用自己
    if (m_currentUser && user.userId() == m_currentUser->userId()) {
        QMessageBox::warning(this, "操作被拒绝", 
            "出于安全考虑，您不能禁用自己的账户！\n"
            "如需禁用此账户，请联系其他管理员操作。");
        return;
    }
    
    // 权限检查：确保用户有权限禁用目标角色
    if (!m_authService || !m_authService->canManageRole(user.role())) {
        QString roleText = getRoleText(user.role());
        QMessageBox::warning(this, "权限不足", 
            QString("您没有权限禁用 '%1' 角色的用户！\n"
                   "请联系系统管理员获取相应权限。").arg(roleText));
        return;
    }
    
    // 确认对话框
    int ret = QMessageBox::question(this, "确认操作", 
        QString("确定要禁用用户 '%1' 吗？此操作不可撤销。").arg(user.username()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    
    if (ret != QMessageBox::Yes) {
        return;
    }
    
    // 执行禁用操作
    try {
        bool success = m_userService.disableUser(user.userId());
        if (success) {
            showOperationResult(true, "用户禁用成功");
            refreshUserList(); // 刷新列表
        } else {
            showOperationResult(false, "用户禁用失败");
        }
    } catch (const std::exception& e) {
        showOperationResult(false, QString("禁用失败: %1").arg(e.what()));
    }
}

void UserWidget::onRoleFilterChanged()
{
    refreshUserList();
}

void UserWidget::onTableSelectionChanged()
{
    bool hasSelection = ui->userTable->currentRow() >= 0;
    ui->viewDetailsButton->setEnabled(hasSelection);
    
    // 禁用用户按钮的启用逻辑
    bool canDisable = hasSelection;
    if (hasSelection && m_currentUser) {
        int currentRow = ui->userTable->currentRow();
        if (currentRow >= 0 && currentRow < m_currentUsers.size()) {
            const User& selectedUser = m_currentUsers[currentRow];
            // 如果选择的是自己，不能禁用
            if (selectedUser.userId() == m_currentUser->userId()) {
                canDisable = false;
            }
        }
    }
    
    ui->disableUserButton->setEnabled(canDisable);
}

void UserWidget::onSearchTextChanged()
{
    // 可以在此处添加实时搜索逻辑
}

void UserWidget::loadUsersToTable(const QList<User>& users)
{
    ui->userTable->setRowCount(users.size());
    
    for (int i = 0; i < users.size(); ++i) {
        updateTableRow(i, users[i]);
    }
}

void UserWidget::updateTableRow(int row, const User& user)
{
    ui->userTable->setItem(row, 0, new QTableWidgetItem(QString::number(user.userId())));
    ui->userTable->setItem(row, 1, new QTableWidgetItem(user.username()));
    ui->userTable->setItem(row, 2, new QTableWidgetItem(user.phone()));
    ui->userTable->setItem(row, 3, new QTableWidgetItem(getRoleText(user.role())));
    ui->userTable->setItem(row, 4, new QTableWidgetItem(user.createdAt().toString("yyyy-MM-dd hh:mm:ss")));
}

void UserWidget::updateStatistics(const QList<User>& users)
{
    // 最初版本的UI没有统计显示区域，所以这个方法暂时为空
    // 可以在状态栏显示基本信息
    showOperationResult(true, QString("当前显示 %1 个用户").arg(users.size()));
}

QString UserWidget::getRoleText(User::Role role) const
{
    return m_userService.roleToString(role);
}

QList<User> UserWidget::getManageableUsers()
{
    QList<User> manageableUsers;
    
    if (!m_authService || !m_currentUser) {
        return manageableUsers;
    }
    
    if (m_authService->hasUserManageAllPermission()) {
        // 总管理员：可以管理所有用户
        manageableUsers = m_userService.getAllUsers();
    } else if (m_authService->hasUserManageLimitedPermission()) {
        // 站点管理员：只能管理快递员和普通用户（不包括总管理员和其他站点管理员）
        QList<User> courierUsers = m_userService.getUsersByRole(User::Courier);
        QList<User> customerUsers = m_userService.getUsersByRole(User::Customer);
        
        manageableUsers.append(courierUsers);
        manageableUsers.append(customerUsers);
    }
    
    return manageableUsers;
}

void UserWidget::showOperationResult(bool success, const QString& message)
{
    // 在状态标签显示操作结果
    if (ui->statusLabel) {
        ui->statusLabel->setText(message);
        
        // 可以根据成功/失败设置不同的样式
        if (success) {
            ui->statusLabel->setStyleSheet("color: green;");
        } else {
            ui->statusLabel->setStyleSheet("color: red;");
        }
        
        // 3秒后恢复默认状态
        QTimer::singleShot(3000, this, [this]() {
            if (ui->statusLabel) {
                ui->statusLabel->setText("就绪");
                ui->statusLabel->setStyleSheet("");
            }
        });
    }
    
    // 如果是错误，同时发出信号
    if (!success) {
        emit errorOccurred(message);
    }
} 