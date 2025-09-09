/**
 * @file dbconnector.cpp
 * @brief 数据库连接器实现文件
 * @details 实现线程安全的数据库连接池管理和事务处理功能
 * @author
 * @date
 * @version 1.0
 * 
 * 实现特性：
 * - SQLite数据库连接池管理
 * - 多线程并发支持
 * - 完整的事务生命周期管理
 * - 数据库初始化和维护功能
 * - 连接自动恢复机制
 * 
 * 性能优化：
 * - WAL模式提高并发读写性能
 * - 连接池减少连接创建开销
 * - 缓存配置优化查询速度
 * - 繁忙超时避免死锁
 */

#include "dbconnector.h"
#include"user.h"
#include<QUuid>
#include<QDebug>
#include<QSqlQuery>
#include <QCoreApplication>
QMutex DBConnector::m_mutex;//互斥锁
QWaitCondition DBConnector::m_cond;
QQueue<QString> DBConnector::m_connections;
QThreadStorage<QString> DBConnector::m_threadConnections;
/*SqlDatabase DBConnector::getConnection()
{
    QMutexLocker locker(&m_mutex);
    while(m_connections.isEmpty())
    {
        m_cond.wait(&m_mutex);
    }
    return QSqlDatabase::database(m_connections.dequeue());
}*/

/**
 * @brief 释放数据库连接到连接池
 * @param db 要释放的数据库连接引用
 * @details 将使用完的数据库连接返回到连接池中，供其他线程使用
 * 
 * 处理流程：
 * 1. 加锁保证线程安全
 * 2. 检查连接状态
 * 3. 如果连接有效，直接返回池中
 * 4. 如果连接无效，重新创建连接后返回池中
 * 5. 清理线程本地连接数据
 * 6. 唤醒等待连接的线程
 * 
 * 错误处理：
 * - 连接断开时自动重建
 * - 重建失败时记录警告日志
 */
void DBConnector::releaseConnection(QSqlDatabase &db)
{
    QMutexLocker locker(&m_mutex);
    if(db.isOpen())
    {
        m_connections.enqueue(db.connectionName());
    }
    else
    {
        QString dbName = db.databaseName();
        QString newName = QUuid::createUuid().toString();
        QSqlDatabase newDb = QSqlDatabase::addDatabase("QSQLITE", newName);
        newDb.setDatabaseName(dbName);
        if (newDb.open())
        {
            m_connections.enqueue(newName);
            qDebug() << "Recreated database connection:" << newName;
        }
        else
        {
            qWarning() << "Failed to recreate database connection:" << newDb.lastError().text();
        }
    }
    m_threadConnections.setLocalData("");
    m_cond.wakeOne();
}

/**
 * @brief 初始化数据库连接池
 * @param poolSize 连接池大小，默认10个连接
 * @param dbName 数据库文件路径，空值时使用默认路径
 * @details 创建指定数量的SQLite数据库连接，并进行性能优化配置
 * 
 * 连接池配置：
 * - 数据库类型：QSQLITE
 * - 繁忙超时：30秒
 * - 外键约束：启用
 * - 日志模式：WAL（Write-Ahead Logging）
 * - 同步模式：NORMAL
 * - 临时存储：内存
 * - 缓存大小：10000页
 * 
 * 初始化流程：
 * 1. 清理现有连接
 * 2. 创建新连接
 * 3. 配置连接参数
 * 4. 测试连接可用性
 * 5. 添加到连接池
 */
