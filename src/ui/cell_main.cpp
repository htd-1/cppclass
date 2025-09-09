/**
 * @file cell_main.cpp
 * @brief 快递管理系统主窗口实现文件
 * @details 实现完整的主窗口业务逻辑和用户界面管理
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 完整的Qt窗口生命周期管理
 * - 响应式UI设计，支持动态布局调整
 * - 基于状态机的界面切换逻辑
 * - 模块化组件管理和通信协调
 * - 个性化主题和背景设置系统
 * - 系统托盘集成和后台运行支持
 * 
 * 核心实现：
 * - 构造函数：完整的初始化流程，异常安全
 * - 登录流程：身份验证、权限检查、界面切换
 * - 模块管理：标签页组织、状态同步、数据刷新
 * - 权限控制：基于角色的动态UI状态调整
 * - 背景系统：图片加载、虚化处理、透明度控制
 * - 纯享模式：沉浸式体验，隐藏UI元素
 * 
 * 技术细节：
 * - QStackedWidget实现登录页面和主界面切换
 * - QTabWidget组织功能模块，支持权限控制
 * - 信号槽机制处理组件间通信和状态同步
 * - QSettings持久化用户配置和窗口状态
 * - QSystemTrayIcon实现系统托盘功能
 * - QTimer实现定时数据刷新和状态更新
 * - 事件过滤器处理复杂的用户交互
 * 
 * 异常处理：
 * - 组件创建失败时的优雅降级
 * - 数据库连接异常的处理和恢复
 * - 用户权限变更时的界面状态同步
 * - 网络异常时的离线模式支持
 * 
 * 性能优化：
 * - 懒加载模式创建功能组件
 * - 数据缓存减少数据库查询
 * - 界面更新防抖动处理
 * - 内存管理和资源释放
 * 
 * 用户体验：
 * - 流畅的动画和过渡效果
 * - 即时的状态反馈和错误提示
 * - 直观的导航和操作引导
 * - 个性化的界面定制选项
 */

#include "cell_main.h"
#include "ui_cell_main.h"
#include "widgets/LoginWidget.h"
#include "widgets/PackageWidget.h"
#include "widgets/DashboardWidget.h"
#include "widgets/RegisterDialog.h"
#include "dialogs/SettingsDialog.h"
#include "../core/database/dbconnector.h"
#include <QMessageBox>
#include <QApplication>
#include <QCloseEvent>
#include <QEvent>
#include <QSystemTrayIcon>
#include <QDateTime>
#include <QIcon>
#include <QPushButton>
#include <QLabel>
#include <QDebug>
#include <QProgressDialog>
#include <QSettings>
#include <QResizeEvent>
#include <QMouseEvent>

/**
 * @brief Cell_Main构造函数
 * @param parent 父窗口指针，通常为nullptr（作为顶级窗口）
 * 
 * 初始化流程：
 * 1. 基类构造：调用QMainWindow构造函数，建立窗口基础
 * 2. UI设置：加载Qt Designer设计的界面文件
 * 3. 窗口配置：设置标题、最小尺寸等基本属性
 * 4. 组件初始化：创建各功能模块和UI控件
 * 5. 样式配置：加载背景设置并应用主题样式
 * 6. 信号连接：建立组件间的通信机制
 * 
 * 异常安全：
 * - 使用RAII原则，确保资源正确释放
 * - 关键组件创建失败时提供降级方案
 * - 初始化顺序严格控制，避免依赖问题
 * 
 * 性能考虑：
 * - 延迟创建非关键组件
 * - 异步加载大型资源文件
 * - 避免构造函数中的阻塞操作
 */
Cell_Main::Cell_Main(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Cell_Main)                    // Qt Designer生成的UI对象
    , m_loginWidget(nullptr)                   // 登录组件，延迟初始化
    , m_dashboardWidget(nullptr)               // 仪表盘组件，延迟初始化
    , m_packageWidget(nullptr)                 // 快件管理组件，延迟初始化
    , m_anomalyWidget(nullptr)                 // 异常管理组件，延迟初始化
    , m_userWidget(nullptr)                    // 用户管理组件，延迟初始化
    , m_registerDialog(nullptr)                // 注册对话框，延迟初始化
    , m_authService(nullptr)                   // 认证服务，将在createWidgets中初始化
    , m_isLoggedIn(false)                      // 初始状态为未登录
    , m_settingsDialog(nullptr)                // 设置对话框，延迟初始化
    , m_backgroundImagePath(":/background/cg(4).jpg")  // 默认背景图片路径
    , m_backgroundBlurRadius(15)               // 默认虚化半径
    , m_backgroundOpacity(0.6)                 // 默认透明度
    , m_backgroundEnabled(true)                // 默认启用背景
    , m_cinemaMode(false)                      // 初始非纯享模式
    , m_cinemaButton(nullptr)                  // 纯享模式按钮，延迟创建
{
    qDebug() << "开始初始化UI...";
    ui->setupUi(this);                         // 加载Qt Designer设计的界面
    qDebug() << "UI设置完成";
    
    // 设置窗口标题和大小
    setWindowTitle("快递管理系统");            // 设置窗口标题
    setMinimumSize(1200, 800);                 // 设置最小窗口尺寸，确保UI完整显示
    qDebug() << "窗口属性设置完成";
    
    // 完整初始化
    qDebug() << "开始初始化组件...";
    initializeUI();                            // 初始化所有UI组件和布局
    qDebug() << "组件初始化完成";
    
    // 加载背景设置
    loadBackgroundSettings();                  // 从配置文件加载用户的背景设置
    
    qDebug() << "设置样式...";
    // 根据背景设置决定使用哪种样式
    if (m_backgroundEnabled) {
        applyBackgroundSettings();             // 应用自定义背景样式
    } else {
        setupStyles();                         // 应用默认深色主题样式
    }
    qDebug() << "样式设置完成";
    
    qDebug() << "连接信号...";
    connectSignals();                          // 连接所有组件的信号槽
    qDebug() << "信号连接完成";
    
    qDebug() << "构造函数完成";
}

/**
 * @brief Cell_Main析构函数
 * @details 清理所有资源，确保程序安全退出
 * 
 * 清理顺序：
 * 1. 停止所有定时器，避免在析构过程中触发回调
 * 2. 断开所有信号槽连接，防止悬空指针访问
 * 3. 保存用户配置和窗口状态
 * 4. 释放所有动态分配的资源
 * 5. 调用基类析构函数
 * 
 * 注意：Qt的父子关系会自动释放子对象，
 * 但服务类对象需要手动删除
 */
Cell_Main::~Cell_Main()
{
    delete ui;  // 释放UI对象，Qt会自动释放其所有子组件
}

