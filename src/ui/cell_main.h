/**
 * @file cell_main.h
 * @brief 快递管理系统主窗口头文件
 * @details 定义系统主窗口类，实现完整的用户界面框架和业务逻辑控制
 * @author
 * @date
 * @version
 * 
 * 系统架构：
 * - 基于Qt的MVC架构设计
 * - 模块化组件设计（登录、仪表盘、快件管理、异常管理、用户管理）
 * - 状态机模式管理登录状态和界面切换
 * - 观察者模式处理组件间通信
 * - 服务层抽象业务逻辑
 * 
 * 核心功能：
 * - 用户认证和权限管理（基于角色的权限控制）
 * - 多标签页界面管理（仪表盘、快件、异常、用户管理）
 * - 系统托盘集成和后台运行支持
 * - 个性化背景设置和纯享模式
 * - 实时数据刷新和状态同步
 * - 窗口状态保存和恢复
 * 
 * 界面特性：
 * - 响应式布局设计，支持窗口缩放
 * - 深色主题UI设计，符合现代审美
 * - 自定义背景图片支持，包含虚化和透明度控制
 * - 纯享模式（Cinema Mode）一键切换
 * - 状态栏实时信息显示
 * - 系统通知集成
 * 
 * 技术实现：
 * - Qt6框架，基于QMainWindow
 * - QStackedWidget实现页面切换
 * - QTabWidget实现功能模块组织
 * - QSystemTrayIcon实现系统托盘
 * - QSettings实现配置持久化
 * - 信号槽机制实现组件解耦
 * - 事件过滤器处理复杂交互
 * 
 * 权限体系：
 * - 管理员（Admin）：完整系统控制权限
 * - 站点管理（Manager）：快件和用户管理权限
 * - 快递员（Courier）：快件操作权限
 * - 普通用户（Customer）：个人快件查看权限
 * 
 * 模块关系：
 * - AuthService：认证服务，管理用户登录状态
 * - PackageWidget：快件管理模块
 * - DashboardWidget：数据仪表盘模块
 * - AnomalyWidget：异常管理模块  
 * - UserWidget：用户管理模块
 * - SettingsDialog：系统设置对话框
 */

#ifndef CELL_MAIN_H
#define CELL_MAIN_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QMenuBar>
#include <QStatusBar>
#include <QAction>
#include <QLabel>
#include <QTimer>
#include <QSplitter>
#include <QDockWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QPushButton>
#include <QProgressBar>
#include <QSystemTrayIcon>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QMouseEvent>
#include "widgets/LoginWidget.h"
#include "widgets/PackageWidget.h"
#include "widgets/DashboardWidget.h"
#include "widgets/AnomalyWidget.h"
#include "widgets/UserWidget.h"
#include "widgets/RegisterDialog.h"
#include "../service/authservice.h"
#include "../domain/user.h"
#include "../domain/package.h"

// 前向声明
class SettingsDialog;

QT_BEGIN_NAMESPACE
namespace Ui {
class Cell_Main;
}
QT_END_NAMESPACE

/**
 * @class Cell_Main
 * @brief 快递管理系统主窗口类
 * @details 系统的核心控制器类，负责整个应用程序的生命周期管理
 * 
 * 设计理念：
 * - 单一职责：专注于界面组织和状态管理
 * - 开闭原则：易于扩展新的功能模块
 * - 依赖倒置：依赖抽象服务接口而非具体实现
 * - 组合优于继承：通过组合各功能组件实现复杂功能
 * 
 * 状态管理：
 * - 登录状态：未登录 → 登录中 → 已登录 → 登出
 * - 界面状态：登录页面 ↔ 主应用界面
 * - 模块状态：仪表盘 ↔ 快件管理 ↔ 异常管理 ↔ 用户管理
 * - 显示状态：正常显示 ↔ 最小化到托盘 ↔ 纯享模式
 * 
 * 组件关系：
 * - 拥有所有功能模块的实例
 * - 作为模块间通信的协调者
 * - 统一管理用户权限和状态同步
 * - 处理全局事件和异常情况
 * 
 * 生命周期：
 * 1. 构造阶段：创建UI组件、初始化服务、加载配置
 * 2. 登录阶段：显示登录界面、验证用户身份
 * 3. 运行阶段：显示主界面、响应用户操作、处理业务逻辑
 * 4. 销毁阶段：保存配置、清理资源、安全退出
 * 
 * 扩展点：
 * - 新增功能模块：继承QWidget，实现标准接口
 * - 新增权限角色：修改User::Role枚举和权限检查逻辑
 * - 新增背景主题：扩展背景设置和样式系统
 * - 新增通知方式：扩展showNotification方法
 */
