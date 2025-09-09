/**
 * @file authservice.h
 * @brief 认证服务头文件
 * @details 定义用户认证、权限管理和会话控制的核心服务类
 * @author
 * @date
 * @version
 * 
 * 设计理念：
 * - 单一职责：专注于认证和权限管理功能
 * - 安全第一：所有权限检查均基于当前用户状态
 * - 会话管理：维护用户登录状态和生命周期
 * - 依赖抽象：通过UserDao访问数据，便于测试和维护
 * 
 * 核心功能：
 * - 用户登录认证和密码验证
 * - 用户注册和账户创建
 * - 会话管理和状态维护
 * - 基于角色的权限控制（RBAC）
 * - 密码修改和安全管理
 * - 用户查询和管理操作
 * 
 * 权限体系：
 * - 总管理员（Admin）：完整系统控制权限
 * - 站点管理（Manager）：快件和用户管理权限
 * - 快递员（Courier）：快件操作和取件权限
 * - 普通用户（Customer）：个人快件查看权限
 * 
 * 安全特性：
 * - 密码安全验证和加密存储
 * - 会话状态保护和清理
 * - 权限最小化原则
 * - 防止权限提升攻击
 * 
 * 使用方式：
 * ```cpp
 * AuthService authService;
 * if (authService.login("username", "password")) {
 *     auto user = authService.getCurrentUser();
 *     if (authService.hasPackageManagePermission()) {
 *         // 执行包裹管理操作
 *     }
 * }
 * ```
 */

#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <QString>
#include <QList>
#include <memory>
#include "userdao.h"

/**
 * @brief 认证服务类
 * 
 * 负责处理用户认证、会话管理和权限控制等核心功能。
 * 使用 UserDao 进行数据访问，维护当前用户会话状态。
 */
class AuthService {
public:
    AuthService() = default;
    ~AuthService() = default;

    /**
     * @brief 用户登录
     * @param username 用户名
     * @param password 密码
     * @return 登录是否成功
     */
    bool login(const QString& username, const QString& password);

    /**
     * @brief 用户注册
     * @param username 用户名
     * @param password 密码
     * @param phone 手机号
     * @param role 用户角色
     * @return 注册是否成功
     */
    bool registerUser(const QString& username, const QString& password, const QString& phone, User::Role role);

    /**
     * @brief 用户登出
     * 清除当前用户会话
     */
    void logout();

    /**
     * @brief 修改密码
     * @param userId 用户ID
     * @param oldPassword 旧密码
     * @param newPassword 新密码
     * @return 修改是否成功
     */
    bool changePassword(int userId, const QString& oldPassword, const QString& newPassword);
    
    /**
     * @brief 获取当前登录用户
     * @return 当前用户对象的智能指针，未登录时返回nullptr
     */
    std::shared_ptr<User> getCurrentUser() const { return m_currentUser; }

    /**
     * @brief 检查是否有用户登录
     * @return 是否已登录
     */
    bool isLoggedIn() const { return m_currentUser != nullptr; }
    
    /**
     * @brief 禁用用户
     * @param userId 要禁用的用户ID
     * @return 操作是否成功
     */
    bool disableUser(int userId);

    /**
     * @brief 获取指定角色的用户列表
     * @param role 角色类型
     * @return 用户列表
     */
    QList<User> getUsersByRole(User::Role role);

    /**
     * @brief 根据用户ID查找用户
     * @param userId 用户ID
     * @return 用户对象的智能指针，未找到时返回nullptr
     */
    std::shared_ptr<User> findById(int userId);

    /**
     * @brief 根据用户名查找用户
     * @param username 用户名
     * @return 用户对象的智能指针，未找到时返回nullptr
     */
    std::shared_ptr<User> findByUsername(const QString& username);

    /**
     * @brief 检查当前用户是否可以管理客户
     * @return 是否有权限
     */
    bool canManageCustomer() const { return m_currentUser && m_currentUser->canManageCustomer(); }

    /**
     * @brief 检查当前用户是否可以管理管理员
     * @return 是否有权限
     */
    bool canManageManager() const { return m_currentUser && m_currentUser->canManageManager(); }

    /**
     * @brief 检查当前用户是否可以管理包裹
     * @return 是否有权限
     */
    bool canManagePackage() const { return m_currentUser && m_currentUser->canManagePackage(); }

    // 新增：基于数据库权限的权限检查方法
    /**
     * @brief 检查当前用户是否有包裹管理权限(全权限)
     * @return 是否有权限
     */
    bool hasPackageManagePermission() const { return m_currentUser && m_currentUser->hasPackageManagePermission(); }

    /**
     * @brief 检查当前用户是否有包裹查看取件权限
     * @return 是否有权限
     */
    bool hasPackagePickupPermission() const { return m_currentUser && m_currentUser->hasPackagePickupPermission(); }

    /**
     * @brief 检查当前用户是否有异常管理权限
     * @return 是否有权限
     */
    bool hasAnomalyManagePermission() const { return m_currentUser && m_currentUser->hasAnomalyManagePermission(); }

    /**
     * @brief 检查当前用户是否有用户管理权限(全权限)
     * @return 是否有权限
     */
    bool hasUserManageAllPermission() const { return m_currentUser && m_currentUser->hasUserManageAllPermission(); }

    /**
     * @brief 检查当前用户是否有用户管理权限(受限)
     * @return 是否有权限
     */
    bool hasUserManageLimitedPermission() const { return m_currentUser && m_currentUser->hasUserManageLimitedPermission(); }

    /**
     * @brief 检查当前用户是否有查看仪表盘权限
     * @return 是否有权限
     */
    bool hasDashboardViewPermission() const { return m_currentUser && m_currentUser->hasDashboardViewPermission(); }

    /**
     * @brief 检查当前用户是否可以管理指定角色的用户
     * @param targetRole 目标用户角色
     * @return 是否有权限
     */
    bool canManageRole(User::Role targetRole) const { return m_currentUser && m_currentUser->canManageRole(targetRole); }

private:
    std::shared_ptr<User> m_currentUser; ///< 当前登录用户
};

#endif // AUTHSERVICE_H 
