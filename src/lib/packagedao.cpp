/**
 * @file packagedao.cpp
 * @brief 快件数据访问对象（DAO）实现文件
 * @details 实现了快件相关的数据库操作功能，包括快件的创建、状态更新、查询、删除等基本CRUD操作，
 *          以及统计分析功能。特别处理了与货架位置管理的集成，确保快件状态变化时货位的正确分配和释放。
 * @author
 * @version
 * @date
 */

#include "packagedao.h"
#include "shelfdao.h"
#include <QDebug>
#include<QSqlDatabase>
#include"dbconnector.h"
#include<QSqlQuery>

/**
 * @brief 默认构造函数实现
 */
PackageDao::PackageDao() {}

/**
 * @brief 创建快件的实现
 * @details 执行以下步骤：
 *          1. 验证位置ID的有效性
 *          2. 检查位置是否存在于货架系统中
 *          3. 插入快件记录
 *          4. 更新货架位置的包裹关联信息
 *          所有操作在单个事务中执行，确保数据一致性
 */
QString PackageDao::createPackage(const Package &package)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    //auto locationCode=ShelfDao::getLocationCode(package.locationId(),db);
    if (!db.isOpen()) {
        qDebug() << "error open in createPackage";
        return QString();
    }
    try {
        // 验证location_id是否有效
        if (package.locationId() <= 0) {
            qCritical() << "无效的位置ID:" << package.locationId();
            throw QSqlError("Invalid location_id", "", QSqlError::UnknownError);
        }
        
        // 验证location_id是否存在于shelf_location表中
        QSqlQuery checkLocationQuery(db);
        checkLocationQuery.prepare("SELECT location_id FROM shelf_location WHERE location_id = ?");
        checkLocationQuery.addBindValue(package.locationId());
        if (!checkLocationQuery.exec()) {
            qCritical() << "检查位置ID失败:" << checkLocationQuery.lastError().text();
            throw checkLocationQuery.lastError();
        }
        if (!checkLocationQuery.next()) {
            qCritical() << "位置ID不存在:" << package.locationId();
            throw QSqlError("Location ID does not exist", "", QSqlError::UnknownError);
        }
        
        // 创建包裹记录
        QSqlQuery query(db);
        query.prepare(
            "INSERT INTO package "
            "(tracking_no, pickup_code, weight, category, status, receiver_id, staff_id, location_id, created_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);"
        );
        query.addBindValue(package.trackingNo());
        query.addBindValue(package.pickupCode());
        query.addBindValue(package.weight());
        query.addBindValue(package.type());
        query.addBindValue(static_cast<int>(package.status()));
        query.addBindValue(package.receiver());
        query.addBindValue(package.sender());
        query.addBindValue(package.locationId());
        query.addBindValue(package.createdAt());
        if (!query.exec()) throw query.lastError();
        
        // 获取新创建的包裹ID
        int packageId = query.lastInsertId().toInt();
        qDebug() << "成功创建包裹，ID:" << packageId << "，追踪号:" << package.trackingNo();
        
        // 更新shelf_location表中对应位置的package_id字段
        bool updateResult = ShelfDao::updateLocationPackageId(package.locationId(), packageId, db);
        if (!updateResult) {
            qCritical() << "更新位置包裹ID失败，位置ID:" << package.locationId() << "，包裹ID:" << packageId;
            throw QSqlError("Failed to update location package_id", "", QSqlError::UnknownError);
        }
        
        qDebug() << "成功更新位置包裹ID，位置ID:" << package.locationId() << "，包裹ID:" << packageId;
        
        DBConnector::commitTransaction(db);
        return package.trackingNo();
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "error in create package" << e.text();
        return QString();
    }
}

