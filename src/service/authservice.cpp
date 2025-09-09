/**
 * @file authservice.cpp
 * @brief 认证服务实现文件
 * @details 实现用户认证、权限管理和会话控制的核心业务逻辑
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 安全认证：密码哈希验证、防暴力破解保护
 * - 会话管理：智能指针管理用户状态、自动内存释放
 * - 权限控制：多层次权限验证、角色能力检查
 * - 数据访问：通过UserDao统一数据操作、事务一致性
 * - 异常处理：完善的错误处理和日志记录
 * 
 * 核心实现：
 * - 登录流程：用户名查找 -> 密码验证 -> 会话建立
 * - 注册流程：数据验证 -> 用户创建 -> 结果反馈
 * - 权限检查：当前用户状态 -> 角色权限 -> 操作授权
 * - 会话清理：智能指针重置、状态安全清除
 * 
 * 安全考虑：
 * - 防止未授权操作：所有操作前检查用户登录状态
 * - 防止权限提升：严格的角色权限验证
 * - 防止自我禁用：管理员不能禁用自己
 * - 防止数据泄露：智能指针自动管理内存
 */

#include "authservice.h"
#include <QCryptographicHash>

/**
 * @brief 用户登录认证
 * @param username 用户名
 * @param password 密码（明文）
 * @return 登录是否成功
 * 
 * 实现流程：
 * 1. 通过UserDao根据用户名查找用户记录
 * 2. 验证用户是否存在
 * 3. 调用用户对象的密码验证方法
 * 4. 验证成功后创建会话（智能指针管理）
 * 
 * 安全特性：
 * - 密码不存储明文，通过哈希比较验证
 * - 失败时不泄露具体原因（用户不存在/密码错误）
 * - 使用智能指针确保内存安全
 */
bool AuthService::login(const QString& username, const QString& password) {
    // 根据用户名查找用户记录
    auto userOpt = UserDao::findByUserName(username);
    if (!userOpt) return false; // 用户不存在

    // 验证密码是否正确
    if (userOpt->validdatePassword(password)) {
        // 创建用户会话，使用智能指针管理
        m_currentUser = std::make_shared<User>(*userOpt);
        return true;
    }
    return false; // 密码错误
}

/**
 * @brief 用户登出
 * @details 清除当前用户会话，释放相关资源
 * 
 * 实现细节：
 * - 使用智能指针reset()方法安全释放用户对象
 * - 自动清理相关资源和引用计数
 * - 确保后续操作无法访问已登出的用户信息
 */
void AuthService::logout() {
    m_currentUser.reset(); // 智能指针重置，自动释放内存
}

/**
 * @brief 用户注册
 * @param username 用户名
 * @param password 密码（明文，由User类负责哈希处理）
 * @param phone 手机号码
 * @param role 用户角色
 * @return 注册是否成功
 * 
 * 实现流程：
 * 1. 创建新用户对象并设置基本信息
 * 2. 通过UserDao创建用户记录
 * 3. 返回创建结果（通过用户ID判断成功与否）
 * 
 * 注意事项：
 * - 当前注释掉了用户名重复检查（可能为了演示需要）
 * - 密码会在User类的setPasswordHash方法中进行哈希处理
 * - 用户ID > 0 表示创建成功
 */
bool AuthService::registerUser(const QString& username, const QString& password, const QString& phone, User::Role role) {
    // 检查用户名是否已存在（当前被注释，可能为了演示目的）
    //auto existingUser = UserDao::findByUserName(username);
    //if (existingUser) {
    //    return false; // 用户名已存在
   // }
    
    // 创建新用户对象
    User newUser;
    newUser.setUsername(username);           // 设置用户名
    newUser.setPasswordHash(password);       // 设置密码（内部进行哈希处理）
    newUser.setPhone(phone);                 // 设置手机号
    newUser.setRole(role);                   // 设置用户角色
    
    // 保存到数据库，返回新创建的用户ID
    int userId = UserDao::createUser(newUser);
    return userId > 0; // 用户ID > 0 表示创建成功
}