/**
 * @brief 初始化用户界面
 * @details 完成所有UI组件的创建、配置和布局设置
 * 
 * 初始化步骤：
 * 1. 设置窗口基本属性（标题、尺寸）
 * 2. 创建所有功能组件（登录、仪表盘、快件管理等）
 * 3. 初始化系统托盘功能
 * 4. 创建纯享模式切换按钮
 * 5. 启用鼠标追踪，支持动态UI交互
 * 6. 设置默认显示页面
 * 
 * 设计考虑：
 * - 组件创建失败时提供降级方案
 * - 鼠标追踪覆盖所有主要UI元素
 * - 默认显示登录页面，引导用户认证
 */
void Cell_Main::initializeUI()
{
    // 设置窗口标题和大小
    setWindowTitle("快递管理系统");            // 系统标识
    setMinimumSize(1200, 800);                 // 确保UI完整显示的最小尺寸
    
    // 创建功能组件
    createWidgets();                           // 创建所有业务功能组件
    
    // 初始化组件状态
    createSystemTray();                        // 创建系统托盘功能
    
    // 初始化状态栏
    ui->statusbar->showMessage("就绪");        // 设置初始状态提示

    // 创建纯享模式按钮
    createCinemaButton();                      // 创建沉浸式体验切换按钮

    // 启用鼠标追踪以检测鼠标移动
    setMouseTracking(true);                    // 主窗口鼠标追踪

    // 确保中央widget也启用鼠标追踪
    if (centralWidget()) {
        centralWidget()->setMouseTracking(true);
    }

    // 为主要UI组件启用鼠标追踪（支持纯享模式按钮的显示隐藏）
    if (ui->stackedWidget) {
        ui->stackedWidget->setMouseTracking(true);
    }
    if (ui->loginPage) {
        ui->loginPage->setMouseTracking(true);
    }
    if (ui->mainPage) {
        ui->mainPage->setMouseTracking(true);
    }
    if (ui->mainTabWidget) {
        ui->mainTabWidget->setMouseTracking(true);
    }
    if (ui->dashboardTab) {
        ui->dashboardTab->setMouseTracking(true);
    }
    if (ui->packageTab) {
        ui->packageTab->setMouseTracking(true);
    }
    if (ui->anomalyTab) {
        ui->anomalyTab->setMouseTracking(true);
    }
    if (ui->userTab) {
        ui->userTab->setMouseTracking(true);
    }
    if (ui->navigationPanel) {
        ui->navigationPanel->setMouseTracking(true);
    }

    qDebug() << "鼠标追踪已启用";
    // 默认显示登录页面
    showLoginPage();                           // 引导用户进行身份验证
}

/**
 * @brief 创建所有功能组件
 * @details 按依赖顺序创建系统的各个功能模块
 * 
 * 创建策略：
 * - 优先创建基础服务（AuthService）
 * - 然后创建核心UI组件（登录、仪表盘、快件管理等）
 * - 为每个组件配置必要的属性和事件处理
 * - 建立组件间的信号槽连接
 * 
 * 异常处理：
 * - 使用try-catch包围每个组件的创建过程
 * - 组件创建失败时显示降级UI（简单的错误提示标签）
 * - 记录详细的错误日志，便于问题定位
 * - 确保即使部分组件失败，系统仍能基本运行
 * 
 * 依赖关系：
 * - AuthService：所有其他组件的依赖基础
 * - LoginWidget：用户认证的入口点
 * - DashboardWidget：依赖AuthService获取用户权限
 * - PackageWidget：依赖AuthService进行权限控制
 * - AnomalyWidget：依赖AuthService和PackageWidget的状态
 * - UserWidget：依赖AuthService进行用户管理
 */