/**
 * @brief 更新快件状态的实现
 * @details 这是一个复杂的方法，根据状态变化处理货位分配：
 *          - 已取件：释放货位，使用虚拟位置
 *          - 异常件转待取件：重新分配货位
 *          - 待取件转异常件：释放货位，使用虚拟位置
 *          - 任何状态转异常件：释放货位，使用虚拟位置
 *          包含详细的调试日志用于问题诊断
 */
bool PackageDao::updateStatus(QString trackingNo, Package::Status newStatus)
{
    qDebug() << "=== PackageDao::updateStatus 开始 ===";
    qDebug() << "快件单号:" << trackingNo;
    qDebug() << "新状态:" << static_cast<int>(newStatus);
    
    QSqlDatabase db=DBConnector::beginTransaction();
    if(!db.isOpen()) {
        qCritical() << "数据库连接失败";
        return false;
    }
    
    try {
        // 获取当前包裹状态信息
        QSqlQuery currentStatusQuery(db);
        currentStatusQuery.prepare(
            "SELECT status, location_id FROM package WHERE tracking_no = ?"
        );
        currentStatusQuery.addBindValue(trackingNo);
        
        if (!currentStatusQuery.exec()) {
            qCritical() << "查询当前包裹状态失败:" << currentStatusQuery.lastError().text();
            throw currentStatusQuery.lastError();
        }
        
        if (!currentStatusQuery.next()) {
            qCritical() << "未找到包裹:" << trackingNo;
            throw QSqlError("Package not found", "", QSqlError::UnknownError);
        }
        
        Package::Status currentStatus = static_cast<Package::Status>(currentStatusQuery.value("status").toInt());
        int currentLocationId = currentStatusQuery.value("location_id").toInt();
        qDebug() << "当前状态:" << static_cast<int>(currentStatus) << ", 当前位置ID:" << currentLocationId;
        
        int newLocationId = currentLocationId; // 默认保持原位置
        
        // 根据状态变化处理货位分配逻辑
        // 如果状态是已取件，需要先释放货位
        if (newStatus == Package::Collected) {
            qDebug() << "状态为已取件，需要释放货位";
            
            // 如果当前有位置，释放货位
            if (currentLocationId > 0) {
                bool releaseResult = ShelfDao::releaseLocation(currentLocationId, db);
                qDebug() << "释放货位结果:" << releaseResult;
                
                if (!releaseResult) {
                    qCritical() << "释放货位失败，位置ID:" << currentLocationId;
                    throw QSqlError("Failed to release location", "", QSqlError::UnknownError);
                }
                
                qDebug() << "货位释放成功";
            }
            // 已取件的包裹使用虚拟位置
            newLocationId = ShelfDao::getOrCreateVirtualLocationId(db);
            if (newLocationId <= 0) {
                qCritical() << "获取虚拟位置失败";
                throw QSqlError("Failed to get virtual location", "", QSqlError::UnknownError);
            }
        }
        // 如果从异常件状态更新为待取件，需要分配货位
        else if (currentStatus == Package::Anomaly && newStatus == Package::ReadyForPick) {
            qDebug() << "从异常件更新为待取件，需要分配货位";
            
            // 分配新的货位
            auto locationIdOpt = ShelfDao::assignAvailableLocation(db);
            if (!locationIdOpt.has_value()) {
                qCritical() << "无法分配新的货位给包裹:" << trackingNo;
                throw QSqlError("No available location", "", QSqlError::UnknownError);
            }
            
            newLocationId = locationIdOpt.value();
            qDebug() << "重新分配的位置ID:" << newLocationId;
        }
        // 如果从待取件状态更新为异常件，释放货位
        else if (currentStatus == Package::ReadyForPick && newStatus == Package::Anomaly) {
            qDebug() << "从待取件更新为异常件，需要释放货位";
            
            if (currentLocationId > 0) {
                bool releaseResult = ShelfDao::releaseLocation(currentLocationId, db);
                qDebug() << "释放货位结果:" << releaseResult;
                
                if (!releaseResult) {
                    qCritical() << "释放货位失败，位置ID:" << currentLocationId;
                    throw QSqlError("Failed to release location", "", QSqlError::UnknownError);
                }
                
                qDebug() << "货位释放成功";
            }
            // 异常件使用虚拟位置
            newLocationId = ShelfDao::getOrCreateVirtualLocationId(db);
            if (newLocationId <= 0) {
                qCritical() << "获取虚拟位置失败";
                throw QSqlError("Failed to get virtual location", "", QSqlError::UnknownError);
            }
        }
        // 如果新状态是异常件，释放货位（通用处理，适用于所有状态）
        else if (newStatus == Package::Anomaly) {
            qDebug() << "更新为异常件，需要释放货位";
            
            if (currentLocationId > 0) {
                bool releaseResult = ShelfDao::releaseLocation(currentLocationId, db);
                qDebug() << "释放货位结果:" << releaseResult;
                
                if (!releaseResult) {
                    qCritical() << "释放货位失败，位置ID:" << currentLocationId;
                    throw QSqlError("Failed to release location", "", QSqlError::UnknownError);
                }
                
                qDebug() << "货位释放成功";
            }
            // 异常件使用虚拟位置
            newLocationId = ShelfDao::getOrCreateVirtualLocationId(db);
            if (newLocationId <= 0) {
                qCritical() << "获取虚拟位置失败";
                throw QSqlError("Failed to get virtual location", "", QSqlError::UnknownError);
            }
        }
        
        // 更新包裹状态和位置
        qDebug() << "开始更新包裹状态和位置";
        QSqlQuery query(db);
        query.prepare("UPDATE package SET status=?, location_id=? WHERE tracking_no=?;");
        query.addBindValue(static_cast<int>(newStatus));
        query.addBindValue(newLocationId);
        query.addBindValue(trackingNo);
        
        if(!query.exec()) {
            qCritical() << "更新包裹状态失败:" << query.lastError().text();
            throw query.lastError();
        }
        
        int affectedRows = query.numRowsAffected();
        qDebug() << "更新影响的行数:" << affectedRows;
        
        if (affectedRows == 0) {
            qWarning() << "没有找到要更新的包裹:" << trackingNo;
        }
        
        DBConnector::commitTransaction(db);
        qDebug() << "=== PackageDao::updateStatus 成功完成 ===";
        return true;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "=== PackageDao::updateStatus 失败 ===";
        qCritical() << "错误信息:" << e.text();
        qCritical() << "错误类型:" << e.type();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return false;
    }
}

