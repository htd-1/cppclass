/**
 * @file RegisterDialog.cpp
 * @brief 用户注册对话框实现文件
 * @details 实现用户账户注册功能的完整界面和业务逻辑
 * @author 快递管理系统开发团队
 * @date 2024
 * @version 1.0
 * 
 * 功能特性：
 * - 完整的用户注册流程
 * - 多重输入验证机制
 * - 实时表单验证
 * - 用户协议确认
 * - 角色选择功能
 * - 深色主题界面
 * - 注册状态显示
 * 
 * 注册流程：
 * 1. 用户填写基本信息（用户名、手机号、密码）
 * 2. 确认密码一致性验证
 * 3. 选择用户角色类型
 * 4. 勾选用户协议确认
 * 5. 提交注册申请
 * 6. 系统验证和账户创建
 * 7. 注册结果反馈
 * 
 * 验证机制：
 * - 用户名格式验证（3-20位字母数字下划线）
 * - 手机号格式验证（11位中国大陆手机号）
 * - 密码强度验证（最少6位字符）
 * - 密码确认一致性验证
 * - 用户协议必选验证
 * - 实时输入状态反馈
 * 
 * 界面设计：
 * - 固定尺寸模态对话框（500x650）
 * - 居中布局设计
 * - 表单式输入控件
 * - 深色主题样式
 * - 状态指示器
 * - 进度条显示
 * 
 * 技术实现：
 * - QRegularExpressionValidator输入验证器
 * - QFormLayout表单布局
 * - AuthService认证服务集成
 * - 深色主题CSS样式表
 * - QTimer状态显示控制
 * - 信号槽通信机制
 * 
 * 安全特性：
 * - 密码加密存储
 * - 输入数据格式验证
 * - 用户名唯一性检查
 * - 手机号格式规范验证
 * - 恶意输入防护
 */

#include "RegisterDialog.h"
#include <QApplication>
#include <QMessageBox>
#include <QRegularExpression>
#include <QGridLayout>
#include <QSpacerItem>
#include <QGraphicsDropShadowEffect>

RegisterDialog::RegisterDialog(QWidget *parent)
    : QDialog(parent)
    , m_mainLayout(nullptr)
    , m_registerFrame(nullptr)
    , m_formLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_subtitleLabel(nullptr)
    , m_usernameEdit(nullptr)
    , m_passwordEdit(nullptr)
    , m_confirmPasswordEdit(nullptr)
    , m_phoneEdit(nullptr)
    , m_roleCombo(nullptr)
    , m_agreementCheckBox(nullptr)
    , m_registerButton(nullptr)
    , m_cancelButton(nullptr)
    , m_statusLabel(nullptr)
    , m_progressBar(nullptr)
    , m_phoneValidator(nullptr)
    , m_usernameValidator(nullptr)
    , m_authService(nullptr)
    , m_statusTimer(new QTimer(this))
    , m_isLoading(false)
{
    initializeUI();
    setupStyles();
    connectSignals();
    resetForm();
}

RegisterDialog::RegisterDialog(AuthService* authService, QWidget *parent)
    : QDialog(parent)
    , m_mainLayout(nullptr)
    , m_registerFrame(nullptr)
    , m_formLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_subtitleLabel(nullptr)
    , m_usernameEdit(nullptr)
    , m_passwordEdit(nullptr)
    , m_confirmPasswordEdit(nullptr)
    , m_phoneEdit(nullptr)
    , m_roleCombo(nullptr)
    , m_agreementCheckBox(nullptr)
    , m_registerButton(nullptr)
    , m_cancelButton(nullptr)
    , m_statusLabel(nullptr)
    , m_progressBar(nullptr)
    , m_phoneValidator(nullptr)
    , m_usernameValidator(nullptr)
    , m_authService(authService)
    , m_statusTimer(new QTimer(this))
    , m_isLoading(false)
{
    initializeUI();
    setupStyles();
    connectSignals();
    resetForm();
}

void RegisterDialog::setAuthService(AuthService* authService)
{
    m_authService = authService;
}