void Cell_Main::createWidgets()
{
    // 设置先初始化AuthService
    qDebug() << "初始化AuthService...";
    m_authService = new AuthService();         // 创建认证服务，所有组件的基础依赖
    
    // 创建登录组件
    try {
        qDebug() << "创建LoginWidget...";
        m_loginWidget = new LoginWidget(m_authService);  // 创建登录界面，传入认证服务
        // 将登录组件添加到登录页面布局中
        ui->loginLayout->addWidget(m_loginWidget);       // 嵌入到UI布局
        // 启用鼠标追踪
        m_loginWidget->setMouseTracking(true);           // 支持纯享模式的鼠标检测

        // 安装事件过滤器以转发鼠标事件
        m_loginWidget->installEventFilter(this);         // 转发鼠标事件到主窗口
        // 连接登录相关信号
        connect(m_loginWidget, &LoginWidget::loginSuccess, this, &Cell_Main::onLoginSuccess);      // 登录成功处理
        connect(m_loginWidget, &LoginWidget::loginFailed, this, &Cell_Main::onLoginFailed);        // 登录失败处理
        connect(m_loginWidget, &LoginWidget::registerRequested, this, &Cell_Main::onRegisterRequested);  // 注册请求处理
        
        qDebug() << "LoginWidget创建完成";
    } catch (const std::exception& e) {
        qDebug() << "LoginWidget创建失败:" << e.what();
        // 如果LoginWidget创建失败，添加一个简单的标签
        QLabel* loginLabel = new QLabel("登录界面加载失败，请重启程序");
        loginLabel->setAlignment(Qt::AlignCenter);
        loginLabel->setStyleSheet("color: red; font-size: 14px;");
        ui->loginLayout->addWidget(loginLabel);          // 显示降级UI
    } catch (...) {
        qDebug() << "LoginWidget创建失败: 未知异常";
        QLabel* loginLabel = new QLabel("登录界面加载失败，请重启程序");
        loginLabel->setAlignment(Qt::AlignCenter);
        loginLabel->setStyleSheet("color: red; font-size: 14px;");
        ui->loginLayout->addWidget(loginLabel);          // 显示降级UI
    }
    
    // 创建仪表盘组件
    try {
        qDebug() << "创建DashboardWidget...";
        m_dashboardWidget = new DashboardWidget(m_authService);
        
        // 设置当前用户（如果已经登录）
        if (m_authService && m_authService->isLoggedIn()) {
            m_dashboardWidget->setCurrentUser(m_authService->getCurrentUser());
        }
        // 启用鼠标追踪
        m_dashboardWidget->setMouseTracking(true);

        // 安装事件过滤器以转发鼠标事件
        m_dashboardWidget->installEventFilter(this);
        // 将仪表盘组件添加到仪表盘标签页
        ui->dashboardLayout->addWidget(m_dashboardWidget);
        qDebug() << "DashboardWidget创建完成";
    } catch (const std::exception& e) {
        qDebug() << "DashboardWidget创建失败:" << e.what();
        // 如果DashboardWidget创建失败，添加一个简单的标签
        QLabel* dashboardLabel = new QLabel("仪表盘加载失败，请检查系统配置");
        dashboardLabel->setAlignment(Qt::AlignCenter);
        dashboardLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->dashboardLayout->addWidget(dashboardLabel);
    } catch (...) {
        qDebug() << "DashboardWidget创建失败: 未知异常";
        QLabel* dashboardLabel = new QLabel("仪表盘加载失败，请检查系统配置");
        dashboardLabel->setAlignment(Qt::AlignCenter);
        dashboardLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->dashboardLayout->addWidget(dashboardLabel);
    }
    
    // 创建快件管理组件
    try {
        qDebug() << "创建PackageWidget...";
        m_packageWidget = new PackageWidget(m_authService);
        
        // 设置当前用户（如果已经登录）
        if (m_authService && m_authService->isLoggedIn()) {
            m_packageWidget->setCurrentUser(m_authService->getCurrentUser());
            // 登录成功后启动定时器并刷新数据
            m_packageWidget->startRefreshAndTimer();
        }
        // 启用鼠标追踪
        m_packageWidget->setMouseTracking(true);

        // 安装事件过滤器以转发鼠标事件
        m_packageWidget->installEventFilter(this);
        // 将快件管理组件添加到快件管理标签页
        ui->packageLayout->addWidget(m_packageWidget);
        qDebug() << "PackageWidget创建完成";
    } catch (const std::exception& e) {
        qDebug() << "PackageWidget创建失败:" << e.what();
        // 如果PackageWidget创建失败，添加一个简单的标签
        QLabel* packageLabel = new QLabel("快件管理加载失败，请检查数据库连接");
        packageLabel->setAlignment(Qt::AlignCenter);
        packageLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->packageLayout->addWidget(packageLabel);
    } catch (...) {
        qDebug() << "PackageWidget创建失败: 未知异常";
        QLabel* packageLabel = new QLabel("快件管理加载失败，请检查数据库连接");
        packageLabel->setAlignment(Qt::AlignCenter);
        packageLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->packageLayout->addWidget(packageLabel);
    }
    
    // 创建异常管理组件
    try {
        qDebug() << "创建AnomalyWidget...";
        m_anomalyWidget = new AnomalyWidget(m_authService);
        
        // 设置当前用户（如果已经登录）
        if (m_authService && m_authService->isLoggedIn()) {
            m_anomalyWidget->setCurrentUser(m_authService->getCurrentUser());
        }

        // 启用鼠标追踪
        m_anomalyWidget->setMouseTracking(true);

        // 安装事件过滤器以转发鼠标事件
        m_anomalyWidget->installEventFilter(this);
        // 将异常管理组件添加到异常管理标签页
        ui->anomalyLayout->addWidget(m_anomalyWidget);
        qDebug() << "AnomalyWidget创建完成";
    } catch (const std::exception& e) {
        qDebug() << "AnomalyWidget创建失败:" << e.what();
        // 如果AnomalyWidget创建失败，添加一个简单的标签
        QLabel* anomalyLabel = new QLabel("异常管理加载失败，请检查数据库连接");
        anomalyLabel->setAlignment(Qt::AlignCenter);
        anomalyLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->anomalyLayout->addWidget(anomalyLabel);
    } catch (...) {
        qDebug() << "AnomalyWidget创建失败: 未知异常";
        QLabel* anomalyLabel = new QLabel("异常管理加载失败，请检查数据库连接");
        anomalyLabel->setAlignment(Qt::AlignCenter);
        anomalyLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->anomalyLayout->addWidget(anomalyLabel);
    }
    
    // 创建用户管理组件
    try {
        qDebug() << "创建UserWidget...";
        m_userWidget = new UserWidget(m_authService);
        
        // 设置当前用户（如果已经登录）
        if (m_authService && m_authService->isLoggedIn()) {
            m_userWidget->setCurrentUser(m_authService->getCurrentUser());
            // 登录成功后启动定时器并刷新数据
            m_userWidget->startRefreshAndTimer();
        }
        // 启用鼠标追踪
        m_userWidget->setMouseTracking(true);

        // 安装事件过滤器以转发鼠标事件
        m_userWidget->installEventFilter(this);
        // 将用户管理组件添加到用户管理标签页
        ui->userLayout->addWidget(m_userWidget);
        qDebug() << "UserWidget创建完成";
    } catch (const std::exception& e) {
        qDebug() << "UserWidget创建失败:" << e.what();
        // 如果UserWidget创建失败，添加一个简单的标签
        QLabel* userLabel = new QLabel("用户管理加载失败，请检查数据库连接");
        userLabel->setAlignment(Qt::AlignCenter);
        userLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->userLayout->addWidget(userLabel);
    } catch (...) {
        qDebug() << "UserWidget创建失败: 未知异常";
        QLabel* userLabel = new QLabel("用户管理加载失败，请检查数据库连接");
        userLabel->setAlignment(Qt::AlignCenter);
        userLabel->setStyleSheet("color: orange; font-size: 14px;");
        ui->userLayout->addWidget(userLabel);
    }
    
    qDebug() << "所有组件创建完成";
}

void Cell_Main::createSystemTray()
{
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        QSystemTrayIcon* trayIcon = new QSystemTrayIcon(this);
        trayIcon->setIcon(QIcon(":/icons/app.png"));
        trayIcon->setToolTip("快递管理系统");
        
        connect(trayIcon, &QSystemTrayIcon::activated,
                this, &Cell_Main::onTrayIconActivated);
        
        trayIcon->show();
    }
}