bool PackageDao::deletePackage(const QString& trackingNo)
{
    qDebug() << "=== PackageDao::deletePackage 开始 ===";
    qDebug() << "要删除的快件单号:" << trackingNo;
    
    QSqlDatabase db = DBConnector::beginTransaction();
    if(!db.isOpen()) {
        qCritical() << "数据库连接失败";
        return false;
    }
    
    try {
        // 先查询包裹信息，获取位置ID和状态
        QSqlQuery packageQuery(db);
        packageQuery.prepare(
            "SELECT location_id, status FROM package WHERE tracking_no = ?"
        );
        packageQuery.addBindValue(trackingNo);
        
        if (!packageQuery.exec()) {
            qCritical() << "查询包裹信息失败:" << packageQuery.lastError().text();
            throw packageQuery.lastError();
        }
        
        if (!packageQuery.next()) {
            qCritical() << "未找到要删除的包裹:" << trackingNo;
            throw QSqlError("Package not found", "", QSqlError::UnknownError);
        }
        
        int locationId = packageQuery.value("location_id").toInt();
        Package::Status status = static_cast<Package::Status>(packageQuery.value("status").toInt());
        qDebug() << "包裹位置ID:" << locationId << ", 状态:" << static_cast<int>(status);
        
        // 如果包裹状态不是已取件，需要释放货位
        if (status != Package::Collected && locationId > 0) {
            qDebug() << "包裹未取件，需要释放货位";
            
            bool releaseResult = ShelfDao::releaseLocation(locationId, db);
            qDebug() << "释放货位结果:" << releaseResult;
            
            if (!releaseResult) {
                qCritical() << "释放货位失败，位置ID:" << locationId;
                throw QSqlError("Failed to release location", "", QSqlError::UnknownError);
            }
            
            qDebug() << "货位释放成功";
        } else {
            qDebug() << "包裹已取件或无位置，无需释放货位";
        }
        
        // 删除包裹记录
        qDebug() << "开始删除包裹记录";
        QSqlQuery deleteQuery(db);
        deleteQuery.prepare("DELETE FROM package WHERE tracking_no = ?");
        deleteQuery.addBindValue(trackingNo);
        
        if (!deleteQuery.exec()) {
            qCritical() << "删除包裹记录失败:" << deleteQuery.lastError().text();
            throw deleteQuery.lastError();
        }
        
        int affectedRows = deleteQuery.numRowsAffected();
        qDebug() << "删除影响的行数:" << affectedRows;
        
        if (affectedRows == 0) {
            qWarning() << "没有找到要删除的包裹记录:" << trackingNo;
        }
        
        DBConnector::commitTransaction(db);
        qDebug() << "=== PackageDao::deletePackage 成功完成 ===";
        return affectedRows > 0;
        
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "=== PackageDao::deletePackage 失败 ===";
        qCritical() << "错误信息:" << e.text();
        qCritical() << "错误类型:" << e.type();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return false;
    }
}