void DBConnector::initializePool(int poolSize, const QString &dbName)
{
    QMutexLocker locker(&m_mutex);
#if 1
    auto str=QCoreApplication::applicationDirPath()+"/dilivery.db";
    qDebug()<<str;
#endif
    // 检查数据库名称
    QString dbPath = dbName;
    if (dbPath.isEmpty()) {
        // dbPath = QString::fromUtf8(qgetenv("TEST_DB_PATH"));
        // if (dbPath.isEmpty()) {
        //     qWarning() << "数据库路径未指定";
        //     return;
        // }
        dbPath = "E:\\qtclass\\Delivery_management\\src\\lib\\dilivery.db";
    }
    dbPath=str;
    qDebug() << "初始化数据库连接池，路径:" << dbPath;

    // 清理现有连接
    while (!m_connections.isEmpty()) {
        QString connName = m_connections.dequeue();
        {
            QSqlDatabase db = QSqlDatabase::database(connName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connName);
    }

    // 创建新的连接池
    for (int i = 0; i < poolSize; ++i) {
        QString connName = QUuid::createUuid().toString();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connName);
            db.setDatabaseName(dbPath);

            // 修改数据库配置
            db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=30000");

            if (db.open()) {
                // 启用外键约束和其他配置
                QSqlQuery query(db);
                if (!query.exec("PRAGMA foreign_keys = ON")) {
                    qWarning() << "启用外键约束失败:" << query.lastError().text();
                }
                if (!query.exec("PRAGMA journal_mode = WAL")) {
                    qWarning() << "设置journal_mode失败:" << query.lastError().text();
                }
                if (!query.exec("PRAGMA synchronous = NORMAL")) {
                    qWarning() << "设置synchronous失败:" << query.lastError().text();
                }
                if (!query.exec("PRAGMA temp_store = MEMORY")) {
                    qWarning() << "设置temp_store失败:" << query.lastError().text();
                }
                if (!query.exec("PRAGMA cache_size = 10000")) {
                    qWarning() << "设置cache_size失败:" << query.lastError().text();
                }

                m_connections.enqueue(connName);
                qDebug() << "创建数据库连接成功:" << connName;
                qDebug() << "连接选项:" << db.connectOptions();
            } else {
                qWarning() << "创建数据库连接失败:" << db.lastError().text();
                qWarning() << "错误详情:" << db.lastError().databaseText();
            }
        }
    }

    qDebug() << "连接池初始化完成，可用连接数:" << m_connections.size();
}

/**
 * @brief 初始化数据库基础数据
 * @return true 初始化成功，false 初始化失败
 * @details 在数据库中创建系统运行所需的基础数据
 * 
 * 初始化内容：
 * 1. 权限数据：定义系统各种操作权限
 *    - manage_package_all: 包裹管理全权限
 *    - manage_package_pickup: 包裹管理仅取件权限
 *    - manage_anomaly: 异常管理权限
 *    - manage_user_all: 用户管理全权限
 *    - manage_user_limited: 用户管理受限权限
 *    - view_dashboard: 仪表盘查看权限
 * 
 * 2. 角色数据：定义系统用户角色
 *    - 系统管理员：拥有所有权限
 *    - 站点管理：管理站点运营
 *    - 快递员：处理包裹收发
 *    - 普通用户：使用快递服务
 * 
 * 3. 角色权限关联：建立角色与权限的映射关系
 * 
 * 4. 编码规则：包裹编号生成规则
 *    - YTO格式：YTO{YYYYMMDD}{NNNN}
 *    - SF格式：SF{YYYYMMDD}{NNNN}
 *    - ZTO格式：ZTO{YYYYMMDD}{NNNN}
 * 
 * 5. 货架数据：仓储区域配置
 *    - A区：5层货架
 *    - B区：5层货架
 *    - C区：4层货架
 *    - D区：4层货架
 * 
 * 6. 货架位置：详细的存储位置
 *    - A、B区：每层10个位置
 *    - C、D区：每层8个位置
 * 
 * 7. 默认管理员：创建初始管理员账户
 *    - 用户名：admin
 *    - 密码：admin124
 *    - 手机：13800000000
 *    - 角色：系统管理员
 * 
 * 错误处理：
 * - 使用事务确保数据一致性
 * - 检查数据是否已存在，避免重复插入
 * - 失败时自动回滚
 */