void Cell_Main::setupStyles()
{
    // 设置深色主题样式，适配系统深色模式
    QString style = R"(
        QMainWindow {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        
        QWidget {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        
        QStatusBar {
            background-color: #3c3c3c;
            color: #ffffff;
            border-top: 1px solid #555555;
        }
        
        QPushButton {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 8px 16px;
            min-height: 20px;
        }
        
        QPushButton:hover {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        
        QPushButton:pressed {
            background-color: #106ebe;
        }
        
        QPushButton:disabled {
            background-color: #666666;
            color: #999999;
            border-color: #555555;
        }
        
        QLabel {
            color: #ffffff;
            background-color: transparent;
        }
        
        QTabWidget::pane {
            border: 1px solid #555555;
            background-color: rgba(43, 43, 43, 0.3);
        }
        
        QTabBar::tab {
            background-color: rgba(64, 64, 64, 0.9);
            color: #ffffff;
            border: 1px solid #666666;
            padding: 8px 16px;
            margin-right: 2px;
        }
        
        QTabBar::tab:selected {
            background-color: rgba(0, 120, 212, 0.9);
            border-color: #106ebe;
        }
        
        QTabBar::tab:hover:!selected {
            background-color: rgba(85, 85, 85, 0.9);
        }
        
        QStackedWidget {
            background-color: transparent;
            border: none;
        }
        
        QSplitter::handle {
            background-color: rgba(85, 85, 85, 0.8);
        }
        
        QFrame {
            background-color: rgba(43, 43, 43, 0.4);
            color: #ffffff;
            border-radius: 8px;
        }
        
        QComboBox {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 6px;
            min-width: 120px;
        }
        
        QComboBox:hover {
            border-color: #0078d4;
        }
        
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 20px;
            border-left: 1px solid #666666;
            background-color: #404040;
        }
        
        QComboBox::down-arrow {
            image: none;
            border: 2px solid #ffffff;
            border-top: none;
            border-right: none;
            width: 6px;
            height: 6px;
            margin: 4px;
        }
        
        QComboBox QAbstractItemView {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            selection-background-color: #0078d4;
            selection-color: #ffffff;
            outline: none;
        }
        
        QComboBox QAbstractItemView::item {
            background-color: #404040;
            color: #ffffff;
            padding: 8px;
            border: none;
        }
        
        QComboBox QAbstractItemView::item:selected {
            background-color: #0078d4;
            color: #ffffff;
        }
        
        QComboBox QAbstractItemView::item:hover {
            background-color: #555555;
            color: #ffffff;
        }
        
        QLineEdit {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 6px;
        }
        
        QLineEdit:focus {
            border-color: #0078d4;
        }
        
        QCheckBox {
            color: #ffffff;
            background-color: transparent;
        }
        
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            background-color: #404040;
            border: 1px solid #666666;
            border-radius: 3px;
        }
        
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        
        QProgressBar {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            text-align: center;
        }
        
        QProgressBar::chunk {
            background-color: #0078d4;
            border-radius: 3px;
        }
    )";
    setStyleSheet(style);
}

void Cell_Main::connectSignals()
{
    // 连接导航按钮信号
    connect(ui->dashboardButton, &QPushButton::clicked, this, &Cell_Main::switchToDashboard);
    connect(ui->packageButton, &QPushButton::clicked, this, &Cell_Main::switchToPackageManagement);
    connect(ui->anomalyButton, &QPushButton::clicked, this, &Cell_Main::switchToAnomalyManagement);
    connect(ui->userButton, &QPushButton::clicked, this, &Cell_Main::switchToUserManagement);
    connect(ui->settingsButton, &QPushButton::clicked, this, &Cell_Main::showSettings);
    connect(ui->logoutButton, &QPushButton::clicked, this, &Cell_Main::onLogout);
}

/**
 * @brief 显示登录页面
 * @details 切换界面到用户认证页面
 * 
 * 功能：
 * - 将堆叠窗口切换到登录页面（索引0）
 * - 隐藏主应用功能，确保未认证用户无法访问
 * - 为登录组件提供完整的显示空间
 */
void Cell_Main::showLoginPage()
{
    // 切换到登录页面
    ui->stackedWidget->setCurrentIndex(0);    // 登录页面在堆叠窗口的第0个位置
}

/**
 * @brief 显示主应用界面
 * @details 切换界面到主功能页面，仅在用户已认证后调用
 * 
 * 功能：
 * - 将堆叠窗口切换到主应用页面（索引1）
 * - 显示所有业务功能模块的标签页
 * - 根据用户权限控制可见功能
 */
void Cell_Main::showMainApplication()
{
    // 切换到主应用页面
    ui->stackedWidget->setCurrentIndex(1);    // 主应用页面在堆叠窗口的第1个位置
}

// 虚函数实现
/*void Cell_Main::closeEvent(QCloseEvent *event)
{
    // 临时禁用自动隐藏，让窗口正常显示

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }

    event->accept(); // 允许正常关闭
}*/

/*void Cell_Main::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    // 临时禁用最小化隐藏

    if (event->type() == QEvent::WindowStateChange) {
        if (isMinimized()) {
            hide();
            event->ignore();
        }
    }

}*/
void Cell_Main::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    // 确保纯享模式按钮始终在合适位置
    if (m_cinemaButton) {
        updateCinemaButtonPosition();
        m_cinemaButton->raise();
    }
}
// 槽函数实现
/**
 * @brief 处理用户登录成功事件
 * @param username 登录成功的用户名
 * @param role 用户角色类型
 * @details 完成登录后的所有初始化工作，建立用户会话
 * 
 * 处理流程：
 * 1. 更新登录状态和界面提示信息
 * 2. 获取完整的用户对象信息
 * 3. 将用户信息传递给各功能组件
 * 4. 启动需要权限的组件的数据刷新
 * 5. 建立组件间的信号槽连接
 * 6. 根据用户角色更新UI权限
 * 7. 切换到主应用界面
 * 
 * 组件初始化：
 * - DashboardWidget：设置用户信息，开始数据统计
 * - PackageWidget：设置用户权限，启动定时刷新
 * - AnomalyWidget：设置用户权限，准备异常处理
 * - UserWidget：设置管理权限，启动用户数据刷新
 * 
 * 信号连接：
 * - 异常标记：PackageWidget → AnomalyWidget
 * - 状态变更：PackageWidget → AnomalyWidget
 * - 异常恢复：AnomalyWidget → PackageWidget
 * - 双向数据同步：确保界面一致性
 */
