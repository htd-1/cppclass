/**
 * @file anomalydao.h
 * @brief 异常件数据访问对象（DAO）头文件
 * @details 定义了异常件相关的数据库操作接口，包括异常记录的创建、查询、处理等功能。
 *          该模块负责快件异常情况的数据管理，支持批量操作和联表查询。
 * @author
 * @version
 * @date
 */

#ifndef ANOMALYDAO_H
#define ANOMALYDAO_H

#include "anomaly.h"
#include "package.h"
#include <QString>
#include <QList>
#include <QPair>
#include <optional>
#include <QSqlQuery>
#include <QSqlDatabase>

/**
 * @brief 异常件数据访问对象
 * @details 适应现有的anomaly表结构，提供异常件相关的数据库操作功能：
 *          - 异常记录的创建和删除
 *          - 按不同条件查询异常记录
 *          - 异常处理状态管理
 *          - 批量操作支持
 *          - 与快件信息的联表查询
 *          支持事务操作和详细的错误处理
 */
class AnomalyDao {
public:
    /**
     * @brief 默认构造函数
     */
    AnomalyDao();
    
    /**
     * @brief 拷贝构造函数（默认实现）
     */
    AnomalyDao(const AnomalyDao &) = default;
    
    /**
     * @brief 移动构造函数（默认实现）
     */
    AnomalyDao(AnomalyDao &&) = default;
    
    /**
     * @brief 拷贝赋值运算符（默认实现）
     */
    AnomalyDao &operator=(const AnomalyDao &) = default;
    
    /**
     * @brief 移动赋值运算符（默认实现）
     */
    AnomalyDao &operator=(AnomalyDao &&) = default;

    /**
     * @brief 创建异常记录
     * @param packageId 快件ID
     * @param reason 异常原因
     * @return bool 是否成功
     * @details 为指定快件创建异常记录，会自动验证异常原因的有效性。
     *          新创建的异常记录默认为未处理状态。
     */
    static bool createAnomaly(int packageId, const QString& reason);

    /**
     * @brief 根据包裹ID查找异常记录
     * @param packageId 包裹ID
     * @return std::optional<Anomaly> 异常记录
     * @details 查找指定包裹的异常记录，一个包裹通常只有一条异常记录
     */
    static std::optional<Anomaly> findByPackageId(int packageId);

    /**
     * @brief 获取所有未处理的异常记录
     * @return QList<Anomaly> 异常记录列表
     * @details 返回所有处理状态为未处理的异常记录，按异常ID降序排列
     */
    static QList<Anomaly> findUnhandledAnomalies();

    /**
     * @brief 获取所有异常记录（包括已处理和未处理的）
     * @return QList<Anomaly> 异常记录列表
     * @details 返回系统中所有异常记录，按异常ID降序排列
     */
    static QList<Anomaly> findAllAnomalies();

    /**
     * @brief 标记异常为已处理
     * @param anomalyId 异常ID
     * @param handledBy 处理人ID
     * @return bool 是否成功
     * @details 将指定异常记录标记为已处理状态，并记录处理人信息
     */
    static bool markAsHandled(int anomalyId, int handledBy);

    /**
     * @brief 删除异常记录
     * @param packageId 包裹ID
     * @return bool 是否成功
     * @details 删除指定包裹的异常记录，通常在问题解决后调用
     */
    static bool deleteByPackageId(int packageId);

    /**
     * @brief 批量创建异常记录
     * @param packageIds 包裹ID列表
     * @param reason 异常原因
     * @return int 成功创建的记录数
     * @details 为多个包裹批量创建相同异常原因的记录，
     *          返回实际成功创建的记录数量
     */
    static int batchCreateAnomalies(const QList<int>& packageIds, const QString& reason);

    /**
     * @brief 使用JOIN查询获取所有异常件及其包裹信息
     * @return QList<QPair<Package, Anomaly>> 异常件和包裹信息的配对列表
     * @details 通过联表查询同时获取异常记录和对应的包裹详细信息，
     *          避免多次查询提高性能
     */
    static QList<QPair<Package, Anomaly>> findAllAnomaliesWithPackages();

    /**
     * @brief 使用JOIN查询获取未处理的异常件及其包裹信息
     * @return QList<QPair<Package, Anomaly>> 异常件和包裹信息的配对列表
     * @details 通过联表查询获取未处理异常记录和对应的包裹信息，
     *          用于异常处理界面显示
     */
    static QList<QPair<Package, Anomaly>> findUnhandledAnomaliesWithPackages();

private:
    /**
     * @brief 从查询结果构建异常对象
     * @param query SQL查询结果
     * @return Anomaly 异常对象
     * @details 内部辅助方法，将数据库查询结果转换为Anomaly对象
     */
    static Anomaly buildAnomalyFromQuery(const QSqlQuery& query);

    /**
     * @brief 从JOIN查询结果构建包裹对象
     * @param query 查询结果
     * @param db 数据库连接
     * @return Package 包裹对象
     * @details 内部辅助方法，从联表查询结果中构建Package对象，
     *          可能需要额外的数据库查询来获取完整的包裹信息
     */
    static Package buildPackageFromJoinQuery(const QSqlQuery& query, QSqlDatabase& db);
};

#endif // ANOMALYDAO_H 