class Cell_Main : public QMainWindow
{
    Q_OBJECT

public:
    Cell_Main(QWidget *parent = nullptr);
    ~Cell_Main();

    /**
     * @brief 显示登录界面
     */
    void showLoginPage();

    /**
     * @brief 显示主应用界面
     */
    void showMainApplication();

protected:
    /**
     * @brief 关闭事件处理
     */
    //void closeEvent(QCloseEvent *event) override;

    /**
     * @brief 窗口状态变化事件
     */
    //void changeEvent(QEvent *event) override;

    /**
     * @brief 窗口大小变化事件
     */
    void resizeEvent(QResizeEvent *event) override;

    /**
     * @brief 事件过滤器 - 处理纯享模式按钮的鼠标事件
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

    /**
     * @brief 鼠标移动事件 - 处理纯享模式按钮的显示隐藏
     */
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    /**
     * @brief 处理用户登录成功
     * @param username 用户名
     * @param role 用户角色
     */
    void onLoginSuccess(const QString& username, User::Role role);

    /**
     * @brief 处理用户登录失败
     * @param error 错误信息
     */
    void onLoginFailed(const QString& error);

    /**
     * @brief 处理注册请求
     */
    void onRegisterRequested();

    /**
     * @brief 处理注册成功
     * @param username 用户名
     * @param role 用户角色
     */
    void onRegisterSuccess(const QString& username, User::Role role);

    /**
     * @brief 处理注册失败
     * @param error 错误信息
     */
    void onRegisterFailed(const QString& error);

    /**
     * @brief 处理登出
     */
    void onLogout();

    /**
     * @brief 切换到仪表盘
     */
    void switchToDashboard();

    /**
     * @brief 切换到快件管理
     */
    void switchToPackageManagement();

    /**
     * @brief 切换到异常管理
     */
    void switchToAnomalyManagement();

    /**
     * @brief 切换到用户管理
     */
    void switchToUserManagement();

    /**
     * @brief 显示系统设置
     */
    void showSettings();

    /**
     * @brief 显示关于对话框
     */
    void showAbout();

    /**
     * @brief 处理系统托盘点击
     * @param reason 点击原因
     */
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);

    /**
     * @brief 更新状态栏
     */
    void updateStatusBar();

    /**
     * @brief 刷新数据
     */
    void refreshData();

    /**
     * @brief 清空所有数据
     */
    void onClearAllData();

    /**
     * @brief 处理包裹状态更新
     */
    void onPackageStatusUpdated(const QString& trackingNo, Package::Status newStatus);

    /**
     * @brief 处理包裹创建
     */
    void onPackageCreated(const QString& trackingNo);

    /**
     * @brief 处理包裹状态变更（用于异常管理刷新）
     */
    void onPackageStatusChangedForAnomalyRefresh(const QString& trackingNo, Package::Status oldStatus, Package::Status newStatus);

    /**
     * @brief 处理背景设置变更
     */
    void onBackgroundSettingsChanged(const QString& imagePath, int blurRadius, double opacity);

    /**
     * @brief 切换纯享模式（纯享背景）
     */
    void toggleCinemaMode();