bool DBConnector::initializeDatabase()
{
    qDebug() << "开始初始化数据库基础数据...";

    QSqlDatabase db = beginTransaction();
    if (!db.isOpen()) {
        qCritical() << "无法获取数据库连接";
        return false;
    }

    try {
        QSqlQuery query(db);

        // 插入权限数据
        query.exec("SELECT COUNT(*) FROM permission");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入权限数据...";

            QStringList permissions = {
                "INSERT INTO permission (perm_id, perm_code) VALUES (1, 'manage_package_all')",        // 包裹管理(全权限)
                "INSERT INTO permission (perm_id, perm_code) VALUES (2, 'manage_package_pickup')",      // 包裹管理(仅限取件和查看详细)
                "INSERT INTO permission (perm_id, perm_code) VALUES (3, 'manage_anomaly')",             // 异常管理
                "INSERT INTO permission (perm_id, perm_code) VALUES (4, 'manage_user_all')",            // 用户管理(all用户)
                "INSERT INTO permission (perm_id, perm_code) VALUES (5, 'manage_user_limited')",        // 用户管理(除了总管理员)
                "INSERT INTO permission (perm_id, perm_code) VALUES (6, 'view_dashboard')"              // 查看仪表盘
            };

            for (const QString &sql : permissions) {
                if (!query.exec(sql)) {
                    qWarning() << "插入权限数据失败:" << query.lastError().text();
                }
            }
            qDebug() << "权限数据插入完成";
        } else {
            qDebug() << "权限表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 插入基础角色数据
        query.exec("SELECT COUNT(*) FROM role");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入基础角色数据...";

            QStringList roles = {
                "INSERT INTO role (role_id, role_name, description) VALUES (1, '系统管理员', '拥有系统所有权限')",
                "INSERT INTO role (role_id, role_name, description) VALUES (2, '站点管理', '管理站点运营')",
                "INSERT INTO role (role_id, role_name, description) VALUES (3, '快递员', '处理包裹收发')",
                "INSERT INTO role (role_id, role_name, description) VALUES (4, '普通用户', '使用快递服务')"
            };

            for (const QString &sql : roles) {
                if (!query.exec(sql)) {
                    qWarning() << "插入角色数据失败:" << query.lastError().text();
                }
            }
            qDebug() << "基础角色数据插入完成";
        } else {
            qDebug() << "角色表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 插入角色权限关联数据
        query.exec("SELECT COUNT(*) FROM role_permission");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入角色权限关联数据...";

            QStringList rolePermissions = {
                // 系统管理员(1) - 所有权限
                "INSERT INTO role_permission (role_id, perm_id) VALUES (1, 1)", // 包裹管理(全权限)
                "INSERT INTO role_permission (role_id, perm_id) VALUES (1, 3)", // 异常管理
                "INSERT INTO role_permission (role_id, perm_id) VALUES (1, 4)", // 用户管理(all用户)
                "INSERT INTO role_permission (role_id, perm_id) VALUES (1, 6)", // 查看仪表盘

                // 站点管理(2) - 站点运营权限，但不能管理总管理员
                "INSERT INTO role_permission (role_id, perm_id) VALUES (2, 1)", // 包裹管理(全权限)
                "INSERT INTO role_permission (role_id, perm_id) VALUES (2, 3)", // 异常管理
                "INSERT INTO role_permission (role_id, perm_id) VALUES (2, 5)", // 用户管理(除了总管理员)
                "INSERT INTO role_permission (role_id, perm_id) VALUES (2, 6)", // 查看仪表盘

                // 快递员(3) - 基础操作权限，不能查看仪表盘
                "INSERT INTO role_permission (role_id, perm_id) VALUES (3, 1)", // 包裹管理(全权限)
                "INSERT INTO role_permission (role_id, perm_id) VALUES (3, 3)", // 异常管理

                // 普通用户(4) - 仅取件和查看权限
                "INSERT INTO role_permission (role_id, perm_id) VALUES (4, 2)"  // 包裹管理(仅限取件和查看详细)
            };

            for (const QString &sql : rolePermissions) {
                if (!query.exec(sql)) {
                    qWarning() << "插入角色权限关联失败:" << query.lastError().text();
                }
            }
            qDebug() << "角色权限关联数据插入完成";
        } else {
            qDebug() << "角色权限关联表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 插入编码规则数据
        query.exec("SELECT COUNT(*) FROM code_rule");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入编码规则数据...";

            QStringList codeRules = {
                "INSERT INTO code_rule (rule_id, pattern, active) VALUES (1, 'YTO{YYYYMMDD}{NNNN}', 1)",
                "INSERT INTO code_rule (rule_id, pattern, active) VALUES (2, 'SF{YYYYMMDD}{NNNN}', 0)",
                "INSERT INTO code_rule (rule_id, pattern, active) VALUES (3, 'ZTO{YYYYMMDD}{NNNN}', 0)"
            };

            for (const QString &sql : codeRules) {
                if (!query.exec(sql)) {
                    qWarning() << "插入编码规则失败:" << query.lastError().text();
                }
            }
            qDebug() << "编码规则数据插入完成";
        } else {
            qDebug() << "编码规则表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 插入基础货架数据
        query.exec("SELECT COUNT(*) FROM shelf");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入基础货架数据...";

            QStringList shelves = {
                "INSERT INTO shelf (zone, max_layer) VALUES ('A', 5)",
                "INSERT INTO shelf (zone, max_layer) VALUES ('B', 5)",
                "INSERT INTO shelf (zone, max_layer) VALUES ('C', 4)",
                "INSERT INTO shelf (zone, max_layer) VALUES ('D', 4)"
            };

            for (const QString &sql : shelves) {
                if (!query.exec(sql)) {
                    qWarning() << "插入货架数据失败:" << query.lastError().text();
                }
            }
            qDebug() << "基础货架数据插入完成";
        } else {
            qDebug() << "货架表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 插入货架位置数据
        query.exec("SELECT COUNT(*) FROM shelf_location");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "插入货架位置数据...";

            // A区和B区：5层，每层10个位置
            for (int shelfId = 1; shelfId <= 2; shelfId++) {
                for (int layer = 1; layer <= 5; layer++) {
                    for (int number = 1; number <= 10; number++) {
                        QString locationSql = QString(
                                                  "INSERT INTO shelf_location (shelf_id, layer, number, is_occupied) "
                                                  "VALUES (%1, %2, %3, 0)")
                                                  .arg(shelfId).arg(layer).arg(number);

                        if (!query.exec(locationSql)) {
                            qWarning() << "插入货架位置失败:" << query.lastError().text();
                        }
                    }
                }
            }

            // C区和D区：4层，每层8个位置
            for (int shelfId = 3; shelfId <= 4; shelfId++) {
                for (int layer = 1; layer <= 4; layer++) {
                    for (int number = 1; number <= 8; number++) {
                        QString locationSql = QString(
                                                  "INSERT INTO shelf_location (shelf_id, layer, number, is_occupied) "
                                                  "VALUES (%1, %2, %3, 0)")
                                                  .arg(shelfId).arg(layer).arg(number);

                        if (!query.exec(locationSql)) {
                            qWarning() << "插入货架位置失败:" << query.lastError().text();
                        }
                    }
                }
            }
            qDebug() << "货架位置数据插入完成";
        } else {
            qDebug() << "货架位置表已有数据，跳过插入。当前记录数:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        // 创建默认管理员账户
        query.exec("SELECT COUNT(*) FROM user WHERE role_id = 1");
        if (query.next() && query.value(0).toInt() == 0) {
            qDebug() << "创建默认管理员账户...";

            // 创建一个默认的管理员账户：admin/admin123
            // 使用User类生成正确的密码哈希
            User adminUser;
            adminUser.setUsername("admin");
            adminUser.setPasswordHash("admin124");
            adminUser.setPhone("13800000000");
            adminUser.setRole(User::Admin);

            query.prepare("INSERT INTO user (username, password_hash, phone, role_id) VALUES (?, ?, ?, ?)");
            query.addBindValue(adminUser.username());
            query.addBindValue(adminUser.passwordHashString());
            query.addBindValue(adminUser.phone());
            query.addBindValue(static_cast<int>(adminUser.role()));

            if (!query.exec()) {
                qWarning() << "创建默认管理员失败:" << query.lastError().text();
            } else {
                qDebug() << "默认管理员账户创建成功 (用户名: admin, 密码: admin124)";
            }
        } else {
            qDebug() << "管理员账户已存在，跳过创建。当前管理员数量:" << (query.isValid() ? query.value(0).toInt() : -1);
        }

        commitTransaction(db);
        qDebug() << "数据库初始化完成";
        return true;

    } catch (const QSqlError &e) {
        rollbackTransaction(db);
        qCritical() << "数据库初始化失败:" << e.text();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return false;
    }
}

