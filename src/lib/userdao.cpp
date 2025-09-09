/**
 * @file userdao.cpp
 * @brief 用户数据访问对象（DAO）实现文件
 * @details 实现了用户相关的数据库操作功能，包括用户的创建、查询、更新、删除等基本CRUD操作，
 *          以及统计相关的功能。该文件实现了userdao.h中定义的所有静态方法。
 * @author
 * @version
 * @date
 */

#include "userdao.h"
#include<QThreadStorage>
#include"dbconnector.h"
#include"user.h"
#include<QSqlQuery>
#include<QUuid>

/**
 * @brief 创建新用户的实现
 * @details 该方法执行以下步骤：
 *          1. 建立数据库事务连接
 *          2. 检查用户名唯一性
 *          3. 插入新用户记录
 *          4. 提交事务并返回新用户ID
 *          使用事务确保操作的原子性，失败时自动回滚
 */
int UserDao::createUser(const User &user)
{
    // 开始数据库事务
    QSqlDatabase db = DBConnector::beginTransaction();
    if(!db.isOpen())
    {
        qDebug() << "数据库连接失败";
        return -1;
    }

    try
    {
        qDebug() << "=== 开始创建用户 ===";
        qDebug() << "数据库连接状态:" << db.isOpen();
        qDebug() << "数据库驱动:" << db.driverName();
        
        // 检查用户名是否已存在
        {
            QSqlQuery query(db);
            // 先执行一次简单查询确认数据库连接正常
            if (!query.exec("PRAGMA foreign_keys")) {
                qDebug() << "基础查询失败:" << query.lastError().text();
                throw query.lastError();
            }
            
            // 使用直接的SQL语句而不是预处理语句
            QString checkSql = QString("SELECT COUNT(*) FROM user WHERE username = '%1'").arg(user.username());
            qDebug() << "执行SQL:" << checkSql;
            
            if (!query.exec(checkSql)) {
                qDebug() << "用户名检查失败:" << query.lastError().text();
                qDebug() << "完整错误信息:" << query.lastError().text();
                qDebug() << "数据库错误:" << query.lastError().databaseText();
                qDebug() << "驱动错误:" << query.lastError().driverText();
                throw query.lastError();
            }
            
            // 如果用户名已存在，返回错误码-2
            if (query.next() && query.value(0).toInt() > 0) {
                qWarning() << "用户名已存在:" << user.username();
                DBConnector::rollbackTransaction(db);
                return -2;
            }
        }

        // 创建新用户记录
        QSqlQuery query(db);
        // 使用直接的SQL语句插入用户数据
        QString insertSql = QString(
            "INSERT INTO user (username, password_hash, phone, role_id) "
            "VALUES ('%1', '%2', '%3', %4)")
            .arg(user.username())
            .arg(user.passwordHashString())
            .arg(user.phone())
            .arg(static_cast<int>(user.role()));
            
        qDebug() << "执行SQL:" << insertSql;
        
        if(!query.exec(insertSql)) {
            qCritical() << "\n=== SQL执行失败 ===";
            qCritical() << "错误信息:" << query.lastError().text();
            qCritical() << "错误类型:" << query.lastError().type();
            qCritical() << "数据库错误:" << query.lastError().databaseText();
            qCritical() << "驱动错误:" << query.lastError().driverText();
            throw query.lastError();
        }

        // 获取新插入记录的ID并提交事务
        const int newId = query.lastInsertId().toInt();
        DBConnector::commitTransaction(db);
        qDebug() << "用户创建成功，ID:" << newId;
        return newId;
    }
    catch (const QSqlError &e)
    {
        // 发生异常时回滚事务
        DBConnector::rollbackTransaction(db);
        qCritical() << "\n=== 创建用户失败 ===";
        qCritical() << "错误文本:" << e.text();
        qCritical() << "错误代码:" << e.nativeErrorCode();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return -1;
    }
}

/**
 * @brief 根据用户名查询用户的实现
 * @details 使用预处理语句防止SQL注入，查询成功后通过辅助方法构建User对象
 */
