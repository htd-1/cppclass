/**
 * @file permissiondao.cpp
 * @brief 权限数据访问对象（DAO）实现文件
 * @details 实现了权限相关的数据库操作功能，提供用户权限查询、角色权限管理等功能。
 *          该文件实现了基于角色的权限控制（RBAC）系统的数据访问层。
 * @author
 * @version
 * @date
 */

#include "permissiondao.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

/**
 * @brief 获取用户的所有权限实现
 * @details 通过三表联查获取用户权限：
 *          user -> role_permission -> permission
 *          使用内连接确保数据完整性
 */
QSet<Permission::Type> PermissionDao::getUserPermissions(int userId)
{
    QSet<Permission::Type> permissions;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        return permissions;
    }

    try {
        QSqlQuery query(db);
        // 三表联查：通过用户ID获取其角色的所有权限
        query.prepare(
            "SELECT p.perm_id, p.perm_code "
            "FROM permission p "
            "INNER JOIN role_permission rp ON p.perm_id = rp.perm_id "
            "INNER JOIN user u ON rp.role_id = u.role_id "
            "WHERE u.user_id = ?"
        );
        query.addBindValue(userId);

        if (!query.exec()) {
            throw query.lastError();
        }

        // 遍历查询结果，将权限代码转换为权限类型枚举
        while (query.next()) {
            QString permCode = query.value("perm_code").toString();
            Permission::Type type = Permission::stringToType(permCode);
            permissions.insert(type);
        }

        DBConnector::commitTransaction(db);
        return permissions;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取用户权限失败:" << e.text();
        return QSet<Permission::Type>();
    }
}

/**
 * @brief 获取角色的所有权限实现
 * @details 直接通过角色ID查询该角色拥有的所有权限
 *          使用二表联查：role_permission -> permission
 */
QSet<Permission::Type> PermissionDao::getRolePermissions(User::Role role)
{
    QSet<Permission::Type> permissions;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        return permissions;
    }

    try {
        QSqlQuery query(db);
        // 二表联查：通过角色ID获取权限信息
        query.prepare(
            "SELECT p.perm_id, p.perm_code "
            "FROM permission p "
            "INNER JOIN role_permission rp ON p.perm_id = rp.perm_id "
            "WHERE rp.role_id = ?"
        );
        query.addBindValue(static_cast<int>(role));

        if (!query.exec()) {
            throw query.lastError();
        }

        // 将权限代码转换为权限类型枚举并添加到集合中
        while (query.next()) {
            QString permCode = query.value("perm_code").toString();
            Permission::Type type = Permission::stringToType(permCode);
            permissions.insert(type);
        }

        DBConnector::commitTransaction(db);
        return permissions;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取角色权限失败:" << e.text();
        return QSet<Permission::Type>();
    }
}

/**
 * @brief 检查用户是否具有指定权限的实现
 * @details 便捷方法，内部调用getUserPermissions()进行权限检查
 *          避免重复的权限查询逻辑
 */
bool PermissionDao::hasPermission(int userId, Permission::Type permission)
{
    QSet<Permission::Type> userPermissions = getUserPermissions(userId);
    return userPermissions.contains(permission);
}

/**
 * @brief 检查角色是否具有指定权限的实现
 * @details 便捷方法，内部调用getRolePermissions()进行权限检查
 *          用于角色级别的权限验证
 */
bool PermissionDao::hasPermission(User::Role role, Permission::Type permission)
{
    QSet<Permission::Type> rolePermissions = getRolePermissions(role);
    return rolePermissions.contains(permission);
}

/**
 * @brief 获取所有权限的实现
 * @details 查询系统中定义的所有权限信息，按权限ID排序
 *          用于权限管理界面的数据显示
 */
QList<Permission> PermissionDao::getAllPermissions()
{
    QList<Permission> permissions;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        return permissions;
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT perm_id, perm_code FROM permission ORDER BY perm_id");

        if (!query.exec()) {
            throw query.lastError();
        }

        // 构建Permission对象列表
        while (query.next()) {
            Permission perm;
            perm.setPermId(query.value("perm_id").toInt());
            perm.setPermCode(query.value("perm_code").toString());
            perm.setType(Permission::stringToType(perm.permCode()));
            permissions.append(perm);
        }

        DBConnector::commitTransaction(db);
        return permissions;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取所有权限失败:" << e.text();
        return QList<Permission>();
    }
} 