private:
    /**
     * @brief 初始化UI界面
     */
    void initializeUI();

    /**
     * @brief 创建功能组件
     */
    void createWidgets();

    /**
     * @brief 创建状态栏
     */
    void createStatusBar();

    /**
     * @brief 创建系统托盘
     */
    void createSystemTray();

    /**
     * @brief 创建纯享模式按钮
     */
    void createCinemaButton();

    /**
     * @brief 更新纯享模式按钮位置
     */
    void updateCinemaButtonPosition();

    /**
     * @brief 创建导航面板
     */
    QWidget* createNavigationPanel();

    /**
     * @brief 设置应用样式
     */
    void setupStyles();

    /**
     * @brief 连接信号槽
     */
    void connectSignals();

    /**
     * @brief 更新用户界面权限
     * @param role 用户角色
     */
    void updateUIPermissions(User::Role role);

    /**
     * @brief 保存窗口状态
     */
    //void saveWindowState();

    /**
     * @brief 恢复窗口状态
     */
    //void restoreWindowState();

    /**
     * @brief 显示通知消息
     * @param title 标题
     * @param message 消息内容
     */
    void showNotification(const QString& title, const QString& message);

    /**
     * @brief 加载背景设置
     */
    void loadBackgroundSettings();

    /**
     * @brief 应用背景设置
     */
    void applyBackgroundSettings();

    /**
     * @brief 创建背景样式
     */
    QString createBackgroundStyle(const QString& imagePath, int blurRadius, double opacity);
    
    /**
     * @brief 创建包含原始样式的完整背景样式
     */
    QString createBackgroundStyleWithOriginal(const QString& imagePath, int blurRadius, double opacity);

    // UI组件
    Ui::Cell_Main *ui;                    ///< Qt Designer生成的UI界面对象
    
    // 主要容器
    QStackedWidget* m_stackedWidget;      ///< 主界面堆叠容器，用于登录页面和主应用页面切换
    QWidget* m_loginContainer;            ///< 登录页面容器
    QWidget* m_mainContainer;             ///< 主应用页面容器
    QSplitter* m_mainSplitter;            ///< 主界面分割器，用于调整导航面板和内容区域大小
    
    // 功能模块
    LoginWidget* m_loginWidget;           ///< 登录组件，处理用户登录和注册
    DashboardWidget* m_dashboardWidget;  ///< 仪表盘组件，显示系统统计信息
    PackageWidget* m_packageWidget;      ///< 快件管理组件，处理快件CRUD操作
    AnomalyWidget* m_anomalyWidget;      ///< 异常管理组件，处理异常快件
    UserWidget* m_userWidget;            ///< 用户管理组件，管理系统用户
    RegisterDialog* m_registerDialog;    ///< 注册对话框，处理新用户注册
    QTabWidget* m_mainTabWidget;         ///< 主功能标签页容器
    
    // 导航
    QWidget* m_navigationPanel;          ///< 左侧导航面板容器
    QVBoxLayout* m_navLayout;            ///< 导航面板垂直布局
    QPushButton* m_dashboardButton;      ///< 仪表盘导航按钮
    QPushButton* m_packageButton;        ///< 快件管理导航按钮
    QPushButton* m_userButton;           ///< 用户管理导航按钮
    QPushButton* m_settingsButton;       ///< 设置导航按钮
    QPushButton* m_logoutButton;         ///< 登出导航按钮
    
    // 状态栏组件
    QLabel* m_userInfoLabel;             ///< 当前用户信息显示标签
    QLabel* m_statusLabel;               ///< 系统状态信息显示标签
    QLabel* m_timeLabel;                 ///< 当前时间显示标签
    QProgressBar* m_progressBar;         ///< 操作进度条
    
    // 系统托盘
    QSystemTrayIcon* m_trayIcon;         ///< 系统托盘图标
    QMenu* m_trayMenu;                   ///< 托盘右键菜单
    QAction* m_showAction;               ///< 显示窗口托盘菜单项
    QAction* m_hideAction;               ///< 隐藏窗口托盘菜单项
    QAction* m_quitAction;               ///< 退出程序托盘菜单项
    
    // 定时器
    QTimer* m_statusTimer;               ///< 状态栏更新定时器
    QTimer* m_timeTimer;                 ///< 时间显示更新定时器
    
    // 业务逻辑
    AuthService* m_authService;          ///< 认证服务，管理用户登录状态和权限
    std::shared_ptr<User> m_currentUser; ///< 当前登录用户对象
    
    // 状态
    bool m_isLoggedIn;                   ///< 用户登录状态标志
    QString m_currentModule;             ///< 当前激活的功能模块名称
    
    // 设置对话框
    SettingsDialog* m_settingsDialog;   ///< 系统设置对话框实例
    
    // 背景设置
    QString m_backgroundImagePath;       ///< 当前背景图片文件路径
    int m_backgroundBlurRadius;          ///< 背景虚化半径（像素）
    double m_backgroundOpacity;          ///< 背景透明度（0.0-1.0）
    bool m_backgroundEnabled;            ///< 背景图片功能启用状态
    
    // 纯享模式（Cinema Mode）
    bool m_cinemaMode;                   ///< 纯享模式状态标志
    QPushButton* m_cinemaButton;         ///< 纯享模式切换按钮
};

#endif // CELL_MAIN_H