std::optional<Package> PackageDao::findByTrackingNo(const QString &trackingNo)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT package_id, tracking_no, pickup_code, weight, category, status, "
                      "receiver_id, staff_id, location_id, created_at "
                      "FROM package WHERE tracking_no = ?;");
        query.addBindValue(trackingNo);

        if (!query.exec()) throw query.lastError();

        if (query.next()) {
            Package package = buildPackageFromQuery(query,db);
            DBConnector::commitTransaction(db);
            return package;
        }

        DBConnector::commitTransaction(db);
        return std::nullopt;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "Error in findByTrackingNo:" << e.text();
        return std::nullopt;
    }
}

std::optional<Package> PackageDao::findByPickupCode(const QString& pickupCode)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT package_id, tracking_no, pickup_code, weight, category, status, "
                      "receiver_id, staff_id, location_id, created_at "
                      "FROM package WHERE pickup_code = ?;");
        query.addBindValue(pickupCode);

        if (!query.exec()) throw query.lastError();

        if (query.next()) {
            Package package = buildPackageFromQuery(query,db);
            DBConnector::commitTransaction(db);
            return package;
        }

        DBConnector::commitTransaction(db);
        return std::nullopt;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "Error in findByPickupCode:" << e.text();
        return std::nullopt;
    }
}

bool PackageDao::isPickupCodeExists(const QString& pickupCode)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return false;
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT COUNT(*) FROM package WHERE pickup_code = ?");
        query.addBindValue(pickupCode);

        if (!query.exec()) {
            throw query.lastError();
        }

        bool exists = false;
        if (query.next()) {
            exists = query.value(0).toInt() > 0;
        }

        DBConnector::commitTransaction(db);
        return exists;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "检查取件码是否存在失败:" << e.text();
        return false;
    }
}

QList<Package> PackageDao::findPendingPackage()
{
    QList<Package> packages;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.open()) return packages;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT package_id, tracking_no, pickup_code, weight, category, status, "
                      "receiver_id, staff_id, location_id, created_at "
                      "FROM package "
                      "WHERE status = 0 "
                      "ORDER BY created_at ASC;");

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            packages.append(buildPackageFromQuery(query,db));
        }

        DBConnector::commitTransaction(db);
        return packages;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "Error in findPendingPackage:" << e.text();
        return QList<Package>();
    }
}