void RegisterDialog::initializeUI()
{
    setWindowTitle("用户注册");
    setFixedSize(500, 650);
    setModal(true);
    
    // 主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(0);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 注册框架
    m_registerFrame = new QFrame();
    m_registerFrame->setFrameStyle(QFrame::NoFrame);
    m_registerFrame->setObjectName("registerFrame");
    
    QVBoxLayout* frameLayout = new QVBoxLayout(m_registerFrame);
    frameLayout->setContentsMargins(40, 40, 40, 40);
    frameLayout->setSpacing(15);
    
    // 标题
    m_titleLabel = new QLabel("账户注册");
    m_titleLabel->setObjectName("titleLabel");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    frameLayout->addWidget(m_titleLabel);
    
    m_subtitleLabel = new QLabel("请填写完整信息创建账户");
    m_subtitleLabel->setObjectName("subtitleLabel");
    m_subtitleLabel->setAlignment(Qt::AlignCenter);
    frameLayout->addWidget(m_subtitleLabel);
    
    frameLayout->addItem(new QSpacerItem(20, 20, QSizePolicy::Minimum, QSizePolicy::Fixed));
    
    // 表单布局
    m_formLayout = new QFormLayout();
    m_formLayout->setSpacing(15);
    m_formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    
    // 用户名输入
    m_usernameEdit = new QLineEdit();
    m_usernameEdit->setPlaceholderText("请输入用户名（3-20个字符）");
    m_usernameEdit->setMinimumHeight(40);
    m_formLayout->addRow("用户名:", m_usernameEdit);
    
    // 手机号输入
    m_phoneEdit = new QLineEdit();
    m_phoneEdit->setPlaceholderText("请输入11位手机号");
    m_phoneEdit->setMinimumHeight(40);
    m_formLayout->addRow("手机号:", m_phoneEdit);
    
    // 密码输入
    m_passwordEdit = new QLineEdit();
    m_passwordEdit->setPlaceholderText("请输入密码（至少6位）");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setMinimumHeight(40);
    m_formLayout->addRow("密码:", m_passwordEdit);
    
    // 确认密码
    m_confirmPasswordEdit = new QLineEdit();
    m_confirmPasswordEdit->setPlaceholderText("请再次输入密码");
    m_confirmPasswordEdit->setEchoMode(QLineEdit::Password);
    m_confirmPasswordEdit->setMinimumHeight(40);
    m_formLayout->addRow("确认密码:", m_confirmPasswordEdit);
    
    // 角色选择
    m_roleCombo = new QComboBox();
    m_roleCombo->addItem("普通用户", static_cast<int>(User::Customer));
    m_roleCombo->addItem("快递员", static_cast<int>(User::Courier));
    m_roleCombo->addItem("站点管理", static_cast<int>(User::Manager));
    m_roleCombo->addItem("系统管理员", static_cast<int>(User::Admin));
    m_roleCombo->setMinimumHeight(40);
    m_formLayout->addRow("角色类型:", m_roleCombo);
    
    frameLayout->addLayout(m_formLayout);
    
    // 用户协议选择框
    m_agreementCheckBox = new QCheckBox("我已阅读并同意用户协议和隐私政策");
    frameLayout->addWidget(m_agreementCheckBox);
    
    frameLayout->addItem(new QSpacerItem(20, 15, QSizePolicy::Minimum, QSizePolicy::Fixed));
    
    // 按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_cancelButton = new QPushButton("取消");
    m_cancelButton->setMinimumHeight(45);
    m_cancelButton->setObjectName("cancelButton");
    buttonLayout->addWidget(m_cancelButton);
    
    m_registerButton = new QPushButton("注册");
    m_registerButton->setMinimumHeight(45);
    m_registerButton->setObjectName("registerButton");
    buttonLayout->addWidget(m_registerButton);
    
    frameLayout->addLayout(buttonLayout);
    
    frameLayout->addItem(new QSpacerItem(20, 10, QSizePolicy::Minimum, QSizePolicy::Fixed));
    
    // 状态标签
    m_statusLabel = new QLabel();
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setObjectName("statusLabel");
    m_statusLabel->setWordWrap(true);
    frameLayout->addWidget(m_statusLabel);
    
    // 进度条
    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_progressBar->setMinimumHeight(4);
    frameLayout->addWidget(m_progressBar);
    
    m_mainLayout->addWidget(m_registerFrame);
    
    // 设置验证器
    m_usernameValidator = new QRegularExpressionValidator(QRegularExpression("^[a-zA-Z0-9_]{3,20}$"), this);
    m_usernameEdit->setValidator(m_usernameValidator);
    
    m_phoneValidator = new QRegularExpressionValidator(QRegularExpression("^1[3-9]\\d{9}$"), this);
    m_phoneEdit->setValidator(m_phoneValidator);
}