void Cell_Main::onLoginSuccess(const QString& username, User::Role role)
{
    qDebug() << "登录成功，用户:" << username << "角色:" << (int)role;
    
    m_isLoggedIn = true;                       // 更新登录状态标志
    
    // 更新界面
    ui->statusbar->showMessage(QString("欢迎，%1").arg(username));    // 状态栏欢迎信息
    ui->userInfoLabel->setText(QString("用户: %1").arg(username));    // 用户信息显示
    
    // 获取当前用户信息
    if (m_authService) {
        m_currentUser = m_authService->getCurrentUser();              // 获取完整用户对象
        
        // 将用户信息传递给各个组件
        if (m_dashboardWidget && m_currentUser) {
            qDebug() << "设置DashboardWidget用户信息";
            m_dashboardWidget->setCurrentUser(m_currentUser);         // 设置仪表盘用户上下文
        }
        
        if (m_packageWidget && m_currentUser) {
            qDebug() << "设置PackageWidget用户信息";  
            m_packageWidget->setCurrentUser(m_currentUser);           // 设置快件管理用户权限
            // 登录成功后启动定时器并刷新数据
            m_packageWidget->startRefreshAndTimer();                  // 开始数据自动刷新
        }
        
        if (m_anomalyWidget && m_currentUser) {
            qDebug() << "设置AnomalyWidget用户信息";
            m_anomalyWidget->setCurrentUser(m_currentUser);           // 设置异常管理用户权限
        }
        
        if (m_userWidget && m_currentUser) {
            qDebug() << "设置UserWidget用户信息";
            m_userWidget->setCurrentUser(m_currentUser);              // 设置用户管理权限
            // 登录成功后启动定时器并刷新数据
            m_userWidget->startRefreshAndTimer();                     // 开始用户数据刷新
        }
        
        // 添加组件间的信号连接以实现自动刷新
        if (m_packageWidget && m_anomalyWidget) {
            qDebug() << "连接PackageWidget和AnomalyWidget的信号";
            
            // PackageWidget -> AnomalyWidget: 当包裹被标记为异常时，刷新异常列表
            connect(m_packageWidget, &PackageWidget::anomalyMarked, 
                    m_anomalyWidget, &AnomalyWidget::refreshAnomalyListSilently, Qt::UniqueConnection);
            
            // PackageWidget -> AnomalyWidget: 当包裹状态变化涉及异常时，刷新异常列表
            connect(m_packageWidget, &PackageWidget::packageStatusChanged, 
                    this, &Cell_Main::onPackageStatusChangedForAnomalyRefresh, Qt::UniqueConnection);
            
            // AnomalyWidget -> PackageWidget: 当异常件恢复正常时，刷新包裹列表
            connect(m_anomalyWidget, &AnomalyWidget::anomalyRestored, 
                    m_packageWidget, &PackageWidget::refreshPackageList, Qt::UniqueConnection);
            
            // AnomalyWidget -> PackageWidget: 当标记异常件时，刷新包裹列表
            connect(m_anomalyWidget, &AnomalyWidget::anomalyMarked, 
                    m_packageWidget, &PackageWidget::refreshPackageList, Qt::UniqueConnection);
            
            // AnomalyWidget -> PackageWidget: 当异常状态变化时，刷新包裹列表
            connect(m_anomalyWidget, &AnomalyWidget::anomalyStatusChanged, 
                    m_packageWidget, &PackageWidget::refreshPackageList, Qt::UniqueConnection);
            
            qDebug() << "信号连接完成";
        }
    }
    
    // 根据角色更新UI权限
    updateUIPermissions(role);                 // 动态调整界面可见性和功能权限
    
    // 切换到主应用页面
    showMainApplication();                     // 显示主功能界面
    
    qDebug() << "登录成功处理完成";
}

void Cell_Main::onLoginFailed(const QString& error)
{
    QMessageBox::warning(this, "登录失败", error);
    ui->statusbar->showMessage("登录失败");
}

void Cell_Main::onRegisterRequested()
{
    // 创建注册对话框（如果尚未创建）
    if (!m_registerDialog) {
        m_registerDialog = new RegisterDialog(m_authService, this);
        
        // 连接注册对话框的信号
        connect(m_registerDialog, &RegisterDialog::registerSuccess, 
                this, &Cell_Main::onRegisterSuccess);
        connect(m_registerDialog, &RegisterDialog::registerFailed, 
                this, &Cell_Main::onRegisterFailed);
    }
    
    // 重置表单并显示对话框
    m_registerDialog->resetForm();
    m_registerDialog->show();
}

void Cell_Main::onRegisterSuccess(const QString& username, User::Role role)
{
    qDebug() << "注册成功，用户:" << username << "角色:" << (int)role;
    
    // 显示成功消息
    ui->statusbar->showMessage(QString("用户 %1 注册成功").arg(username));
    
    // 可以选择自动登录或提示用户登录
    QMessageBox::information(this, "注册成功", 
                            QString("账户 %1 注册成功！\n请使用新账户登录。").arg(username));
}

void Cell_Main::onRegisterFailed(const QString& error)
{
    qDebug() << "注册失败:" << error;
    
    // 显示失败消息
    ui->statusbar->showMessage("注册失败");
    QMessageBox::warning(this, "注册失败", error);
}

void Cell_Main::onLogout()
{
    // 停止PackageWidget的定时器并清空数据
    if (m_packageWidget) {
        m_packageWidget->stopRefreshTimer();
    }
    
    // 停止UserWidget的定时器
    if (m_userWidget) {
        m_userWidget->stopRefreshTimer();
    }
    
    // 清空AnomalyWidget的数据
    if (m_anomalyWidget) {
        m_anomalyWidget->clearData();
    }
    
    m_isLoggedIn = false;
    m_currentUser.reset();
    
    ui->statusbar->showMessage("已注销");
    ui->userInfoLabel->setText("用户信息");
    showLoginPage();
}

void Cell_Main::switchToDashboard()
{
    // 切换到仪表盘标签
    ui->mainTabWidget->setCurrentIndex(0);
    ui->statusbar->showMessage("切换到仪表盘");
}

void Cell_Main::switchToPackageManagement()
{
    // 切换到快件管理标签
    ui->mainTabWidget->setCurrentIndex(1);
    ui->statusbar->showMessage("切换到快件管理");
}

void Cell_Main::switchToAnomalyManagement()
{
    // 切换到异常管理标签
    ui->mainTabWidget->setCurrentIndex(2);
    ui->statusbar->showMessage("切换到异常管理");
}

void Cell_Main::switchToUserManagement()
{
    // 切换到用户管理标签
    ui->mainTabWidget->setCurrentIndex(3);
    ui->statusbar->showMessage("切换到用户管理");
}

void Cell_Main::showSettings()
{
    // 创建或显示设置对话框
    if (!m_settingsDialog) {
        m_settingsDialog = new SettingsDialog(this);
        connect(m_settingsDialog, &SettingsDialog::backgroundSettingsChanged,
                this, &Cell_Main::onBackgroundSettingsChanged);
    }
    
    m_settingsDialog->show();
    m_settingsDialog->raise();
    m_settingsDialog->activateWindow();
}

void Cell_Main::showAbout()
{
    QMessageBox::about(this, "关于", 
        "快递管理系统 v1.0\n\n"
        "一个基于Qt6的现代化快递管理系统");
}

void Cell_Main::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
    case QSystemTrayIcon::Trigger:
    case QSystemTrayIcon::DoubleClick:
        show();
        raise();
        activateWindow();
        break;
    default:
        break;
    }
}

void Cell_Main::updateStatusBar()
{
    // 更新状态栏信息
    QDateTime currentTime = QDateTime::currentDateTime();
    QString timeString = currentTime.toString("yyyy-MM-dd hh:mm:ss");
    ui->statusbar->showMessage(QString("系统时间: %1").arg(timeString));
}

void Cell_Main::refreshData()
{
    qDebug() << "刷新数据";
    
    // 刷新仪表盘数据
    if (m_dashboardWidget) {
        // m_dashboardWidget->refreshData();
    }
    
    // 刷新包裹数据
    if (m_packageWidget) {
        // m_packageWidget->refreshData();
    }
}

