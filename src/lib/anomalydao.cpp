/**
 * @file anomalydao.cpp
 * @brief 异常件数据访问对象（DAO）实现文件
 * @details 实现了异常件相关的数据库操作功能，包括异常记录的创建、查询、处理等功能。
 *          该文件负责快件异常情况的数据管理，支持批量操作、联表查询和完整的异常处理流程。
 * @author
 * @version
 * @date
 */

#include "anomalydao.h"
#include "dbconnector.h"
#include "shelfdao.h"
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

/**
 * @brief 默认构造函数实现
 */
AnomalyDao::AnomalyDao() {}

/**
 * @brief 创建异常记录的实现
 * @details 执行以下步骤：
 *          1. 验证异常原因的有效性
 *          2. 在数据库中插入异常记录
 *          3. 默认设置为未处理状态
 *          包含详细的调试日志和错误处理
 */
bool AnomalyDao::createAnomaly(int packageId, const QString& reason) {
    qDebug() << "=== AnomalyDao::createAnomaly 开始 ===";
    qDebug() << "包裹ID:" << packageId << "异常原因:" << reason;
    
    if (!Anomaly::isValidReason(reason)) {
        qWarning() << "异常原因无效:" << reason;
        return false;
    }
    
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        qCritical() << "数据库连接失败";
        return false;
    }
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "INSERT INTO anomaly (package_id, reason, handled, handled_by) "
            "VALUES (?, ?, 0, NULL)"
        );
        query.addBindValue(packageId);
        query.addBindValue(reason);
        
        if (!query.exec()) {
            qCritical() << "创建异常记录失败:" << query.lastError().text();
            throw query.lastError();
        }
        
        DBConnector::commitTransaction(db);
        qDebug() << "=== AnomalyDao::createAnomaly 成功完成 ===";
        return true;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "=== AnomalyDao::createAnomaly 失败 ===";
        qCritical() << "错误信息:" << e.text();
        return false;
    }
}

/**
 * @brief 根据包裹ID查找异常记录的实现
 * @details 查询指定包裹的异常记录，使用辅助方法构建Anomaly对象
 */
std::optional<Anomaly> AnomalyDao::findByPackageId(int packageId) {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT anomaly_id, package_id, reason, handled, handled_by "
            "FROM anomaly WHERE package_id = ?"
        );
        query.addBindValue(packageId);
        
        if (!query.exec()) throw query.lastError();
        
        if (!query.next()) {
            DBConnector::commitTransaction(db);
            return std::nullopt;
        }
        
        auto anomaly = buildAnomalyFromQuery(query);
        DBConnector::commitTransaction(db);
        return anomaly;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "查询异常记录失败:" << e.text();
        return std::nullopt;
    }
}

/**
 * @brief 获取未处理异常记录的实现
 * @details 查询所有处理状态为0（未处理）的异常记录
 *          按异常ID降序排列，最新的异常记录在前
 */
QList<Anomaly> AnomalyDao::findUnhandledAnomalies() {
    QList<Anomaly> anomalies;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return anomalies;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT anomaly_id, package_id, reason, handled, handled_by "
            "FROM anomaly WHERE handled = 0 "
            "ORDER BY anomaly_id DESC"
        );
        
        if (!query.exec()) throw query.lastError();
        
        while (query.next()) {
            anomalies.append(buildAnomalyFromQuery(query));
        }
        
        DBConnector::commitTransaction(db);
        return anomalies;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "查询未处理异常失败:" << e.text();
        return QList<Anomaly>();
    }
}

/**
 * @brief 获取所有异常记录的实现
 * @details 查询系统中所有异常记录，不论处理状态
 *          按异常ID降序排列
 */
QList<Anomaly> AnomalyDao::findAllAnomalies() {
    QList<Anomaly> anomalies;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return anomalies;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT anomaly_id, package_id, reason, handled, handled_by "
            "FROM anomaly "
            "ORDER BY anomaly_id DESC"
        );
        
        if (!query.exec()) throw query.lastError();
        
        while (query.next()) {
            anomalies.append(buildAnomalyFromQuery(query));
        }
        
        DBConnector::commitTransaction(db);
        return anomalies;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "查询所有异常记录失败:" << e.text();
        return QList<Anomaly>();
    }
}