void RegisterDialog::setupStyles()
{
    // 设置深色主题样式，适配系统深色模式
    QString styles = R"(
        RegisterDialog {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        
        QFrame#registerFrame {
            background-color: #3c3c3c;
            border: 1px solid #555555;
            border-radius: 12px;
            color: #ffffff;
        }
        
        #titleLabel {
            font-size: 28px;
            font-weight: bold;
            color: #ffffff;
            margin-bottom: 5px;
        }
        
        #subtitleLabel {
            font-size: 14px;
            color: #cccccc;
            margin-bottom: 10px;
        }
        
        QLineEdit {
            border: 2px solid #666666;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 14px;
            background-color: #555555;
            color: #ffffff;
        }
        
        QLineEdit:focus {
            border-color: #0078d4;
            background-color: #4a4a4a;
        }
        
        QLineEdit:hover {
            border-color: #888888;
            background-color: #4a4a4a;
        }
        
        QComboBox {
            border: 2px solid #666666;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 14px;
            background-color: #555555;
            color: #ffffff;
        }
        
        QComboBox:focus {
            border-color: #0078d4;
            background-color: #4a4a4a;
        }
        
        QComboBox:hover {
            border-color: #888888;
            background-color: #4a4a4a;
        }
        
        QComboBox::drop-down {
            border: none;
            background-color: #666666;
            border-top-right-radius: 6px;
            border-bottom-right-radius: 6px;
        }
        
        QComboBox::down-arrow {
            image: url(:/icons/arrow-down.png);
            width: 12px;
            height: 12px;
        }
        
        QComboBox QAbstractItemView {
            background-color: #555555;
            color: #ffffff;
            border: 1px solid #666666;
            selection-background-color: #0078d4;
            outline: none;
        }
        
        QComboBox QAbstractItemView::item {
            padding: 8px;
            color: #ffffff;
        }
        
        QComboBox QAbstractItemView::item:selected {
            background-color: #0078d4;
            color: #ffffff;
        }
        
        QComboBox QAbstractItemView::item:hover {
            background-color: #666666;
            color: #ffffff;
        }
        
        QCheckBox {
            color: #ffffff;
            spacing: 8px;
        }
        
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 2px solid #666666;
            border-radius: 3px;
            background-color: #555555;
        }
        
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #0078d4;
        }
        
        QCheckBox::indicator:checked:pressed {
            background-color: #005fa3;
        }
        
        QPushButton#registerButton {
            background-color: #0078d4;
            color: white;
            border: none;
            border-radius: 8px;
            font-size: 16px;
            font-weight: bold;
            padding: 10px;
        }
        
        QPushButton#registerButton:hover {
            background-color: #106ebe;
        }
        
        QPushButton#registerButton:pressed {
            background-color: #005a9e;
        }
        
        QPushButton#registerButton:disabled {
            background-color: #666666;
            color: #999999;
        }
        
        QPushButton#cancelButton {
            background-color: #666666;
            color: white;
            border: none;
            border-radius: 8px;
            font-size: 14px;
            padding: 10px;
        }
        
        QPushButton#cancelButton:hover {
            background-color: #777777;
        }
        
        QPushButton#cancelButton:pressed {
            background-color: #555555;
        }
        
        QLabel#statusLabel {
            padding: 8px;
            border-radius: 6px;
            font-size: 14px;
        }
        
        QProgressBar {
            border: none;
            background-color: #666666;
            border-radius: 2px;
        }
        
        QProgressBar::chunk {
            background-color: #0078d4;
            border-radius: 2px;
        }
        
        QFormLayout QLabel {
            color: #ffffff;
            font-size: 14px;
            font-weight: bold;
        }
    )";
    
    setStyleSheet(styles);
}

void RegisterDialog::connectSignals()
{
    // 按钮信号
    connect(m_registerButton, &QPushButton::clicked, this, &RegisterDialog::onRegisterClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &RegisterDialog::onCancelClicked);
    
    // 输入验证
    connect(m_usernameEdit, &QLineEdit::textChanged, this, &RegisterDialog::validateInput);
    connect(m_passwordEdit, &QLineEdit::textChanged, this, &RegisterDialog::validateInput);
    connect(m_confirmPasswordEdit, &QLineEdit::textChanged, this, &RegisterDialog::validateInput);
    connect(m_phoneEdit, &QLineEdit::textChanged, this, &RegisterDialog::validateInput);
    connect(m_agreementCheckBox, &QCheckBox::toggled, this, &RegisterDialog::validateInput);
    
    // 回车键注册
    connect(m_confirmPasswordEdit, &QLineEdit::returnPressed, this, &RegisterDialog::onRegisterClicked);
    
    // 状态定时器
    connect(m_statusTimer, &QTimer::timeout, [this]() {
        m_statusLabel->clear();
        m_statusTimer->stop();
    });
}

