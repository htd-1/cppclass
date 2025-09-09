/**
 * @file userservice.cpp
 * @brief 用户服务实现文件
 * @details 实现用户管理的核心业务逻辑
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 简洁高效：直接委托给DAO层，保持业务逻辑的清晰
 * - 智能指针：统一使用智能指针管理用户对象生命周期
 * - 异常安全：所有方法都有明确的失败处理机制
 * - 本地化支持：提供角色名称的中文转换功能
 * 
 * 核心实现：
 * - 数据查询：通过UserDao统一访问用户数据
 * - 对象转换：将optional类型转换为智能指针
 * - 角色转换：提供用户友好的角色显示名称
 * - 状态管理：支持用户状态的修改操作
 */

#include "userservice.h"
#include <QDebug>

/**
 * @brief 获取所有用户
 * @return 系统中所有注册用户的列表
 * 
 * 实现说明：
 * - 直接委托给UserDao::getAllUsers()
 * - 返回完整的用户列表，不进行任何筛选
 * - 适用于管理界面的用户列表展示
 */
QList<User> UserService::getAllUsers()
{
    return UserDao::getAllUsers();
}

/**
 * @brief 根据角色获取用户列表
 * @param role 要查询的用户角色
 * @return 指定角色的用户列表
 * 
 * 实现说明：
 * - 通过UserDao按角色筛选用户
 * - 支持四种角色：Admin、Manager、Courier、Customer
 * - 常用于角色管理和权限分配功能
 */
QList<User> UserService::getUsersByRole(User::Role role)
{
    return UserDao::findUsersByRole(role);
}

/**
 * @brief 根据用户名查找用户
 * @param username 要查找的用户名
 * @return 用户对象的智能指针，未找到时返回nullptr
 * 
 * 实现流程：
 * 1. 通过UserDao查询用户名对应的用户记录
 * 2. 检查optional是否有值
 * 3. 有值时创建智能指针返回，无值时返回nullptr
 * 
 * 使用场景：
 * - 用户登录时的用户名验证
 * - 管理界面的用户搜索功能
 */
std::shared_ptr<User> UserService::findByUsername(const QString& username)
{
    auto userOpt = UserDao::findByUserName(username);
    if (userOpt.has_value()) {
        return std::make_shared<User>(userOpt.value());
    }
    return nullptr;
}

/**
 * @brief 根据用户ID查找用户
 * @param userId 要查找的用户ID
 * @return 用户对象的智能指针，未找到时返回nullptr
 * 
 * 实现流程：
 * 1. 通过UserDao查询用户ID对应的用户记录
 * 2. 检查optional是否有值
 * 3. 有值时创建智能指针返回，无值时返回nullptr
 * 
 * 优势：
 * - 主键查询，性能最优
 * - 适用于关联查询和权限验证
 */
std::shared_ptr<User> UserService::findById(int userId)
{
    auto userOpt = UserDao::findById(userId);
    if (userOpt.has_value()) {
        return std::make_shared<User>(userOpt.value());
    }
    return nullptr;
}

/**
 * @brief 禁用用户
 * @param userId 要禁用的用户ID
 * @return 操作是否成功
 * 
 * 实现说明：
 * - 直接委托给UserDao::disableUser()
 * - 将用户状态设置为禁用状态
 * - 被禁用的用户将无法登录系统
 * 
 * 注意事项：
 * - 此方法不进行权限检查，权限验证应在调用方处理
 * - 操作具有持久性，需要管理员权限才能恢复
 */
bool UserService::disableUser(int userId)
{
    return UserDao::disableUser(userId);
}

/**
 * @brief 将用户角色转换为中文字符串
 * @param role 用户角色枚举值
 * @return 角色对应的中文显示名称
 * 
 * 角色映射：
 * - User::Admin -> "系统管理员"：拥有最高权限，可管理整个系统
 * - User::Manager -> "站点管理"：管理站点运营，包括快件和用户管理
 * - User::Courier -> "快递员"：负责快件配送和取件操作
 * - User::Customer -> "普通用户"：系统的最终用户，可查看和取件
 * 
 * 使用场景：
 * - 用户界面的角色显示
 * - 权限说明和用户提示
 * - 报表和日志的角色标识
 */
QString UserService::roleToString(User::Role role) const
{
    switch (role) {
        case User::Admin:
            return "系统管理员";
        case User::Manager:
            return "站点管理";
        case User::Courier:
            return "快递员";
        case User::Customer:
            return "普通用户";
        default:
            return "未知角色";
    }
}

/**
 * @brief 获取系统用户总数
 * @return 注册用户的总数量
 * 
 * 实现说明：
 * - 通过UserDao获取用户总数统计
 * - 包含所有状态的用户（活跃、禁用等）
 * - 用于系统统计和容量规划
 * 
 * 应用场景：
 * - 系统仪表盘的用户统计
 * - 管理报表和数据分析
 * - 系统性能监控指标
 */
int UserService::getTotalUserCount()
{
    return UserDao::getTotalUserCount();
} 