QList<Package> PackageDao::findAllPackages()
{
    QList<Package> packages;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.open()) return packages;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT package_id, tracking_no, pickup_code, weight, category, status, "
                      "receiver_id, staff_id, location_id, created_at "
                      "FROM package "
                      "ORDER BY created_at DESC;");

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            packages.append(buildPackageFromQuery(query,db));
        }

        DBConnector::commitTransaction(db);
        return packages;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "Error in findAllPackages:" << e.text();
        return QList<Package>();
    }
}

QList<Package> PackageDao::findPackagesByReceiver(int receiverId)
{
    QList<Package> packages;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.open()) return packages;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT package_id, tracking_no, pickup_code, weight, category, status, "
                      "receiver_id, staff_id, location_id, created_at "
                      "FROM package "
                      "WHERE receiver_id = ? "
                      "ORDER BY created_at DESC;");
        query.addBindValue(receiverId);

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            packages.append(buildPackageFromQuery(query,db));
        }

        DBConnector::commitTransaction(db);
        return packages;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "Error in findPackagesByReceiver:" << e.text();
        return QList<Package>();
    }
}

/**
 * @brief 从查询结果构建快件对象的实现
 * @details 这是一个核心的辅助方法，负责：
 *          1. 从查询结果中提取快件数据
 *          2. 通过ShelfDao获取位置编码信息
 *          3. 构建完整的Package对象
 *          包含详细的调试日志用于问题诊断
 */
Package PackageDao::buildPackageFromQuery(const QSqlQuery &query, QSqlDatabase& db)
{
    int locationId = query.value("location_id").toInt();
    //qDebug() << "=== PackageDao::buildPackageFromQuery 调试信息 ===";
    //qDebug() << "从数据库获取的 location_id:" << locationId;
    
    // 通过ShelfDao获取位置编码，这可能涉及额外的数据库查询
    auto localcode = ShelfDao::getLocationCode(locationId,db);
    //qDebug() << "ShelfDao::getLocationCode 返回的位置码:" << localcode;
    
    // 构建Package对象，设置所有属性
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
    package.setLocationCode(localcode); // 设置位置编码，用于显示
    package.setCreatedAt(query.value("created_at").toDateTime());
    //package.setLocationCode(localcode);
    
    qDebug() << "设置到Package对象的位置码:" << package.locationCode();
    qDebug() << "包裹跟踪号:" << package.trackingNo();
    qDebug() << "========================================";
    
    return package;
}

QHash<Package::Status, int> PackageDao::getStatusStats() {
    QHash<Package::Status, int> stats;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return stats;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT status, COUNT(*) as count "
            "FROM package "
            "GROUP BY status"
        );

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            stats[static_cast<Package::Status>(query.value(0).toInt())] = 
                query.value(1).toInt();
        }

        DBConnector::commitTransaction(db);
        return stats;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取快件状态统计失败:" << e.text();
        return QHash<Package::Status, int>();
    }
}

QHash<QString, int> PackageDao::getTypeStats() {
    QHash<QString, int> stats;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return stats;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT category, COUNT(*) as count "
            "FROM package "
            "GROUP BY category"
        );

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            stats[query.value(0).toString()] = query.value(1).toInt();
        }

        DBConnector::commitTransaction(db);
        return stats;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取快件类型统计失败:" << e.text();
        return QHash<QString, int>();
    }
}

QList<Package> PackageDao::getAnomalyPackages() {
    QList<Package> packages;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return packages;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT package_id, tracking_no, pickup_code, weight, category, status, "
            "receiver_id, staff_id, location_id, created_at "
            "FROM package WHERE status = ?"
        );
        query.addBindValue(static_cast<int>(Package::Anomaly));

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            packages.append(buildPackageFromQuery(query,db));
        }

        DBConnector::commitTransaction(db);
        //setLocationCodeFromId()
        return packages;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取异常快件失败:" << e.text();
        return QList<Package>();
    }
}