void RegisterDialog::onRegisterClicked()
{
    if (!isInputValid()) {
        showError("请填写完整且正确的注册信息");
        return;
    }
    
    performRegister();
}

void RegisterDialog::onCancelClicked()
{
    reject();
}

void RegisterDialog::performRegister()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();
    QString confirmPassword = m_confirmPasswordEdit->text();
    QString phone = m_phoneEdit->text().trimmed();
    User::Role role = static_cast<User::Role>(m_roleCombo->currentData().toInt());
    
    // 验证密码一致性
    if (password != confirmPassword) {
        showError("两次输入的密码不一致");
        return;
    }
    
    if (!m_authService) {
        showError("认证服务未初始化");
        return;
    }
    
    setRegisterState(true);
    showSuccess("正在创建账户...");
    
    // 执行注册
    bool registerResult = m_authService->registerUser(username, password, phone, role);
    
    setRegisterState(false);
    
    if (registerResult) {
        showSuccess("注册成功！");
        
        // 延迟发送成功信号并关闭对话框
        QTimer::singleShot(1500, [this, username, role]() {
            emit registerSuccess(username, role);
            accept();
        });
    } else {
        showError("注册失败：用户名可能已存在或其他错误");
    }
}

void RegisterDialog::validateInput()
{
    bool valid = isInputValid();
    m_registerButton->setEnabled(valid && !m_isLoading);
}

bool RegisterDialog::isInputValid() const
{
    return isUsernameValid() && 
           isPasswordValid() && 
           isPhoneValid() && 
           !m_confirmPasswordEdit->text().isEmpty() &&
           m_agreementCheckBox->isChecked();
}

bool RegisterDialog::isUsernameValid() const
{
    QString username = m_usernameEdit->text().trimmed();
    return !username.isEmpty() && username.length() >= 3 && username.length() <= 20;
}

bool RegisterDialog::isPasswordValid() const
{
    QString password = m_passwordEdit->text();
    return !password.isEmpty() && password.length() >= 6;
}

bool RegisterDialog::isPhoneValid() const
{
    QString phone = m_phoneEdit->text().trimmed();
    QRegularExpression phoneRegex("^1[3-9]\\d{9}$");
    return phoneRegex.match(phone).hasMatch();
}

void RegisterDialog::resetForm()
{
    m_usernameEdit->clear();
    m_passwordEdit->clear();
    m_confirmPasswordEdit->clear();
    m_phoneEdit->clear();
    m_roleCombo->setCurrentIndex(0); // 默认选择普通用户
    m_agreementCheckBox->setChecked(false);
    m_statusLabel->clear();
    m_isLoading = false;
    m_progressBar->setVisible(false);
    validateInput();
}

void RegisterDialog::setRegisterState(bool isLoading)
{
    m_isLoading = isLoading;
    m_registerButton->setEnabled(!isLoading && isInputValid());
    m_cancelButton->setEnabled(!isLoading);
    m_usernameEdit->setEnabled(!isLoading);
    m_passwordEdit->setEnabled(!isLoading);
    m_confirmPasswordEdit->setEnabled(!isLoading);
    m_phoneEdit->setEnabled(!isLoading);
    m_roleCombo->setEnabled(!isLoading);
    m_agreementCheckBox->setEnabled(!isLoading);
    
    m_progressBar->setVisible(isLoading);
    if (isLoading) {
        m_progressBar->setRange(0, 0); // 无限进度条
    }
}

void RegisterDialog::showError(const QString& message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(
        "#statusLabel { "
        "color: #e53e3e; "
        "background-color: #fed7d7; "
        "border: 1px solid #feb2b2; "
        "}"
    );
    
    // 5秒后自动清除消息
    m_statusTimer->start(5000);
}

void RegisterDialog::showSuccess(const QString& message)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(
        "#statusLabel { "
        "color: #38a169; "
        "background-color: #c6f6d5; "
        "border: 1px solid #9ae6b4; "
        "}"
    );
    
    // 3秒后自动清除消息
    m_statusTimer->start(3000);
} 