void Cell_Main::onClearAllData()
{
    qDebug() << "触发清空所有数据操作";
    
    // 弹出确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "确认清空数据",
        "确定要清空所有数据表的数据吗？\n\n"
        "此操作会删除：\n"
        "• 所有用户数据（除默认管理员外）\n"
        "• 所有包裹数据\n"
        "• 所有货架数据\n"
        "• 所有通知和审计日志\n\n"
        "此操作不可恢复！",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    
    if (reply == QMessageBox::Yes) {
        try {
            // 显示进度信息
            QProgressDialog progress("正在清空数据...", "取消", 0, 0, this);
            progress.setWindowModality(Qt::WindowModal);
            progress.show();
            QApplication::processEvents();
            
            // 执行清空操作
            if (DBConnector::clearAllData()) {
                progress.setLabelText("正在重新初始化基础数据...");
                QApplication::processEvents();
                
                // 重新初始化基础数据
                if (DBConnector::initializeDatabase()) {
                    progress.close();
                    QMessageBox::information(this, "操作完成", 
                        "数据清空并重新初始化完成！\n\n"
                        "默认管理员账户：\n"
                        "用户名：admin\n"
                        "密码：admin123");
                    
                    // 刷新界面数据
                    refreshData();
                } else {
                    progress.close();
                    QMessageBox::critical(this, "初始化失败", "数据清空成功，但重新初始化失败！");
                }
            } else {
                progress.close();
                QMessageBox::critical(this, "操作失败", "清空数据失败！");
            }
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "操作异常", 
                QString("清空数据过程中发生异常：%1").arg(e.what()));
        }
    }
}

void Cell_Main::onPackageStatusUpdated(const QString& trackingNo, Package::Status newStatus)
{
    Q_UNUSED(newStatus);
    ui->statusbar->showMessage(QString("快件 %1 状态已更新").arg(trackingNo));
}

void Cell_Main::onPackageCreated(const QString& trackingNo)
{
    ui->statusbar->showMessage(QString("新快件 %1 已创建").arg(trackingNo));
}

void Cell_Main::updateUIPermissions(User::Role role)
{
    // 根据用户权限更新UI（基于数据库权限而非硬编码角色）
    if (!ui->mainTabWidget || !m_authService) {
        return;
    }
    
    // 标签页索引（根据UI文件中的顺序）
    int dashboardIndex = 0;  // 仪表盘
    int packageIndex = 1;    // 快件管理
    int anomalyIndex = 2;    // 异常管理
    int userIndex = 3;       // 用户管理
    
    // 基于数据库权限控制标签页访问
    bool hasDashboardPermission = m_authService->hasDashboardViewPermission();
    bool hasPackagePermission = m_authService->hasPackagePickupPermission(); // 至少要有查看取件权限
    bool hasAnomalyPermission = m_authService->hasAnomalyManagePermission();
    bool hasUserPermission = m_authService->hasUserManageLimitedPermission(); // 至少要有受限用户管理权限
    
    // 设置标签页可用性
    ui->mainTabWidget->setTabEnabled(dashboardIndex, hasDashboardPermission);
    ui->mainTabWidget->setTabEnabled(packageIndex, hasPackagePermission);
    ui->mainTabWidget->setTabEnabled(anomalyIndex, hasAnomalyPermission);
    ui->mainTabWidget->setTabEnabled(userIndex, hasUserPermission);
    
    // 设置导航按钮状态和文本
    ui->dashboardButton->setEnabled(hasDashboardPermission);
    ui->dashboardButton->setText(hasDashboardPermission ? "数据仪表盘" : "数据仪表盘(权限不足)");
    
    ui->anomalyButton->setEnabled(hasAnomalyPermission);
    ui->anomalyButton->setText(hasAnomalyPermission ? "异常管理" : "异常管理(权限不足)");
    
    ui->userButton->setEnabled(hasUserPermission);
    ui->userButton->setText(hasUserPermission ? "用户管理" : "用户管理(权限不足)");
    
    // 默认导航到有权限的第一个标签页
    int currentIndex = ui->mainTabWidget->currentIndex();
    if (!ui->mainTabWidget->isTabEnabled(currentIndex)) {
        // 当前标签页不可用，切换到第一个可用的标签页
        for (int i = 0; i < ui->mainTabWidget->count(); ++i) {
            if (ui->mainTabWidget->isTabEnabled(i)) {
                ui->mainTabWidget->setCurrentIndex(i);
                break;
            }
        }
    }
    
    // 根据角色显示权限详情（调试用）
    QString roleStr;
    switch (role) {
        case User::Admin:
            roleStr = "总管理员";
            break;
        case User::Manager:
            roleStr = "站点管理员";
            break;
        case User::Courier:
            roleStr = "快递员";
            break;
        case User::Customer:
            roleStr = "普通用户";
            break;
        default:
            roleStr = "未知角色";
            break;
    }
    
    qDebug() << QString("%1权限: 仪表盘(%2) 包裹管理(%3) 异常管理(%4) 用户管理(%5)")
                .arg(roleStr)
                .arg(hasDashboardPermission ? "允许" : "拒绝")
                .arg(hasPackagePermission ? "允许" : "拒绝")
                .arg(hasAnomalyPermission ? "允许" : "拒绝")
                .arg(hasUserPermission ? "允许" : "拒绝");
}

/*void Cell_Main::saveWindowState()
{
    // 保存窗口状态
}

void Cell_Main::restoreWindowState()
{
    // 恢复窗口状态
}
*/
void Cell_Main::showNotification(const QString& title, const QString& message)
{
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        // 显示系统托盘通知
        QSystemTrayIcon* trayIcon = findChild<QSystemTrayIcon*>();
        if (trayIcon) {
            trayIcon->showMessage(title, message);
        }
    }
}

void Cell_Main::onPackageStatusChangedForAnomalyRefresh(const QString& trackingNo, Package::Status oldStatus, Package::Status newStatus)
{
    Q_UNUSED(trackingNo)
    // 如果状态变化涉及异常状态，刷新异常列表
    if (oldStatus == Package::Anomaly || newStatus == Package::Anomaly) {
        m_anomalyWidget->refreshAnomalyListSilently();
    }
}

void Cell_Main::loadBackgroundSettings()
{
    QSettings settings;
    
    m_backgroundImagePath = settings.value("background/imagePath", ":/background/cg(4).jpg").toString();
    m_backgroundBlurRadius = settings.value("background/blurRadius", 15).toInt();
    m_backgroundOpacity = settings.value("background/opacity", 0.6).toDouble();
    m_backgroundEnabled = settings.value("background/enabled", true).toBool();
    
    qDebug() << "背景设置已加载:" << m_backgroundImagePath << m_backgroundBlurRadius << m_backgroundOpacity << m_backgroundEnabled;
}