QHash<QDate, QPair<int, int>> PackageDao::getDailyStats(
    const QDate& startDate, const QDate& endDate) {
    QHash<QDate, QPair<int, int>> stats;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return stats;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT "
            "date(created_at) as date, "
            "COUNT(*) as total, "
            "SUM(CASE WHEN status = ? THEN 1 ELSE 0 END) as collected "
            "FROM package "
            "WHERE date(created_at) BETWEEN ? AND ? "
            "GROUP BY date(created_at)"
        );
        query.addBindValue(static_cast<int>(Package::Collected));
        query.addBindValue(startDate.toString("yyyy-MM-dd"));
        query.addBindValue(endDate.toString("yyyy-MM-dd"));

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            QDate date = query.value(0).toDate();
            int total = query.value(1).toInt();
            int collected = query.value(2).toInt();
            stats[date] = qMakePair(total, collected);
        }

        DBConnector::commitTransaction(db);
        return stats;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取每日快件统计失败:" << e.text();
        return QHash<QDate, QPair<int, int>>();
    }
}

bool PackageDao::updateStatsCache(const QDate& date) {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return false;

    try {
        QSqlQuery query(db);
        query.prepare(
            "INSERT OR REPLACE INTO stats_cache (stat_date, total_in, total_out, anomaly_cnt) "
            "SELECT "
            "date(created_at), "
            "COUNT(*), "
            "SUM(CASE WHEN status = ? THEN 1 ELSE 0 END), "
            "SUM(CASE WHEN status = ? THEN 1 ELSE 0 END) "
            "FROM package "
            "WHERE date(created_at) = ? "
            "GROUP BY date(created_at)"
        );
        query.addBindValue(static_cast<int>(Package::Collected));
        query.addBindValue(static_cast<int>(Package::Anomaly));
        query.addBindValue(date.toString("yyyy-MM-dd"));

        if (!query.exec()) throw query.lastError();

        DBConnector::commitTransaction(db);
        return true;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "更新统计缓存失败:" << e.text();
        return false;
    }
}

/* void PackageDao::setLocationCodeFromId(Package& package, int locationId)
{
    // 调用ShelfDao的方法获取位置码
    QString locationCode = ShelfDao::getLocationCode(locationId);

    // 设置到Package对象中
    package.setLocationCode(locationCode);

    qDebug() << "为Package设置位置码:" << locationCode << "locationId:" << locationId;
}*/

/**
 * @brief 更新快件状态为异常并指定原因的实现
 * @details 这是一个便捷方法，执行以下步骤：
 *          1. 调用updateStatus将快件状态更新为异常
 *          2. 在updateStatus中会自动处理货位释放和虚拟位置分配
 *          3. 验证更新操作是否成功
 *          注意：异常记录的创建应该由服务层处理，此方法只负责状态更新
 */
bool PackageDao::updateStatusToAnomaly(const QString& trackingNo, const QString& reason) {
    qDebug() << "=== PackageDao::updateStatusToAnomaly 开始 ===";
    qDebug() << "快件单号:" << trackingNo << "异常原因:" << reason;
    
    // 首先更新包裹状态（这会自动释放货架并分配虚拟位置）
    bool updateResult = updateStatus(trackingNo, Package::Anomaly);
    if (!updateResult) {
        qCritical() << "更新包裹状态为异常失败:" << trackingNo;
        return false;
    }
    
    // 验证更新操作：重新查询包裹确认状态已更新
    auto packageOpt = findByTrackingNo(trackingNo);
    if (!packageOpt.has_value()) {
        qCritical() << "更新状态后未找到包裹:" << trackingNo;
        return false;
    }
    
    // 注意：这里不直接调用AnomalyDao，因为PackageDao应该只处理包裹相关操作
    // 异常记录的创建应该由服务层处理，遵循单一职责原则
    
    qDebug() << "=== PackageDao::updateStatusToAnomaly 成功完成 ===";
    return true;
}
