/**
 * @file userdao.h
 * @brief 用户数据访问对象（DAO）头文件
 * @details 定义了用户相关的数据库操作接口，包括用户的创建、查询、更新、删除等基本CRUD操作，
 *          以及统计相关的功能。该类采用静态方法设计，作为数据访问层的一部分。
 * @author
 * @version
 * @date
 */

#ifndef USERDAO_H
#define USERDAO_H
#include"user.h"
#include<QSqlDatabase>
#include<QObject>
#include<optional>
#include<memory>
#include<QHash>
//

/**
 * @class UserDao
 * @brief 用户数据访问对象
 * @details 提供用户相关的数据库操作功能，包括：
 *          - 用户的创建、查询、更新、删除
 *          - 按角色查询用户
 *          - 用户统计信息
 *          - 用户活跃度分析
 *          所有方法均为静态方法，无需实例化即可使用
 */
class UserDao
{
public:
    /**
     * @brief 创建新用户
     * @param user 要创建的用户对象，包含用户名、密码、手机号、角色等信息
     * @return int 创建成功返回新用户的ID（>0），失败返回负数错误码
     *         -1: 数据库连接失败或SQL执行失败
     *         -2: 用户名已存在
     * @note 该方法会自动进行用户名唯一性检查，如果用户名已存在则创建失败
     */
    static int createUser(const User &user);
    
    /**
     * @brief 根据用户名查询用户
     * @param username 要查询的用户名
     * @return std::optional<User> 查询成功返回用户对象，未找到或失败返回std::nullopt
     * @note 用户名具有唯一性约束
     */
    static std::optional<User> findByUserName(const QString &username);
    
    /**
     * @brief 根据用户ID查询用户
     * @param userId 要查询的用户ID
     * @return std::optional<User> 查询成功返回用户对象，未找到或失败返回std::nullopt
     */
    static std::optional<User> findById(int userId);

    /**
     * @brief 更新用户密码
     * @param userID 要更新密码的用户ID
     * @param newpassword 新密码（明文）
     * @return bool 更新成功返回true，失败返回false
     * @note 该方法会自动进行密码哈希加密处理，包括生成盐值和哈希计算
     */
    static bool updatePassword(int userID,const QString &newpassword);
    
    /**
     * @brief 禁用用户（删除用户）
     * @param userId 要禁用的用户ID
     * @return bool 禁用成功返回true，失败返回false
     * @note 该方法实际上是删除用户记录，而不是软删除
     */
    static bool disableUser(int userId);

    /**
     * @brief 根据角色查询用户列表
     * @param role 用户角色枚举值
     * @return QList<User> 具有指定角色的用户列表
     */
    static QList<User> findUsersByRole(User::Role role);

    /**
     * @brief 获取所有用户
     * @return QList<User> 系统中所有用户的列表
     */
    static QList<User> getAllUsers();

    // 统计相关方法
    /**
     * @brief 获取用户总数
     * @return int 系统中的用户总数
     */
    static int getTotalUserCount();

    /**
     * @brief 获取角色分布统计
     * @return QHash<User::Role, int> 角色->用户数量的映射
     * @details 统计每个角色对应的用户数量，用于系统管理和数据分析
     */
    static QHash<User::Role, int> getRoleDistribution();

    /**
     * @brief 获取用户活跃度统计
     * @param days 统计天数，默认30天
     * @return QHash<int, int> 用户ID->活跃度的映射
     * @details 统计指定天数内用户的活跃程度，活跃度的具体计算方式需要查看实现
     */
    static QHash<int, int> getUserActivityStats(int days = 30);

private:
    /**
     * @brief 从查询结果构建用户对象
     * @param query 包含用户数据的SQL查询结果
     * @return User 构建的用户对象
     * @details 这是一个内部辅助方法，用于将数据库查询结果转换为User对象
     */
    static User buildUserFromQuery(const QSqlQuery &query);
    
    /**
     * @brief 私有构造函数
     * @details 该类设计为工具类，所有方法均为静态方法，不允许实例化
     */
    UserDao(){};
    
    /**
     * @brief 私有析构函数
     * @details 配合私有构造函数，确保该类不能被实例化
     */
    ~UserDao(){};
};

#endif // USERDAO_H
