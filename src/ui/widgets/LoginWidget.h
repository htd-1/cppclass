#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QComboBox>
#include <QCheckBox>
#include <QProgressBar>
#include <QTimer>
#include "../../service/authservice.h"
#include "../../domain/User.h"

/**
 * @brief 登录界面组件
 * 
 * 提供用户登录功能，包括：
 * - 用户名和密码输入
 * - 角色选择（可选）
 * - 记住密码功能
 * - 登录状态显示
 * - 登录验证和错误提示
 */
class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWidget(QWidget *parent = nullptr);
    explicit LoginWidget(AuthService* authService, QWidget *parent = nullptr);
    ~LoginWidget() = default;

    /**
     * @brief 设置认证服务
     * @param authService 认证服务实例
     */
    void setAuthService(AuthService* authService);

    /**
     * @brief 重置登录表单
     */
    void resetForm();

    /**
     * @brief 设置登录状态
     * @param isLoading 是否正在登录
     */
    void setLoginState(bool isLoading);

public slots:
    /**
     * @brief 执行登录
     */
    void performLogin();

    /**
     * @brief 显示错误信息
     * @param message 错误消息
     */
    void showError(const QString& message);

    /**
     * @brief 显示成功信息
     * @param message 成功消息
     */
    void showSuccess(const QString& message);

signals:
    /**
     * @brief 登录成功信号
     * @param username 用户名
     * @param role 用户角色
     */
    void loginSuccess(const QString& username, User::Role role);

    /**
     * @brief 登录失败信号
     * @param error 错误信息
     */
    void loginFailed(const QString& error);

    /**
     * @brief 请求注册信号
     */
    void registerRequested();

private slots:
    /**
     * @brief 处理登录按钮点击
     */
    void onLoginClicked();

    /**
     * @brief 处理注册链接点击
     */
    void onRegisterClicked();

    /**
     * @brief 处理记住密码状态变化
     * @param checked 是否勾选
     */
    void onRememberPasswordChanged(bool checked);

    /**
     * @brief 输入框内容变化时的验证
     */
    void validateInput();

private:
    /**
     * @brief 初始化UI界面
     */
    void initializeUI();

    /**
     * @brief 设置样式
     */
    void setupStyles();

    /**
     * @brief 连接信号槽
     */
    void connectSignals();

    /**
     * @brief 验证输入是否有效
     * @return 输入是否有效
     */
    bool isInputValid() const;

    /**
     * @brief 加载保存的凭据
     */
    void loadSavedCredentials();

    /**
     * @brief 保存凭据
     */
    void saveCredentials();

    // UI组件
    QVBoxLayout* m_mainLayout;
    QFrame* m_loginFrame;
    QFormLayout* m_formLayout;
    
    QLabel* m_titleLabel;
    QLabel* m_subtitleLabel;
    
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QComboBox* m_roleCombo;
    QCheckBox* m_rememberCheckBox;
    
    QPushButton* m_loginButton;
    QPushButton* m_registerButton;
    
    QLabel* m_statusLabel;
    QProgressBar* m_progressBar;
    
    // 业务逻辑
    AuthService* m_authService;
    QTimer* m_statusTimer;
    
    // 状态
    bool m_isLoading;
};

#endif // LOGINWIDGET_H 