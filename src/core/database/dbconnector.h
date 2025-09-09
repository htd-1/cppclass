/**
 * @file dbconnector.h
 * @brief 数据库连接器头文件
 * @details 提供线程安全的数据库连接池管理，支持事务处理和数据库初始化
 * @author
 * @date
 * @version
 * 
 * 主要功能：
 * - 数据库连接池管理，支持多线程并发访问
 * - 事务管理（开始、提交、回滚）
 * - 数据库表结构和基础数据初始化
 * - 数据清空功能
 * - 线程安全的连接分配与释放
 */

#ifndef DBCONNECTOR_H
#define DBCONNECTOR_H
#include<QDebug>
#include<QSqlDatabase>
#include<QSqlError>
#include<QMutex>
#include<QQueue>
#include<QWaitCondition>
#include<QThreadStorage>

/**
 * @class DBConnector
 * @brief 数据库连接器类
 * @details 单例模式的数据库连接管理器，提供线程安全的数据库操作
 * 
 * 特性：
 * - 连接池管理：维护多个数据库连接，提高并发性能
 * - 线程安全：使用互斥锁和条件变量确保多线程安全
 * - 事务支持：提供完整的事务生命周期管理
 * - 自动重连：连接断开时自动重建连接
 */
class DBConnector
{
public:
    //static QSqlDatabase getConnection();//获得数据库连接

    /**
     * @brief 初始化数据库连接池
     * @param poolSize 连接池大小，默认为10个连接
     * @param dbName 数据库文件路径，为空时使用默认路径
     * @details 创建指定数量的数据库连接，配置SQLite参数以优化性能
     * 
     * 连接池配置：
     * - 启用外键约束
     * - 设置WAL模式提高并发性能
     * - 配置缓存大小和同步模式
     * - 设置繁忙超时时间
     */
    static void initializePool(int poolSize=10, const QString &dbName = QString());

    /**
     * @brief 初始化数据库表结构和基础数据
     * @return 初始化是否成功
     * @details 创建数据库的基础数据，包括：
     * - 权限数据：系统各种操作权限
     * - 角色数据：系统管理员、站点管理、快递员、普通用户
     * - 角色权限关联：定义各角色的权限范围
     * - 编码规则：包裹编号生成规则
     * - 货架数据：仓储区域和位置信息
     * - 默认管理员账户：系统初始管理员
     */
    static bool initializeDatabase();

    /**
     * @brief 清空所有数据表的数据（保留表结构）
     * @return 清空是否成功
     * @details 按照外键依赖关系有序删除所有表数据，并重置自增序列
     * 
     * 清空顺序：
     * 1. 临时禁用外键约束
     * 2. 按依赖关系删除数据（先子表后父表）
     * 3. 重置自增序列
     * 4. 重新启用外键约束
     */
    static bool clearAllData();

    /**
     * @brief 开始数据库事务
     * @return 数据库连接对象，失败时返回无效连接
     * @details 从连接池获取一个连接并开始事务
     * 
     * 特性：
     * - 每个线程只能同时进行一个事务
     * - 使用线程本地存储管理连接
     * - 连接池为空时会等待可用连接
     */
    static QSqlDatabase beginTransaction();//开启事务

    /**
     * @brief 提交事务
     * @param db 要提交的数据库连接
     * @return 提交是否成功
     * @details 提交事务并将连接返回到连接池
     */
    static bool commitTransaction(QSqlDatabase &db);//提交事务

    /**
     * @brief 回滚事务
     * @param db 要回滚的数据库连接
     * @return 回滚是否成功
     * @details 回滚事务并将连接返回到连接池
     */
    static bool rollbackTransaction(QSqlDatabase &db);//回滚事务

private:
    /**
     * @brief 私有构造函数
     * @details 单例模式实现，禁止外部直接创建实例
     */
    DBConnector()=delete;//单例的实现不需要公有的构造函数以及析构函数

    /**
     * @brief 私有析构函数
     * @details 全局只有一个实例或每个线程只有一个实例,资源在程序结束时被正确释放
     */
    ~DBConnector()=delete;//全局只有一个实例或每个线程只有一个实例,资源在程序结束时被正确释放

    /**
     * @brief 释放数据库连接
     * @param db 要释放的数据库连接
     * @details 将连接返回到连接池，如果连接已断开则重新创建
     * 
     * 处理逻辑：
     * - 检查连接是否有效
     * - 有效连接直接返回池中
     * - 无效连接重新创建后返回池中
     * - 清理线程本地数据
     * - 唤醒等待连接的线程
     */
    static void releaseConnection(QSqlDatabase &db);//释放数据库连接  私有连接，不需要对外露接口

    static QMutex m_mutex;//互斥锁 用于线程同步
    static QWaitCondition m_cond; // 条件变量，用于等待可用连接
    static QQueue<QString> m_connections; // 存储可用连接名称的队列

    //存储线程使用连接
    static QThreadStorage<QString> m_threadConnections;
};

#endif // DBCONNECTOR_H