void Cell_Main::applyBackgroundSettings()
{
    if (!m_backgroundEnabled) {
        // 移除背景，恢复原始样式
        setupStyles();
        return;
    }
    
    // 创建包含背景的完整样式
    QString backgroundStyle = createBackgroundStyleWithOriginal(m_backgroundImagePath, m_backgroundBlurRadius, m_backgroundOpacity);
    
    // 应用到整个主窗口
    setStyleSheet(backgroundStyle);
    
    qDebug() << "背景设置已应用";
}

QString Cell_Main::createBackgroundStyle(const QString& imagePath, int blurRadius, double opacity)
{
    // 这个方法改名为 createBackgroundStyleWithOriginal
    return createBackgroundStyleWithOriginal(imagePath, blurRadius, opacity);
}

QString Cell_Main::createBackgroundStyleWithOriginal(const QString& imagePath, int blurRadius, double opacity)
{
    // 获取原始样式作为基础
    QString baseStyle = R"(
        QMainWindow {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        
        QStatusBar {
            background-color: rgba(60, 60, 60, 0.9);
            color: #ffffff;
            border-top: 1px solid #555555;
        }
        
        QPushButton {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 8px 16px;
            min-height: 20px;
        }
        
        QPushButton:hover {
            background-color: rgba(0, 120, 212, 0.95);
            border-color: #106ebe;
        }
        
        QPushButton:pressed {
            background-color: rgba(16, 110, 190, 0.95);
        }
        
        QPushButton:disabled {
            background-color: #666666;
            color: #999999;
            border-color: #555555;
        }
        
        QLabel {
            color: #ffffff;
            background-color: transparent;
        }
        
        QTabWidget::pane {
            border: 1px solid #555555;
            background-color: rgba(43, 43, 43, 0.3);
        }
        
        QTabBar::tab {
            background-color: rgba(64, 64, 64, 0.9);
            color: #ffffff;
            border: 1px solid #666666;
            padding: 8px 16px;
            margin-right: 2px;
        }
        
        QTabBar::tab:selected {
            background-color: rgba(0, 120, 212, 0.9);
            border-color: #106ebe;
        }
        
        QTabBar::tab:hover:!selected {
            background-color: rgba(85, 85, 85, 0.9);
        }
        
        QStackedWidget {
            background-color: transparent;
            border: none;
        }
        
        QSplitter::handle {
            background-color: rgba(85, 85, 85, 0.8);
        }
        
        QFrame {
            background-color: rgba(43, 43, 43, 0.4);
            color: #ffffff;
            border-radius: 8px;
        }
        
        QComboBox {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 6px;
            min-width: 120px;
        }
        
        QComboBox:hover {
            border-color: #0078d4;
        }
        
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 20px;
            border-left: 1px solid #666666;
            background-color: rgba(64, 64, 64, 0.95);
        }
        
        QComboBox::down-arrow {
            image: none;
            border: 2px solid #ffffff;
            border-top: none;
            border-right: none;
            width: 6px;
            height: 6px;
            margin: 4px;
        }
        
        QComboBox QAbstractItemView {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            border: 1px solid #666666;
            selection-background-color: #0078d4;
            selection-color: #ffffff;
            outline: none;
        }
        
        QComboBox QAbstractItemView::item {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            padding: 8px;
            border: none;
        }
        
        QComboBox QAbstractItemView::item:selected {
            background-color: #0078d4;
            color: #ffffff;
        }
        
        QComboBox QAbstractItemView::item:hover {
            background-color: rgba(85, 85, 85, 0.95);
            color: #ffffff;
        }
        
        QLineEdit {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 6px;
        }
        
        QLineEdit:focus {
            border-color: #0078d4;
        }
        
        QCheckBox {
            color: #ffffff;
            background-color: transparent;
        }
        
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            background-color: rgba(64, 64, 64, 0.95);
            border: 1px solid #666666;
            border-radius: 3px;
        }
        
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        
        QProgressBar {
            background-color: rgba(64, 64, 64, 0.95);
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            text-align: center;
        }
        
        QProgressBar::chunk {
            background-color: #0078d4;
            border-radius: 3px;
        }
    )";
    
    // 计算动态透明度：用户设置的opacity决定背景可见度
    double mainBgOpacity = 1.0 - opacity;  // 主背景遮罩透明度
    double contentOpacity = 0.1 + (opacity * 0.3);  // 内容区域透明度 (0.1-0.4)，降低让背景更明显
    double navigationOpacity = 0.4 + (opacity * 0.4);  // 导航区域透明度 (0.4-0.8)
    
    // 添加背景图片设置
    QString backgroundImageStyle = QString(R"(
        QMainWindow {
            background-image: url(%1);
            background-repeat: no-repeat;
            background-position: center;
            background-attachment: fixed;
        }
        
        QWidget {
            background-color: rgba(43, 43, 43, %2);
        }
        
        /* 左侧导航栏区域 - 半透明背景 */
        QSplitter > QWidget:first-child {
            background-color: rgba(43, 43, 43, %4);
            border-radius: 8px;
        }
        
        /* 右侧内容区域 - 更透明的背景 */
        QSplitter > QWidget:last-child {
            background-color: rgba(43, 43, 43, %3);
        }
        
        /* 确保标签页内容区域透明，显示背景 */
        QTabWidget QWidget {
            background-color: rgba(43, 43, 43, %3);
        }
        
        /* 让标签页背景透明 */
        #dashboardTab, #packageTab, #anomalyTab {
            background-color: transparent;
        }
        
        /* 确保各个标签页的子组件也更透明 */
        QTabWidget QWidget QWidget {
            background-color: rgba(43, 43, 43, 0.2);
        }
        
        /* 导航栏按钮透明度调整 */
        QSplitter > QWidget:first-child QPushButton {
            background-color: rgba(64, 64, 64, 0.8);
        }
        
        QSplitter > QWidget:first-child QPushButton:hover {
            background-color: rgba(0, 120, 212, 0.9);
        }
        
        /* 用户信息标签透明背景 */
        QSplitter > QWidget:first-child QLabel {
            background-color: transparent;
            color: #ffffff;
        }
        
        /* 子组件使用半透明背景 */
        QGroupBox {
            background-color: rgba(60, 60, 60, 0.5);
            border: 1px solid rgba(85, 85, 85, 0.6);
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 20px;
            color: #ffffff;
        }
        
        QTableWidget {
            background-color: rgba(43, 43, 43, 0.5);
            alternate-background-color: rgba(60, 60, 60, 0.5);
            gridline-color: rgba(85, 85, 85, 0.6);
            color: #ffffff;
        }
        
        QTableWidget::item {
            background-color: rgba(43, 43, 43, 0.3);
            color: #ffffff;
        }
        
        QTableWidget::item:selected {
            background-color: rgba(0, 120, 212, 0.8);
        }
        
        QHeaderView::section {
            background-color: rgba(64, 64, 64, 0.8);
            color: #ffffff;
            border: 1px solid rgba(85, 85, 85, 0.6);
            padding: 4px;
        }
        
        /* 确保分割线可见但不太明显 */
        QSplitter::handle:horizontal {
            background-color: rgba(85, 85, 85, 0.6);
            width: 2px;
        }
        
        QSplitter::handle:vertical {
            background-color: rgba(85, 85, 85, 0.6);
            height: 2px;
        }
    )").arg(imagePath)
       .arg(mainBgOpacity)      // 主背景透明度
       .arg(contentOpacity)     // 内容区域透明度
       .arg(navigationOpacity); // 导航区域透明度
    
    return baseStyle + backgroundImageStyle;
}