std::optional<User> UserDao::findByUserName(const QString &username)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT user_id, username, password_hash, phone, role_id, created_at "
            "FROM user WHERE username = :username"
            );
        query.bindValue(":username", username);

        if (!query.exec()) throw query.lastError();

        if (!query.next()) {
            DBConnector::commitTransaction(db); // 无数据也需要提交
            return std::nullopt;
        }

        auto user = buildUserFromQuery(query);
        DBConnector::commitTransaction(db);
        return user;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "查询用户失败：" << e.text();
        return std::nullopt;
    }
}

/**
 * @brief 根据用户ID查询用户的实现
 * @details 与findByUserName类似，但使用用户ID作为查询条件
 */
std::optional<User> UserDao::findById(int userId)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT user_id, username, password_hash, phone, role_id, created_at "
            "FROM user WHERE user_id = :userId"
            );
        query.bindValue(":userId", userId);

        if (!query.exec()) throw query.lastError();

        if (!query.next()) {
            DBConnector::commitTransaction(db); // 无数据也需要提交
            return std::nullopt;
        }

        auto user = buildUserFromQuery(query);
        DBConnector::commitTransaction(db);
        return user;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "根据ID查询用户失败：" << e.text();
        return std::nullopt;
    }
}

/**
 * @brief 更新用户密码的实现
 * @details 执行密码哈希加密处理：
 *          1. 生成随机盐值（使用UUID）
 *          2. 对盐值+明文密码进行Blake2b-512哈希
 *          3. 存储格式：Base64(盐值)$Base64(哈希值)
 */
bool UserDao::updatePassword(int userID, const QString &newpassword)
{
    QSqlDatabase db=DBConnector::beginTransaction();
    if(!db.isOpen())return false;
    
    //哈希加密处理
    //生成盐值（取SHA256哈希的前16字节）
    QByteArray salt=QCryptographicHash::hash(
                          QUuid::createUuid().toByteArray(),
                          QCryptographicHash::Sha256
                          ).left(16);
    //计算密码哈希（盐值+明文密码的Blake2b-512哈希）
    QByteArray hash=QCryptographicHash::hash(
        salt+newpassword.toUtf8(),
        QCryptographicHash::Blake2b_512
        );
    //组合最终的密码哈希字符串
    QByteArray passwordHash=salt.toBase64()+"$"+hash.toBase64();
    
    try {
        QSqlQuery query(db);
        query.prepare("UPDATE user SET password_hash = ? "
                      "WHERE user_id = ?;"
                      );

        query.addBindValue(passwordHash);
        query.addBindValue(userID);
        if(!query.exec())throw query.lastError();
        const bool success=query.numRowsAffected()>0;
        DBConnector::commitTransaction(db);
        return success;

    } catch (const QSqlError &e) {
        qCritical()<<"《我以为你改密码成功了了》"<<"《和我的屎山代码说去吧》"<<e.text();
        DBConnector::rollbackTransaction(db);
        return false;
    }
}

/**
 * @brief 禁用用户的实现
 * @details 实际上是删除用户记录，而不是软删除
 *          返回影响的行数来判断操作是否成功
 */
bool UserDao::disableUser(int userId)
{
   QSqlDatabase db=DBConnector::beginTransaction();
    if(!db.isOpen())return false;

    try {
        QSqlQuery query(db);
        query.prepare("DELETE FROM user WHERE user_id = ?");
        query.addBindValue(userId);
        if(!query.exec())throw query.lastError();

        const bool success=query.numRowsAffected()>0;
        DBConnector::commitTransaction(db);
        return success;
    } catch (const QSqlError &e) {
        qCritical()<<"error in disableuser"<<e.text();
        DBConnector::rollbackTransaction(db);
        return false;
    }
}

/**
 * @brief 根据角色查询用户列表的实现
 * @details 查询具有指定角色的所有用户，按创建时间降序排列
 *          最新创建的用户排在前面
 */
QList<User> UserDao::findUsersByRole(User::Role role)
{
    QList<User>users;
    QSqlDatabase db=DBConnector::beginTransaction();
    if(!db.open())return users;
    try {
        QSqlQuery query(db);
        query.prepare("SELECT user_id, username, password_hash, phone, role_id, created_at "
            "FROM user "
            "WHERE role_id = ? "
            "ORDER BY created_at DESC");
        query.addBindValue(static_cast<int>(role));
        if(!query.exec())throw query.lastError();
        // 遍历查询结果，构建用户对象列表
        while(query.next())
        {
            users.append(buildUserFromQuery(query));
        }
        DBConnector::commitTransaction(db);
        return users;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical()<<"error in find"<<e.text();
        return QList<User>();
    }
}