/**
 * @brief 清空所有数据表的数据
 * @return true 清空成功，false 清空失败
 * @details 删除数据库中所有表的数据，但保留表结构
 * 
 * 清空策略：
 * 1. 临时禁用外键约束，避免删除时的依赖问题
 * 2. 先更新外键字段为NULL，解除关联关系
 * 3. 按照依赖关系有序删除数据（先子表后父表）
 * 4. 重置SQLite的自增序列
 * 5. 强制清空所有表（最后保障）
 * 6. 重新启用外键约束
 * 
 * 删除顺序：
 * - anomaly（异常表）
 * - audit_log（审计日志表）
 * - package（包裹表）
 * - shelf_location（货架位置表）
 * - shelf（货架表）
 * - user（用户表）
 * - role_permission（角色权限关联表）
 * - role（角色表）
 * - permission（权限表）
 * - code_rule（编码规则表）
 * - stats_cache（统计缓存表）
 * 
 * 安全性：
 * - 使用事务确保操作原子性
 * - 失败时自动回滚
 * - 详细的错误日志记录
 */
bool DBConnector::clearAllData()
{
    qDebug() << "开始清空所有数据表...";

    QSqlDatabase db = beginTransaction();
    if (!db.isOpen()) {
        qCritical() << "无法获取数据库连接";
        return false;
    }

    try {
        QSqlQuery query(db);

        // 临时禁用外键约束
        if (!query.exec("PRAGMA foreign_keys = OFF")) {
            qWarning() << "禁用外键约束失败:" << query.lastError().text();
        } else {
            qDebug() << "外键约束已禁用";
        }

        // 先更新有外键关联的字段为NULL，避免外键约束问题
        QStringList updateQueries = {
            "UPDATE shelf_location SET package_id = NULL WHERE package_id IS NOT NULL",
            "UPDATE anomaly SET handled_by = NULL WHERE handled_by IS NOT NULL"
        };

        for (const QString &sql : updateQueries) {
            if (!query.exec(sql)) {
                qDebug() << "更新外键字段（可忽略）:" << sql << "-" << query.lastError().text();
            } else {
                qDebug() << "成功更新:" << sql;
            }
        }

        // 按依赖关系顺序删除数据（先删除依赖表，再删除被依赖表）
        QStringList deleteQueries = {
            "DELETE FROM anomaly",             // 异常表（依赖包裹和用户）
            "DELETE FROM audit_log",           // 审计日志表（依赖用户）
            "DELETE FROM package",             // 包裹表（依赖用户和货架位置）
            "DELETE FROM shelf_location",      // 货架位置表（依赖货架和包裹）
            "DELETE FROM shelf",               // 货架表
            "DELETE FROM user",                // 用户表（依赖角色）
            "DELETE FROM role_permission",     // 角色权限关联表（依赖角色和权限）
            "DELETE FROM role",                // 角色表
            "DELETE FROM permission",          // 权限表
            "DELETE FROM code_rule",           // 编码规则表
            "DELETE FROM stats_cache"         // 统计缓存表
        };

        for (const QString &sql : deleteQueries) {
            if (!query.exec(sql)) {
                qWarning() << "执行删除失败:" << sql << "-" << query.lastError().text();
                // 继续执行，不中断
            } else {
                qDebug() << "成功执行:" << sql;
            }
        }

        // 重置自增序列（SQLite特有）
        QStringList resetQueries = {
            "DELETE FROM sqlite_sequence WHERE name='anomaly'",
            "DELETE FROM sqlite_sequence WHERE name='audit_log'",
            "DELETE FROM sqlite_sequence WHERE name='package'",
            "DELETE FROM sqlite_sequence WHERE name='shelf_location'",
            "DELETE FROM sqlite_sequence WHERE name='shelf'",
            "DELETE FROM sqlite_sequence WHERE name='user'"
        };

        for (const QString &sql : resetQueries) {
            if (!query.exec(sql)) {
                // 不是所有表都有自增字段，所以这些错误可以忽略
                qDebug() << "重置序列（可忽略）:" << sql << "-" << query.lastError().text();
            } else {
                qDebug() << "成功重置序列:" << sql;
            }
        }

        // 强制清空所有表（最后手段）
        QStringList forceDeleteQueries = {
            "DELETE FROM anomaly",
            "DELETE FROM audit_log",
            "DELETE FROM package",
            "DELETE FROM shelf_location",
            "DELETE FROM shelf",
            "DELETE FROM user",
            "DELETE FROM role_permission",
            "DELETE FROM role",
            "DELETE FROM permission",
            "DELETE FROM code_rule",
            "DELETE FROM stats_cache"
        };

        qDebug() << "执行强制清空...";
        for (const QString &sql : forceDeleteQueries) {
            query.exec(sql); // 忽略错误，强制执行
        }

        // 重新启用外键约束
        if (!query.exec("PRAGMA foreign_keys = ON")) {
            qWarning() << "重新启用外键约束失败:" << query.lastError().text();
        } else {
            qDebug() << "外键约束已重新启用";
        }

        commitTransaction(db);
        qDebug() << "所有数据表清空完成";
        return true;

    } catch (const QSqlError &e) {
        rollbackTransaction(db);
        qCritical() << "清空数据表失败:" << e.text();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return false;
    }
}