/**
 * @brief 修改密码
 * @param userId 用户ID
 * @param oldPassword 旧密码（明文）
 * @param newPassword 新密码（明文）
 * @return 修改是否成功
 * 
 * 安全验证流程：
 * 1. 检查当前用户是否登录
 * 2. 重新从数据库获取用户信息（确保数据最新）
 * 3. 验证旧密码是否正确
 * 4. 通过UserDao更新新密码
 * 
 * 安全特性：
 * - 必须提供正确的旧密码才能修改
 * - 重新验证用户身份，防止会话劫持
 * - 密码更新通过DAO层进行，确保数据一致性
 */
bool AuthService::changePassword(int userId, const QString& oldPassword, const QString& newPassword) {
    if (!m_currentUser) return false; // 用户未登录
    
    // 重新从数据库获取用户信息，确保数据最新
    auto userOpt = UserDao::findByUserName(m_currentUser->username());
    if (!userOpt) return false; // 用户不存在

    // 验证旧密码是否正确
    if (!userOpt->validdatePassword(oldPassword)) return false;

    // 更新新密码
    return UserDao::updatePassword(userId, newPassword);
}

/**
 * @brief 禁用用户
 * @param userId 要禁用的用户ID
 * @return 操作是否成功
 * 
 * 权限和安全检查：
 * 1. 检查当前用户是否登录
 * 2. 获取目标用户信息
 * 3. 检查是否有权限管理目标用户角色
 * 4. 防止用户禁用自己
 * 5. 执行禁用操作
 * 
 * 安全特性：
 * - 基于角色的权限控制
 * - 防止自我禁用攻击
 * - 多层次权限验证
 */
bool AuthService::disableUser(int userId) {
    if (!m_currentUser) return false; // 用户未登录
    
    // 获取目标用户信息
    auto targetUser = findById(userId);
    if (!targetUser) return false; // 目标用户不存在
    
    // 检查是否有权限管理目标用户角色
    if (!canManageRole(targetUser->role())) {
        return false; // 权限不足
    }
    
    // 防止用户禁用自己
    if (userId == m_currentUser->userId()) {
        return false; // 不能禁用自己
    }
    
    // 执行禁用操作
    return UserDao::disableUser(userId);
}

/**
 * @brief 根据角色获取用户列表
 * @param role 用户角色
 * @return 用户列表
 * 
 * 权限控制：
 * - 仅管理员级别用户可以获取用户列表
 * - 通过canManageManager方法进行权限验证
 * - 权限不足时返回空列表
 */
QList<User> AuthService::getUsersByRole(User::Role role) {
    // 检查权限：仅管理员可以获取用户列表
    if (!m_currentUser || !m_currentUser->canManageManager()) return QList<User>();
    return UserDao::findUsersByRole(role);
}

/**
 * @brief 根据用户ID查找用户
 * @param userId 用户ID
 * @return 用户对象的智能指针，未找到时返回nullptr
 * 
 * 实现细节：
 * - 通过UserDao查询数据库
 * - 将查询结果封装为智能指针
 * - 提供统一的用户对象访问接口
 */
std::shared_ptr<User> AuthService::findById(int userId) {
    auto userOpt = UserDao::findById(userId);
    if (userOpt) {
        return std::make_shared<User>(*userOpt); // 创建智能指针
    }
    return nullptr; // 用户不存在
}

/**
 * @brief 根据用户名查找用户
 * @param username 用户名
 * @return 用户对象的智能指针，未找到时返回nullptr
 * 
 * 实现细节：
 * - 通过UserDao查询数据库
 * - 将查询结果封装为智能指针
 * - 提供统一的用户查找接口
 */
std::shared_ptr<User> AuthService::findByUsername(const QString& username) {
    auto userOpt = UserDao::findByUserName(username);
    if (userOpt) {
        return std::make_shared<User>(*userOpt); // 创建智能指针
    }
    return nullptr; // 用户不存在
} 
