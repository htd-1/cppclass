#ifndef REGISTERDIALOG_H
#define REGISTERDIALOG_H

#include <QDialog>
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
#include <QRegularExpressionValidator>
#include "../../service/authservice.h"
#include "../../domain/User.h"

/**
 * @brief 用户注册对话框
 * 
 * 提供用户注册功能，包括：
 * - 用户名、密码、手机号输入
 * - 角色选择
 * - 输入验证
 * - 注册状态显示
 */
class RegisterDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterDialog(QWidget *parent = nullptr);
    explicit RegisterDialog(AuthService* authService, QWidget *parent = nullptr);
    ~RegisterDialog() = default;

    /**
     * @brief 设置认证服务
     * @param authService 认证服务实例
     */
    void setAuthService(AuthService* authService);

    /**
     * @brief 重置注册表单
     */
    void resetForm();

    /**
     * @brief 设置注册状态
     * @param isLoading 是否正在注册
     */
    void setRegisterState(bool isLoading);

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

public slots:
    /**
     * @brief 执行注册
     */
    void performRegister();

signals:
    /**
     * @brief 注册成功信号
     * @param username 用户名
     * @param role 用户角色
     */
    void registerSuccess(const QString& username, User::Role role);

    /**
     * @brief 注册失败信号
     * @param error 错误信息
     */
    void registerFailed(const QString& error);

private slots:
    /**
     * @brief 处理注册按钮点击
     */
    void onRegisterClicked();

    /**
     * @brief 处理取消按钮点击
     */
    void onCancelClicked();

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
     * @brief 验证用户名格式
     * @return 用户名是否有效
     */
    bool isUsernameValid() const;

    /**
     * @brief 验证密码强度
     * @return 密码是否有效
     */
    bool isPasswordValid() const;

    /**
     * @brief 验证手机号格式
     * @return 手机号是否有效
     */
    bool isPhoneValid() const;

    // UI组件
    QVBoxLayout* m_mainLayout;
    QFrame* m_registerFrame;
    QFormLayout* m_formLayout;
    
    QLabel* m_titleLabel;
    QLabel* m_subtitleLabel;
    
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QLineEdit* m_confirmPasswordEdit;
    QLineEdit* m_phoneEdit;
    QComboBox* m_roleCombo;
    QCheckBox* m_agreementCheckBox;
    
    QPushButton* m_registerButton;
    QPushButton* m_cancelButton;
    
    QLabel* m_statusLabel;
    QProgressBar* m_progressBar;
    
    // 验证器
    QRegularExpressionValidator* m_phoneValidator;
    QRegularExpressionValidator* m_usernameValidator;
    
    // 业务逻辑
    AuthService* m_authService;
    QTimer* m_statusTimer;
    
    // 状态
    bool m_isLoading;
};

#endif // REGISTERDIALOG_H 