/**
 * @brief 获取所有用户的实现
 * @details 查询系统中的所有用户，按创建时间降序排列
 *          用于管理界面显示用户列表
 */
QList<User> UserDao::getAllUsers()
{
    QList<User>users;
    QSqlDatabase db=DBConnector::beginTransaction();
    if(!db.open())return users;
    try {
        QSqlQuery query(db);
        query.prepare("SELECT user_id, username, password_hash, phone, role_id, created_at "
            "FROM user "
            "ORDER BY created_at DESC");
        if(!query.exec())throw query.lastError();
        // 遍历所有用户记录，构建用户对象列表
        while(query.next())
        {
            users.append(buildUserFromQuery(query));
        }
        DBConnector::commitTransaction(db);
        return users;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical()<<"error in getAllUsers"<<e.text();
        return QList<User>();
    }
}

/**
 * @brief 从查询结果构建用户对象的实现
 * @details 这是一个内部辅助方法，负责将数据库查询结果的各个字段
 *          映射到User对象的相应属性中
 */
User UserDao::buildUserFromQuery(const QSqlQuery &query)
{
    User user;
    user.setUserId(query.value("user_id").toInt());
    user.setUsername(query.value("username").toString());
    user.setPasswordHashFromDb(query.value("password_hash").toString()); // 从数据库设置已加密的密码
    user.setPhone(query.value("phone").toString());
    user.setRole(static_cast<User::Role>(query.value("role_id").toInt()));
    user.setCreatedAt(query.value("created_at").toDateTime());
    return user;
}

/**
 * @brief 获取用户总数的实现
 * @details 统计user表中的总记录数，用于系统概览和分页显示
 */
int UserDao::getTotalUserCount() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return 0;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT COUNT(*) FROM user");

        if (!query.exec() || !query.next()) throw query.lastError();

        int count = query.value(0).toInt();
        DBConnector::commitTransaction(db);
        return count;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取用户总数失败:" << e.text();
        return 0;
    }
}

/**
 * @brief 获取角色分布统计的实现
 * @details 按角色分组统计用户数量，用于系统管理和数据分析
 *          返回每个角色对应的用户数量
 */
QHash<User::Role, int> UserDao::getRoleDistribution() {
    QHash<User::Role, int> distribution;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return distribution;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT role_id, COUNT(*) as count "
            "FROM user "
            "GROUP BY role_id"
        );

        if (!query.exec()) throw query.lastError();

        // 遍历每个角色的统计结果
        while (query.next()) {
            distribution[static_cast<User::Role>(query.value(0).toInt())] = 
                query.value(1).toInt();
        }

        DBConnector::commitTransaction(db);
        return distribution;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取角色分布统计失败:" << e.text();
        return QHash<User::Role, int>();
    }
}

/**
 * @brief 获取用户活跃度统计的实现
 * @details 统计指定天数内用户的活跃程度
 *          注意：当前实现是基于用户创建时间的简单统计，
 *          实际应用中可能需要基于用户的操作日志来计算真正的活跃度
 */
QHash<int, int> UserDao::getUserActivityStats(int days) {
    QHash<int, int> activityStats;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return activityStats;

    try {
        QSqlQuery query(db);
        // 使用SQLite的datetime函数计算指定天数前的时间
        query.prepare(
            "SELECT user_id, COUNT(*) as activity_count "
            "FROM user "
            "WHERE created_at >= datetime('now', '-' || ? || ' days') "
            "GROUP BY user_id"
        );
        query.addBindValue(days);

        if (!query.exec()) throw query.lastError();

        // 构建用户活跃度映射
        while (query.next()) {
            activityStats[query.value(0).toInt()] = query.value(1).toInt();
        }

        DBConnector::commitTransaction(db);
        return activityStats;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取用户活跃度统计失败:" << e.text();
        return QHash<int, int>();
    }
}





