/**
 * @brief 标记异常为已处理的实现
 * @details 更新异常记录的处理状态为1，并记录处理人ID
 */
bool AnomalyDao::markAsHandled(int anomalyId, int handledBy) {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return false;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "UPDATE anomaly SET handled = 1, handled_by = ? "
            "WHERE anomaly_id = ?"
        );
        query.addBindValue(handledBy);
        query.addBindValue(anomalyId);
        
        if (!query.exec()) throw query.lastError();
        
        DBConnector::commitTransaction(db);
        return query.numRowsAffected() > 0;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "标记异常为已处理失败:" << e.text();
        return false;
    }
}

/**
 * @brief 删除异常记录的实现
 * @details 根据包裹ID删除对应的异常记录
 */
bool AnomalyDao::deleteByPackageId(int packageId) {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return false;
    
    try {
        QSqlQuery query(db);
        query.prepare("DELETE FROM anomaly WHERE package_id = ?");
        query.addBindValue(packageId);
        
        if (!query.exec()) throw query.lastError();
        
        DBConnector::commitTransaction(db);
        return true;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "删除异常记录失败:" << e.text();
        return false;
    }
}

/**
 * @brief 批量创建异常记录的实现
 * @details 为多个包裹创建相同异常原因的记录
 *          返回实际成功创建的记录数量
 */
int AnomalyDao::batchCreateAnomalies(const QList<int>& packageIds, const QString& reason) {
    if (!Anomaly::isValidReason(reason)) {
        qWarning() << "异常原因无效:" << reason;
        return 0;
    }
    
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return 0;
    
    int successCount = 0;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "INSERT INTO anomaly (package_id, reason, handled, handled_by) "
            "VALUES (?, ?, 0, NULL)"
        );
        
        for (int packageId : packageIds) {
            query.addBindValue(packageId);
            query.addBindValue(reason);
            
            if (query.exec()) {
                successCount++;
            } else {
                qWarning() << "创建异常记录失败，包裹ID:" << packageId;
            }
        }
        
        DBConnector::commitTransaction(db);
        return successCount;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "批量创建异常记录失败:" << e.text();
        return 0;
    }
}

/**
 * @brief 从查询结果构建异常对象的实现
 * @details 这是一个内部辅助方法，负责：
 *          1. 从SQL查询结果中提取异常数据
 *          2. 设置异常原因（会自动解析异常类型）
 *          3. 构建完整的Anomaly对象
 */
Anomaly AnomalyDao::buildAnomalyFromQuery(const QSqlQuery& query) {
    Anomaly anomaly;
    anomaly.setAnomalyId(query.value("anomaly_id").toInt());
    anomaly.setPackageId(query.value("package_id").toInt());
    
    // 设置reason（这会自动解析并设置type）
    QString reason = query.value("reason").toString();
    anomaly.setReason(reason);
    
    anomaly.setHandled(query.value("handled").toBool());
    anomaly.setHandledBy(query.value("handled_by").toInt());
    return anomaly;
}

/**
 * @brief 联表查询异常记录和包裹信息的实现
 * @details 获取所有异常记录及其对应的包裹详细信息，避免N+1查询问题
 */