/**
 * @brief 开始数据库事务
 * @return 数据库连接对象，失败时返回无效连接
 * @details 从连接池获取一个可用连接并开始事务
 * 
 * 工作流程：
 * 1. 加锁保证线程安全
 * 2. 检查当前线程是否已有事务在进行（不允许嵌套事务）
 * 3. 如果没有事务，从连接池获取连接
 * 4. 连接池为空时等待可用连接
 * 5. 获取连接后开始事务
 * 6. 将连接保存到线程本地存储
 * 
 * 线程安全：
 * - 使用互斥锁保护连接池
 * - 使用条件变量等待可用连接
 * - 线程本地存储管理当前连接
 * 
 * 错误处理：
 * - 不允许嵌套事务
 * - 事务开始失败时释放连接
 * - 详细的错误日志记录
 */
QSqlDatabase DBConnector::beginTransaction()
{
    QMutexLocker locker(&m_mutex);
    if(m_threadConnections.hasLocalData()&&!m_threadConnections.localData().isEmpty())
    {
        qDebug()<<"the multiple begin is baned";
        return QSqlDatabase();
    }
    if(!m_threadConnections.hasLocalData()||m_threadConnections.localData().isEmpty())
    {
        while(m_connections.isEmpty())
        {
            m_cond.wait(&m_mutex);
        }
        QString dbName=m_connections.dequeue();
        m_threadConnections.setLocalData(dbName);
    }
    QSqlDatabase db=QSqlDatabase::database(m_threadConnections.localData());
    if(db.isOpen()&&db.transaction())
    {
        return db;
    }
    else
    {
        m_connections.enqueue(db.connectionName());//返回连接名
        m_threadConnections.setLocalData("");//将线程设置为空
        qDebug()<<"error:"<<db.lastError().text();
        return QSqlDatabase();//失败,返回空连接
    }
}

