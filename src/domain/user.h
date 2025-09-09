/**
 * @file user.h
 * @brief 用户领域模型头文件
 * @details 定义快递管理系统的用户实体和权限控制
 * @author
 * @date
 * @version
 * 
 * 领域特色：
 * - 核心业务实体：表示系统中的用户及其属性
 * - 角色权限体系：支持Admin、Manager、Courier、Customer四种角色
 * - 安全密码管理：使用盐值+哈希的安全密码存储方案
 * - 灵活权限控制：基于数据库权限表的细粒度权限管理
 * - 业务规则封装：用户相关的业务逻辑和验证规则
 * 
 * 设计理念：
 * - 领域驱动设计（DDD）：将用户业务逻辑封装在领域对象中
 * - 单一职责原则：专注于用户相关的业务逻辑
 * - 安全优先：密码加密、权限验证、数据验证
 * - 扩展性良好：支持新增权限类型和角色扩展
 * 
 * 核心功能：
 * - 用户身份管理：用户名、手机号、角色等基本信息
 * - 密码安全管理：密码加密存储、验证、更新
 * - 权限控制体系：基于角色和数据库权限的双重控制
 * - 业务规则验证：手机号格式、用户名规则等验证
 */

#ifndef USER_H
#define USER_H

//#include <QObject>
#include <QDateTime>
#include <QCryptographicHash>
#include <QString>
#include <QByteArray>

/**
 * @brief 用户领域模型类
 * @details 快递管理系统的核心用户实体，管理用户身份、权限和安全
 * 
 * 职责范围：
 * - 用户基本信息管理（用户名、手机号、角色、创建时间）
 * - 密码安全管理（加密存储、验证、更新）
 * - 权限控制（基于角色的权限检查、数据库权限验证）
 * - 业务规则验证（数据格式验证、业务逻辑检查）
 * 
 * 安全特性：
 * - 密码盐值加密：使用UUID生成盐值，Blake2b_512哈希算法
 * - 权限细粒度控制：支持包裹管理、用户管理、异常管理等多种权限
 * - 角色层次管理：Admin > Manager > Courier > Customer
 * - 数据验证：手机号格式、用户名规则等自动验证
 * 
 * 扩展性：
 * - 支持新增权限类型
 * - 支持新增用户角色
 * - 支持权限组合和继承
 */
class User // public QObject
{
    /*Q_OBJECT
    Q_PROPERTY(int userId READ userId CONSTANT)
    Q_PROPERTY(QString username READ username WRITE setUsername NOTIFY usernameChanged)
    Q_PROPERTY(QString phone READ phone WRITE setPhone NOTIFY phoneChanged)
    Q_PROPERTY(QByteArray passwordHash READ passwordHash WRITE setPasswordHash NOTIFY passwordHashChanged)
    Q_PROPERTY(Role role READ role CONSTANT)
    Q_PROPERTY(QDateTime createdAt READ createdAt WRITE setCreatedAt)
    //Q_PROPERTY(QDateTime lastLogin READ lastLogin NOTIFY lastLoginChanged)*/
public:
    /**
     * @brief 默认构造函数
     * @details 创建用户对象，设置创建时间为当前时间，默认角色为Customer
     */
    User();
    
    /**
     * @brief 默认析构函数
     */
    ~User()=default;
    //User(const User&) = default;
    
    /**
     * @brief 用户角色枚举
     * @details 定义系统中四种用户角色的权限层次
     */
    enum Role
    {
        Admin=1,    ///< 系统管理员：最高权限，可管理所有功能和用户
        Manager,    ///< 站点管理：站点运营权限，可管理快递员和普通用户
        Courier,    ///< 快递员：配送权限，可管理包裹和异常件
        Customer    ///< 普通用户：基础权限，只能查看和取自己的包裹
    };
    
    //explicit User(QObject *parent = nullptr);
    
    // ==================== Getter方法 ====================
    
    /**
     * @brief 获取用户ID
     * @return 用户的唯一标识ID
     */
    int userId() const { return m_userId; }
    
    /**
     * @brief 获取用户名
     * @return 用户名字符串
     */
    QString username() const { return m_userName; }
    
    /**
     * @brief 获取密码哈希值（二进制格式）
     * @return 密码哈希的二进制数据
     */
    QByteArray passwordHash() const { return m_passwordHash; }
    
    /**
     * @brief 获取密码哈希值（字符串格式）
     * @return 密码哈希的UTF-8字符串格式
     */
    QString passwordHashString() const { return QString::fromUtf8(m_passwordHash); }
    
    /**
     * @brief 获取手机号
     * @return 用户手机号码
     */
    QString phone() const { return m_phone; }
    
    /**
     * @brief 获取用户角色
     * @return 用户角色枚举值
     */
    Role role() const { return m_role; }
    
    /**
     * @brief 获取创建时间
     * @return 用户账户创建的时间
     */
    QDateTime createdAt() const { return m_createdAt; }
    //QDateTime lastLogin() const { return m_lastLogin; }
    