QList<QPair<Package, Anomaly>> AnomalyDao::findAllAnomaliesWithPackages() {
    QList<QPair<Package, Anomaly>> result;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return result;
    
    try {
        QSqlQuery query(db);
        // 使用INNER JOIN确保只返回有对应包裹的异常记录
        query.prepare(
            "SELECT "
            "p.package_id, p.tracking_no, p.pickup_code, p.weight, p.category, p.status, "
            "p.receiver_id, p.staff_id, p.location_id, p.created_at, "
            "a.anomaly_id, a.package_id as anomaly_package_id, a.reason, a.handled, a.handled_by "
            "FROM package p "
            "INNER JOIN anomaly a ON p.package_id = a.package_id "
            "ORDER BY a.anomaly_id DESC"
        );
        
        if (!query.exec()) throw query.lastError();
        
        // 遍历查询结果，构建Package和Anomaly对象对
        while (query.next()) {
            // 构建Package对象
            Package package = buildPackageFromJoinQuery(query, db);
            
            // 构建Anomaly对象
            Anomaly anomaly;
            anomaly.setAnomalyId(query.value("anomaly_id").toInt());
            anomaly.setPackageId(query.value("anomaly_package_id").toInt());
            anomaly.setReason(query.value("reason").toString());
            anomaly.setHandled(query.value("handled").toBool());
            anomaly.setHandledBy(query.value("handled_by").toInt());
            
            result.append(qMakePair(package, anomaly));
        }
        
        DBConnector::commitTransaction(db);
        return result;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "JOIN查询所有异常记录失败:" << e.text();
        return QList<QPair<Package, Anomaly>>();
    }
}

/**
 * @brief 联表查询未处理异常记录和包裹信息的实现
 * @details 与findAllAnomaliesWithPackages类似，但只返回未处理的异常记录
 */
QList<QPair<Package, Anomaly>> AnomalyDao::findUnhandledAnomaliesWithPackages() {
    QList<QPair<Package, Anomaly>> result;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return result;
    
    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT "
            "p.package_id, p.tracking_no, p.pickup_code, p.weight, p.category, p.status, "
            "p.receiver_id, p.staff_id, p.location_id, p.created_at, "
            "a.anomaly_id, a.package_id as anomaly_package_id, a.reason, a.handled, a.handled_by "
            "FROM package p "
            "INNER JOIN anomaly a ON p.package_id = a.package_id "
            "WHERE a.handled = 0 "  // 只查询未处理的异常
            "ORDER BY a.anomaly_id DESC"
        );
        
        if (!query.exec()) throw query.lastError();
        
        while (query.next()) {
            // 构建Package对象
            Package package = buildPackageFromJoinQuery(query, db);
            
            // 构建Anomaly对象
            Anomaly anomaly;
            anomaly.setAnomalyId(query.value("anomaly_id").toInt());
            anomaly.setPackageId(query.value("anomaly_package_id").toInt());
            anomaly.setReason(query.value("reason").toString());
            anomaly.setHandled(query.value("handled").toBool());
            anomaly.setHandledBy(query.value("handled_by").toInt());
            
            result.append(qMakePair(package, anomaly));
        }
        
        DBConnector::commitTransaction(db);
        return result;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "JOIN查询未处理异常记录失败:" << e.text();
        return QList<QPair<Package, Anomaly>>();
    }
}

/**
 * @brief 从联表查询结果构建包裹对象的实现
 * @details 这是一个内部辅助方法，用于从联表查询结果中构建Package对象
 *          复用ShelfDao的getLocationCode方法获取位置编码
 */
Package AnomalyDao::buildPackageFromJoinQuery(const QSqlQuery& query, QSqlDatabase& db) {
    int locationId = query.value("location_id").toInt();
    
    // 复用ShelfDao的getLocationCode方法获取位置编码
    auto localcode = ShelfDao::getLocationCode(locationId, db);
    
    // 构建Package对象，设置所有必要的属性
    Package package;
    package.setPackageId(query.value("package_id").toInt());
    package.setReceiver(query.value("receiver_id").toInt());
    package.setSender(query.value("staff_id").toInt());
    package.setType(query.value("category").toString());
    package.setStatus(static_cast<Package::Status>(query.value("status").toInt()));
    package.setWeight(query.value("weight").toFloat());
    package.setTrackingNo(query.value("tracking_no").toString());
    package.setPickupCode(query.value("pickup_code").toString());
    package.setLocationId(locationId);
    package.setLocationCode(localcode);
    package.setCreatedAt(query.value("created_at").toDateTime());
    
    return package;
} 