/**
 * @brief 提交数据库事务
 * @param db 要提交的数据库连接引用
 * @return true 提交成功，false 提交失败
 * @details 提交当前线程的事务并释放连接回连接池
 * 
 * 验证检查：
 * - 检查连接是否有效
 * - 验证连接是否属于当前线程
 * - 确保连接状态正常
 * 
 * 处理流程：
 * 1. 验证连接有效性
 * 2. 提交事务
 * 3. 释放连接回连接池
 * 4. 清理线程本地数据
 * 
 * 错误处理：
 * - 连接验证失败时记录错误
 * - 提交失败时记录详细信息
 * - 无论成功失败都释放连接
 */
bool DBConnector::commitTransaction(QSqlDatabase &db)
{
    if(!db.isValid()||db.connectionName()!=m_threadConnections.localData())
    {
        qDebug()<<"commit db is error";
        return false;
    }
    bool result = db.commit();
    DBConnector::releaseConnection(db);
    if(!result) qDebug()<<"commit false here";
    return result;
}

/**
 * @brief 回滚数据库事务
 * @param db 要回滚的数据库连接引用
 * @return true 回滚成功，false 回滚失败
 * @details 回滚当前线程的事务并释放连接回连接池
 * 
 * 验证检查：
 * - 检查连接是否有效
 * - 验证连接是否属于当前线程
 * - 确保连接状态正常
 * 
 * 处理流程：
 * 1. 验证连接有效性
 * 2. 回滚事务
 * 3. 释放连接回连接池
 * 4. 清理线程本地数据
 * 
 * 使用场景：
 * - 业务逻辑执行失败
 * - 数据验证不通过
 * - 异常处理中的清理操作
 * 
 * 错误处理：
 * - 连接验证失败时记录错误
 * - 回滚失败时记录详细信息
 * - 无论成功失败都释放连接
 */