    // ==================== 传统角色权限检查方法 ====================
    
    /**
     * @brief 检查是否可以管理普通用户
     * @return true 如果角色为Manager或以上
     * @details 站点管理员及以上可以管理普通用户账户
     */
    bool canManageCustomer() const { return m_role<=Manager; }
    
    /**
     * @brief 检查是否可以管理站点管理员
     * @return true 如果角色为Admin
     * @details 只有系统管理员才能管理站点管理员账户
     */
    bool canManageManager() const { return m_role==Admin; }
    
    /**
     * @brief 检查是否可以管理包裹
     * @return true 如果角色为Courier或以上
     * @details 快递员及以上可以管理包裹相关操作
     */
    bool canManagePackage() const { return m_role<=Courier; }
    
    // ==================== 基于数据库权限的精细权限检查方法 ====================
    
    /**
     * @brief 检查用户是否有包裹管理权限(全权限)
     * @return true if has permission
     * @details 检查数据库中是否有manage_package_all权限
     */
    bool hasPackageManagePermission() const;
    
    /**
     * @brief 检查用户是否有包裹查看取件权限
     * @return true if has permission
     * @details 检查是否有manage_package_pickup或manage_package_all权限
     */
    bool hasPackagePickupPermission() const;
    
    /**
     * @brief 检查用户是否有异常管理权限
     * @return true if has permission
     * @details 检查数据库中是否有manage_anomaly权限
     */
    bool hasAnomalyManagePermission() const;
    
    /**
     * @brief 检查用户是否有用户管理权限(全权限)
     * @return true if has permission
     * @details 检查是否有manage_user_all权限，可管理包括管理员在内的所有用户
     */
    bool hasUserManageAllPermission() const;
    
    /**
     * @brief 检查用户是否有用户管理权限(受限：不能管理总管理员)
     * @return true if has permission
     * @details 检查是否有manage_user_limited或manage_user_all权限
     */
    bool hasUserManageLimitedPermission() const;
    
    /**
     * @brief 检查用户是否有查看仪表盘权限
     * @return true if has permission
     * @details 检查数据库中是否有view_dashboard权限
     */
    bool hasDashboardViewPermission() const;
    
    /**
     * @brief 检查当前用户是否可以管理指定角色的用户
     * @param targetRole 目标用户角色
     * @return true if can manage
     * @details 结合数据库权限和角色层次进行权限判断
     */
    bool canManageRole(Role targetRole) const;
    
    // ==================== Setter方法 ====================
    
    /**
     * @brief 设置用户名
     * @param username 新的用户名
     * @details 设置用户名，如果值发生变化会触发相应信号（QObject版本）
     */
    void setUsername(const QString &username);
    
    /**
     * @brief 设置手机号
     * @param userphone 新的手机号码
     * @details 验证手机号格式（11位且以1开头），格式错误会输出警告
     */
    void setPhone(const QString &userphone);
    
    /**
     * @brief 设置用户ID
     * @param id 用户ID
     */
    void setUserId(int id) { m_userId=id; }
    
    /**
     * @brief 设置用户角色
     * @param role 用户角色枚举值
     */
    void setRole(Role role) { m_role=role; }
    
    /**
     * @brief 设置创建时间
     * @param createdAt 创建时间
     */
    void setCreatedAt(QDateTime createdAt) { m_createdAt=createdAt; }
    
    // ==================== 密码管理方法 ====================
    
    /**
     * @brief 设置密码哈希值
     * @param password 原始密码或已哈希的密码
     * @details 如果输入包含$分隔符，视为已哈希密码直接设置；
     *          否则使用盐值+Blake2b_512算法生成新的哈希值
     */
    void setPasswordHash(const QString &password);
    
    /**
     * @brief 从数据库设置密码哈希值
     * @param hash 数据库中存储的哈希值
     * @details 直接设置从数据库读取的哈希值，不进行额外处理
     */
    void setPasswordHashFromDb(const QString &hash) { m_passwordHash = hash.toUtf8(); }
    
    /**
     * @brief 验证输入密码是否正确
     * @param input 用户输入的原始密码
     * @return true 如果密码正确
     * @details 使用相同的盐值和算法验证密码的正确性
     */
    bool validdatePassword(const QString &input) const;
    
    /**
     * @brief 更新最后登录时间
     * @details 将最后登录时间设置为当前时间（当前版本已注释）
     */
    void updateLastloginTime();
    
/*signals:
    void usernameChanged();
    void passwordHashChanged();
    void phoneChanged();
    //void lastLoginChanged();*/
    
private:
    int m_userId=-1;                    ///< 用户ID，-1表示未设置
    QString m_userName;                 ///< 用户名
    QString m_phone;                    ///< 手机号码
    QByteArray m_passwordHash;          ///< 密码哈希值（盐值$哈希值格式）
    Role m_role=Customer;               ///< 用户角色，默认为普通用户
    QDateTime m_createdAt;              ///< 创建时间
    //QDateTime m_lastLogin;            ///< 最后登录时间（当前版本未使用）
};

#endif // USER_H
