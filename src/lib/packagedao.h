/**
 * @file packagedao.h
 * @brief 快件数据访问对象（DAO）头文件
 * @details 定义了快件相关的数据库操作接口，包括快件的创建、状态更新、查询、删除等基本CRUD操作，
 *          以及统计分析功能。支持按追踪号、取件码、收件人等多种方式查询快件信息。
 * @author
 * @version
 * @date
 */

#ifndef PACKAGEDAO_H
#define PACKAGEDAO_H
#include"package.h"
#include<optional>
#include<QSqlQuery>
#include<QHash>
#include<QPair>
#include<QDate>

/**
 * @class PackageDao
 * @brief 快件数据访问对象
 * @details 提供快件相关的数据库操作功能，包括：
 *          - 快件的创建、状态更新、删除
 *          - 多种查询方式：按追踪号、取件码、收件人查询
 *          - 快件状态统计和异常处理
 *          - 货架位置管理集成
 *          - 日期范围内的统计分析
 */
class PackageDao
{
public:
    /**
     * @brief 默认构造函数
     */
    PackageDao();
    
    /**
     * @brief 拷贝构造函数（默认实现）
     */
    PackageDao(const PackageDao &) = default;
    
    /**
     * @brief 移动构造函数（默认实现）
     */
    PackageDao(PackageDao &&) = default;
    
    /**
     * @brief 拷贝赋值运算符（默认实现）
     */
    PackageDao &operator=(const PackageDao &) = default;
    
    /**
     * @brief 移动赋值运算符（默认实现）
     */
    PackageDao &operator=(PackageDao &&) = default;
    
    /**
     * @brief 创建新快件
     * @param package 要创建的快件对象，包含追踪号、取件码、重量、类型等信息
     * @return QString 创建成功返回追踪号，失败返回空字符串
     * @note 该方法会自动验证位置ID的有效性，并更新货架位置信息
     */
    static QString createPackage(const Package &package);
    
    /**
     * @brief 更新快件状态
     * @param trackingNo 快件追踪号
     * @param newStatus 新的状态
     * @return bool 更新成功返回true，失败返回false
     * @note 状态更新可能涉及货架位置的分配或释放，如取件时释放货位
     */
    static bool updateStatus(QString trackingNo,Package::Status newStatus);
    
    /**
     * @brief 更新状态为异常并指定原因
     * @param trackingNo 快件单号
     * @param reason 异常原因
     * @return bool 是否成功
     * @details 将快件状态更新为异常状态，并记录异常原因，同时处理货架位置释放
     */
    static bool updateStatusToAnomaly(const QString& trackingNo, const QString& reason);
    
    /**
     * @brief 删除快件
     * @param trackingNo 要删除的快件追踪号
     * @return bool 删除成功返回true，失败返回false
     * @note 删除快件时会自动释放占用的货架位置
     */
    static bool deletePackage(const QString& trackingNo);
    
    /**
     * @brief 根据追踪号查找快件
     * @param trackingNo 快件追踪号
     * @return std::optional<Package> 查找成功返回快件对象，未找到返回std::nullopt
     */
    static std::optional<Package>findByTrackingNo(const QString &trackingNo);
    
    /**
     * @brief 通过取件码查找快件
     * @param pickupCode 取件码
     * @return std::optional<Package> 快件对象，未找到时返回std::nullopt
     * @details 取件码是用户取件的重要凭证，此方法用于取件验证
     */
    static std::optional<Package> findByPickupCode(const QString& pickupCode);

    /**
     * @brief 检查取件码是否已存在
     * @param pickupCode 取件码
     * @return bool 是否存在，true表示已存在
     * @details 用于确保取件码的唯一性，在生成新取件码时进行检查
     */
    static bool isPickupCodeExists(const QString& pickupCode);

    /**
     * @brief 查询所有未取件快件
     * @return QList<Package> 所有状态为待取件的快件列表
     * @details 主要用于显示当前待取件的快件，便于管理和用户查询
     */
    static QList<Package>findPendingPackage();

    /**
     * @brief 查询所有快件（所有状态）
     * @return QList<Package> 系统中所有快件的列表
     */
    static QList<Package>findAllPackages();

    /**
     * @brief 根据收件人ID查询包裹
     * @param receiverId 收件人用户ID
     * @return QList<Package> 该收件人的所有快件列表
     * @details 用于用户查询自己的快件信息
     */
    static QList<Package>findPackagesByReceiver(int receiverId);

    // 统计相关方法
    /**
     * @brief 获取快件状态统计
     * @return QHash<Package::Status, int> 状态->数量的映射
     * @details 统计各个状态的快件数量，用于系统运营分析
     */
    static QHash<Package::Status, int> getStatusStats();

    /**
     * @brief 获取快件类型统计
     * @return QHash<QString, int> 类型->数量的映射
     * @details 统计不同类型快件的数量分布
     */
    static QHash<QString, int> getTypeStats();

    /**
     * @brief 获取异常快件列表
     * @return QList<Package> 异常快件列表
     * @details 返回所有状态为异常的快件，用于异常处理和管理
     */
    static QList<Package> getAnomalyPackages();

    /**
     * @brief 获取每日快件统计
     * @param startDate 开始日期
     * @param endDate 结束日期
     * @return QHash<QDate, QPair<int, int>> 日期->(入库数,出库数)的映射
     * @details 统计指定日期范围内每日的快件入库和出库数量
     */
    static QHash<QDate, QPair<int, int>> getDailyStats(
        const QDate& startDate,
        const QDate& endDate
    );

    /**
     * @brief 更新统计缓存
     * @param date 日期
     * @return bool 是否成功
     * @details 更新指定日期的统计数据缓存，提高统计查询性能
     */
    static bool updateStatsCache(const QDate& date);
    
    // 位置相关方法（已注释）
    //static void setLocationCodeFromId(Package& package, int locationId);
    
private:
    /**
     * @brief 从查询结果构建快件对象
     * @param query 包含快件数据的SQL查询结果
     * @param db 数据库连接引用
     * @return Package 构建的快件对象
     * @details 内部辅助方法，将数据库查询结果转换为Package对象，
     *          可能需要额外的数据库查询来获取关联信息
     */
    static Package buildPackageFromQuery(const QSqlQuery &query,QSqlDatabase& db);
};

#endif // PACKAGEDAO_H