bool DBConnector::rollbackTransaction(QSqlDatabase &db)
{
    if(!db.isValid()||db.connectionName()!=m_threadConnections.localData())
    {
        qDebug()<<"roll db is error";
        return false;
    }
    bool result = db.rollback();
    DBConnector::releaseConnection(db);
    if(!result)
    {
        qDebug()<<"rollback false";
    }
    return result;
}

/*bool DBConnector::beginTransaction()
{
    QMutexLocker locker(&m_mutex);
    if(!m_threadConnections.hasLocalData()||m_threadConnections.localData().isEmpty())
    {
        while(m_connections.isEmpty())
        {
            m_cond.wait(&m_mutex);
        }
        QString dbName=m_connections.dequeue();
        m_threadConnections.setLocalData(dbName);
    }

    QSqlDatabase db=QSqlDatabase::database(m_threadConnections.localData());

    if(!db.isOpen())
    {
        qDebug()<<"error open";
        return 0;
    }

    bool result=db.transaction();
    if(!result)
    {
        qDebug()<<"failed to start";
    }
    return result;

}*/

/*bool DBConnector::commitTransaction()
{
    if(!m_threadConnections.hasLocalData()||m_threadConnections.localData().isEmpty())
    {
        qDebug()<<"error commit";
        return 0;
    }
    QSqlDatabase db=QSqlDatabase::database(m_threadConnections.localData());

    bool result =db.commit();
    if(!result)
    {
        qDebug()<<"commit false: "<<db.lastError().text();
    }
    //释放连接回归连接池
    QMutexLocker loker(&m_mutex);
    m_connections.enqueue(m_threadConnections.localData());
    m_threadConnections.setLocalData("");
    m_cond.wakeOne();

    return result;
}

bool DBConnector::rollbackTransaction()
{
    if(!m_threadConnections.hasLocalData()||m_threadConnections.localData().isEmpty())
    {
        qDebug()<<"error rollback";
        return 0;
    }
    QSqlDatabase db=QSqlDatabase::database(m_threadConnections.localData());

    bool result =db.rollback();
    if(!result)
    {
        qDebug()<<"error:"<<db.lastError().text();
    }
    //释放连接
    QMutexLocker loker(&m_mutex);
    m_connections.enqueue(m_threadConnections.localData());
    m_threadConnections.setLocalData("");
    m_cond.wakeOne();
    return result;
}*/