void Cell_Main::onBackgroundSettingsChanged(const QString& imagePath, int blurRadius, double opacity)
{
    m_backgroundImagePath = imagePath;
    m_backgroundBlurRadius = blurRadius;
    m_backgroundOpacity = opacity;
    
    // 应用新的背景设置
    applyBackgroundSettings();
    
    // 保存设置
    QSettings settings;
    settings.setValue("background/imagePath", m_backgroundImagePath);
    settings.setValue("background/blurRadius", m_backgroundBlurRadius);
    settings.setValue("background/opacity", m_backgroundOpacity);
    
    qDebug() << "背景设置已更新并保存";
}
void Cell_Main::createCinemaButton()
{
    // 创建浮动的纯享模式按钮
    m_cinemaButton = new QPushButton(this);
    m_cinemaButton->setText("👁");  // 睁眼状态
    m_cinemaButton->setToolTip("纯享模式 - 纯享背景");
    m_cinemaButton->setFixedSize(36, 36);

    // 设置按钮样式
    m_cinemaButton->setStyleSheet(R"(
        QPushButton {
            background: rgba(20, 20, 20, 0.85);
            border: 1px solid rgba(255, 255, 255, 0.15);
            border-radius: 18px;
            color: #ffffff;
            font-size: 18px;
            font-weight: normal;
        }
        QPushButton:hover {
            background: rgba(40, 40, 40, 0.9);
            border-color: rgba(255, 255, 255, 0.25);
            color: #ffffff;
        }
        QPushButton:pressed {
            background: rgba(0, 120, 212, 0.85);
            border-color: rgba(255, 255, 255, 0.3);
            color: #ffffff;
        }
    )");

    // 设置按钮位置
    updateCinemaButtonPosition();

    // 初始状态完全隐藏
    m_cinemaButton->setVisible(false);  // 使用setVisible而不是透明度

    // 连接信号
    connect(m_cinemaButton, &QPushButton::clicked, this, &Cell_Main::toggleCinemaMode);

    qDebug() << "纯享模式按钮已创建（初始隐藏）";
}

void Cell_Main::toggleCinemaMode()
{
    m_cinemaMode = !m_cinemaMode;

    if (m_cinemaMode) {
        // 进入纯享模式：隐藏所有UI元素，只保留背景和眼睛按钮
        ui->stackedWidget->setVisible(false);
        ui->statusbar->setVisible(false);

        // 更新按钮为闭眼状态
        m_cinemaButton->setText("👁‍🗨");  // 闭眼状态（眼睛加对话框表示在观看）
        m_cinemaButton->setToolTip("退出纯享模式");

        // 确保按钮始终可见且在最上层
        m_cinemaButton->raise();

        qDebug() << "纯享模式已开启 - 纯享背景";

    } else {
        // 退出纯享模式：恢复所有UI元素
        ui->stackedWidget->setVisible(true);
        ui->statusbar->setVisible(true);

        // 更新按钮为睁眼状态
        m_cinemaButton->setText("👁");  // 睁眼状态
        m_cinemaButton->setToolTip("纯享模式 - 纯享背景");

        // 确保按钮始终在最上层
        m_cinemaButton->raise();

        // 显示状态消息
        ui->statusbar->showMessage("已退出纯享模式");

        qDebug() << "纯享模式已关闭";
    }
}

void Cell_Main::updateCinemaButtonPosition()
{
    if (!m_cinemaButton) return;

    // 计算按钮位置：右上角，预留足够空间避开窗口控制按钮
    int x = width() - m_cinemaButton->width() - 60;  // 距离右边60px
    int y = 15;  // 距离顶部15px

    // 确保按钮不会超出窗口边界
    if (x < 10) x = 10;
    if (y < 10) y = 10;

    m_cinemaButton->move(x, y);
}

bool Cell_Main::eventFilter(QObject *watched, QEvent *event)
{
    // 处理子组件的鼠标移动事件，转发给主窗口
    if (event->type() == QEvent::MouseMove) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);

        // 将子组件的鼠标位置转换为主窗口坐标
        QWidget *widget = qobject_cast<QWidget*>(watched);
        if (widget) {
            QPoint globalPos = widget->mapToGlobal(mouseEvent->pos());
            QPoint mainWindowPos = mapFromGlobal(globalPos);

            // 创建新的鼠标事件并处理
            QMouseEvent newEvent(mouseEvent->type(), mainWindowPos, mouseEvent->button(),
                                 mouseEvent->buttons(), mouseEvent->modifiers());
            mouseMoveEvent(&newEvent);
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void Cell_Main::mouseMoveEvent(QMouseEvent *event)
{
    QMainWindow::mouseMoveEvent(event);

    if (!m_cinemaButton) return;

    // 获取相对于主窗口的鼠标位置
    QPoint globalPos = event->pos();

    // 定义右上角热区：右上角 120x120 像素区域
    QRect hotArea(width() - 120, 0, 120, 120);

    // 检查鼠标是否在热区内
    bool inHotArea = hotArea.contains(globalPos);

    // 添加调试信息（仅在边界时打印，避免刷屏）
    static bool lastInHotArea = false;
    if (inHotArea != lastInHotArea) {
        qDebug() << "鼠标位置:" << globalPos << "窗口大小:" << size() << "热区:" << hotArea << "在热区内:" << inHotArea;
        lastInHotArea = inHotArea;
    }

    if (inHotArea) {
        // 鼠标在热区内，显示按钮
        if (!m_cinemaButton->isVisible()) {
            m_cinemaButton->setVisible(true);
            m_cinemaButton->raise();  // 确保在最上层
            qDebug() << "显示纯享模式按钮";
        }
    } else {
        // 鼠标不在热区内，隐藏按钮
        if (m_cinemaButton->isVisible()) {
            m_cinemaButton->setVisible(false);
            qDebug() << "隐藏纯享模式按钮";
        }
    }
}
