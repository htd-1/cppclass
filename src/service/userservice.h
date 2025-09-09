/**
 * @file userservice.h
 * @brief 用户服务头文件
 * @details 定义用户管理的核心业务逻辑服务类
 * @author
 * @date
 * @version
 * 
 * 设计理念：
 * - 业务聚焦：专注于用户相关的业务逻辑处理
 * - 数据抽象：通过UserDao层统一数据访问，避免直接数据库操作
 * - 角色管理：提供基于角色的用户分类和查询功能
 * - 状态管理：支持用户状态的查询和管理操作
 * 
 * 核心功能：
 * - 用户信息的查询和检索
 * - 基于角色的用户分类管理
 * - 用户状态的维护和更新
 * - 角色字符串的本地化转换
 * - 用户统计信息的获取
 * 
 * 使用场景：
 * - 管理界面的用户列表展示
 * - 用户角色的筛选和管理
 * - 用户状态的批量操作
 * - 系统统计和报表生成
 * 
 * 依赖关系：
 * - UserDao：数据访问层，提供用户数据的CRUD操作
 * - User：领域模型，定义用户实体和角色枚举
 * 
 * 使用方式：
 * ```cpp
 * UserService userService;
 * // 获取所有快递员
 * auto couriers = userService.getUsersByRole(User::Courier);
 * // 查找特定用户
 * auto user = userService.findByUsername("admin");
 * ```
 */

#ifndef USERSERVICE_H
#define USERSERVICE_H

#include <QString>
#include <QList>
#include <memory>
#include "../lib/userdao.h"
#include "../domain/user.h"

/**
 * @brief 用户服务类
 * @details 提供用户管理的核心业务逻辑，包括用户查询、角色管理、状态维护等功能
 * 
 * 主要职责：
 * 1. 用户数据的业务层查询和处理
 * 2. 角色权限的分类和管理
 * 3. 用户状态的维护和更新
 * 4. 用户信息的格式化和转换
 * 5. 系统用户统计数据的提供
 * 
 * 设计特点：
 * - 无状态设计：不维护内部状态，每次调用都是独立的
 * - 智能指针：使用智能指针管理用户对象，确保内存安全
 * - 异常安全：查询失败时返回nullptr或空列表，不抛出异常
 * - 角色抽象：提供角色字符串转换，支持界面本地化显示
 */
class UserService {
public:
    UserService() = default;  ///< 默认构造函数
    ~UserService() = default; ///< 默认析构函数

    /**
     * @brief 获取所有用户
     * @return 用户列表，包含系统中所有注册用户
     * @details 从数据库获取完整的用户列表，不进行任何过滤
     */
    QList<User> getAllUsers();

    /**
     * @brief 根据角色获取用户
     * @param role 用户角色（Admin、Manager、Courier、Customer）
     * @return 指定角色的用户列表
     * @details 根据用户角色进行筛选，返回同一角色的所有用户
     */
    QList<User> getUsersByRole(User::Role role);

    /**
     * @brief 根据用户名查找用户
     * @param username 用户名（唯一标识）
     * @return 用户对象的智能指针，不存在时返回nullptr
     * @details 执行精确匹配查找，用户名大小写敏感
     */
    std::shared_ptr<User> findByUsername(const QString& username);

    /**
     * @brief 根据用户ID查找用户
     * @param userId 用户ID（主键）
     * @return 用户对象的智能指针，不存在时返回nullptr
     * @details 通过主键查找，是最高效的查找方式
     */
    std::shared_ptr<User> findById(int userId);

    /**
     * @brief 禁用用户
     * @param userId 用户ID
     * @return 操作是否成功
     * @details 将用户状态设置为禁用，被禁用的用户无法登录系统
     * @note 此方法不检查当前用户权限，权限检查应在上层处理
     */
    bool disableUser(int userId);

    /**
     * @brief 将用户角色转换为中文字符串
     * @param role 用户角色枚举值
     * @return 角色对应的中文字符串
     * @details 用于界面显示的角色名称本地化转换
     * - Admin -> "系统管理员"
     * - Manager -> "站点管理"
     * - Courier -> "快递员"
     * - Customer -> "普通用户"
     */
    QString roleToString(User::Role role) const;

    /**
     * @brief 获取用户总数
     * @return 系统中注册用户的总数量
     * @details 用于统计报表和系统概览信息
     */
    int getTotalUserCount();

private:
    // 私有成员变量区域（当前为空，保留未来扩展）
};

#endif // USERSERVICE_H 
