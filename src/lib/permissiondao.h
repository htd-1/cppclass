/**
 * @file permissiondao.h
 * @brief 权限数据访问对象（DAO）头文件
 * @details 定义了权限相关的数据库操作接口，提供用户权限查询、角色权限管理等功能。
 *          该模块是权限管理系统的核心数据访问层，支持基于角色的权限控制（RBAC）。
 * @author
 * @version
 * @date
 */

#ifndef PERMISSIONDAO_H
#define PERMISSIONDAO_H

#include <QList>
#include <QSet>
#include <QString>
#include <optional>
#include "../domain/user.h"
#include "../domain/permission.h"
#include "../core/database/dbconnector.h"

/**
 * @brief 权限数据访问层
 * @details 负责权限相关的数据库操作，提供用户权限查询功能。
 *          采用基于角色的权限控制模型（RBAC），支持：
 *          - 用户权限查询（通过用户ID或角色）
 *          - 权限验证功能
 *          - 权限信息获取
 *          所有方法均为静态方法，作为工具类使用
 */
class PermissionDao
{
public:
    /**
     * @brief 获取用户的所有权限
     * @param userId 用户ID
     * @return QSet<Permission::Type> 权限类型集合
     * @details 通过联表查询获取指定用户的所有权限，
     *          查询路径：user -> role_permission -> permission
     */
    static QSet<Permission::Type> getUserPermissions(int userId);

    /**
     * @brief 获取角色的所有权限
     * @param role 用户角色
     * @return QSet<Permission::Type> 权限类型集合
     * @details 获取指定角色拥有的所有权限类型，
     *          用于权限验证和权限管理
     */
    static QSet<Permission::Type> getRolePermissions(User::Role role);

    /**
     * @brief 检查用户是否具有指定权限
     * @param userId 用户ID
     * @param permission 权限类型
     * @return bool 是否具有权限
     * @details 便捷方法，内部调用getUserPermissions()进行权限检查
     */
    static bool hasPermission(int userId, Permission::Type permission);

    /**
     * @brief 检查角色是否具有指定权限
     * @param role 用户角色
     * @param permission 权限类型
     * @return bool 是否具有权限
     * @details 便捷方法，内部调用getRolePermissions()进行权限检查
     */
    static bool hasPermission(User::Role role, Permission::Type permission);

    /**
     * @brief 获取所有权限
     * @return QList<Permission> 权限列表
     * @details 获取系统中定义的所有权限信息，用于权限管理界面显示
     */
    static QList<Permission> getAllPermissions();

private:
    /**
     * @brief 私有构造函数
     * @details 该类设计为工具类，不允许实例化
     */
    PermissionDao() = default;
    
    /**
     * @brief 私有析构函数
     * @details 配合私有构造函数，确保该类不能被实例化
     */
    ~PermissionDao() = default;
};

#endif // PERMISSIONDAO_H 
