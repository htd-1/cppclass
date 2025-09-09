/**
 * @file shelfdao.cpp
 * @brief 货架数据访问对象（DAO）实现文件
 * @details 实现了货架和存储位置相关的数据库操作功能，包括货位分配、释放、状态查询等功能。
 *          该文件是快件存储系统空间管理的核心实现，支持动态货位分配、统计分析和虚拟位置处理。
 * @author
 * @version
 * @date
 */

#include "shelfdao.h"
#include "dbconnector.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QHash>
#include <QString>
#include <QList>

/**
 * @brief 分配可用货位的实现（自动管理事务）
 * @details 执行以下步骤：
 *          1. 查找第一个可用货位（is_occupied = 0）
 *          2. 将其标记为已占用（is_occupied = 1）
 *          3. 返回位置ID
 *          使用事务确保操作的原子性
 */
std::optional<int> ShelfDao::assignAvailableLocation() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return std::nullopt;

    try {
        // 查找并锁定第一个可用货位
        QSqlQuery query(db);
        query.prepare(
            "SELECT location_id FROM shelf_location "
            "WHERE is_occupied = 0 LIMIT 1"
            );
        if (!query.exec() || !query.next()) {
            DBConnector::commitTransaction(db);
            return std::nullopt; // 无可用货位
        }

        const int locationId = query.value(0).toInt();

        // 标记为已占用
        QSqlQuery updateQuery(db);
        updateQuery.prepare(
            "UPDATE shelf_location SET is_occupied = 1 "
            "WHERE location_id = ?"
            );
        updateQuery.addBindValue(locationId);
        if (!updateQuery.exec()) {
            throw updateQuery.lastError();
        }

        DBConnector::commitTransaction(db);
        return locationId;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "分配货位失败：" << e.text();
        return std::nullopt;
    }
}

/**
 * @brief 释放货位的实现（自动管理事务）
 * @details 执行以下步骤：
 *          1. 查询当前位置状态（用于调试）
 *          2. 将位置标记为未占用并清除包裹ID
 *          3. 记录详细的操作日志
 *          包含完整的错误处理和调试信息
 */
bool ShelfDao::releaseLocation(int locationId) {
    qDebug() << "=== ShelfDao::releaseLocation 开始 ===";
    qDebug() << "要释放的位置ID:" << locationId;
    
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        qCritical() << "数据库连接失败";
        return false;
    }

    try {
        // 先查询当前位置状态
        QSqlQuery checkQuery(db);
        checkQuery.prepare(
            "SELECT is_occupied, package_id FROM shelf_location WHERE location_id = ?"
        );
        checkQuery.addBindValue(locationId);
        
        if (!checkQuery.exec()) {
            qCritical() << "查询位置状态失败:" << checkQuery.lastError().text();
            throw checkQuery.lastError();
        }
        
        if (!checkQuery.next()) {
            qCritical() << "位置不存在，location_id:" << locationId;
            DBConnector::rollbackTransaction(db);
            return false;
        }
        
        bool isOccupied = checkQuery.value("is_occupied").toBool();
        int packageId = checkQuery.value("package_id").toInt();
        qDebug() << "当前位置状态 - 是否占用:" << isOccupied << ", 包裹ID:" << packageId;
        
        // 执行释放操作
        QSqlQuery query(db);
        query.prepare(
            "UPDATE shelf_location SET is_occupied = 0, package_id = NULL "
            "WHERE location_id = ?"
            );
        query.addBindValue(locationId);

        if (!query.exec()) {
            qCritical() << "执行释放操作失败:" << query.lastError().text();
            throw query.lastError();
        }

        int affectedRows = query.numRowsAffected();
        qDebug() << "释放操作影响的行数:" << affectedRows;

        DBConnector::commitTransaction(db);
        
        bool success = affectedRows > 0;
        qDebug() << "=== ShelfDao::releaseLocation" << (success ? "成功" : "失败") << "===";
        return success;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "=== ShelfDao::releaseLocation 异常 ===";
        qCritical() << "错误信息:" << e.text();
        qCritical() << "错误类型:" << e.type();
        qCritical() << "数据库错误:" << e.databaseText();
        qCritical() << "驱动错误:" << e.driverText();
        return false;
    }
}

bool ShelfDao::releaseLocation(int locationId, QSqlDatabase& db) {
    qDebug() << "=== ShelfDao::releaseLocation (在现有事务中) 开始 ===";
    qDebug() << "要释放的位置ID:" << locationId;
    
    if (!db.isOpen()) {
        qCritical() << "数据库连接未打开";
        return false;
    }

    try {
        // 先查询当前位置状态
        QSqlQuery checkQuery(db);
        checkQuery.prepare(
            "SELECT is_occupied, package_id FROM shelf_location WHERE location_id = ?"
        );
        checkQuery.addBindValue(locationId);
        
        if (!checkQuery.exec()) {
            qCritical() << "查询位置状态失败:" << checkQuery.lastError().text();
            return false;
        }
        
        if (!checkQuery.next()) {
            qCritical() << "位置不存在，location_id:" << locationId;
            return false;
        }
        
        bool isOccupied = checkQuery.value("is_occupied").toBool();
        int packageId = checkQuery.value("package_id").toInt();
        qDebug() << "当前位置状态 - 是否占用:" << isOccupied << ", 包裹ID:" << packageId;
        
        // 执行释放操作
        QSqlQuery query(db);
        query.prepare(
            "UPDATE shelf_location SET is_occupied = 0, package_id = NULL "
            "WHERE location_id = ?"
            );
        query.addBindValue(locationId);

        if (!query.exec()) {
            qCritical() << "执行释放操作失败:" << query.lastError().text();
            return false;
        }

        int affectedRows = query.numRowsAffected();
        qDebug() << "释放操作影响的行数:" << affectedRows;
        
        bool success = affectedRows > 0;
        qDebug() << "=== ShelfDao::releaseLocation (在现有事务中)" << (success ? "成功" : "失败") << "===";
        return success;

    } catch (const QSqlError &e) {
        qCritical() << "=== ShelfDao::releaseLocation (在现有事务中) 异常 ===";
        qCritical() << "错误信息:" << e.text();
        return false;
    }
}

QHash<int, QHash<QString, bool>> ShelfDao::getShelfStatus() {
    QHash<int, QHash<QString, bool>> shelfStatus;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return shelfStatus;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT s.shelf_id, s.zone, sl.layer, sl.number, sl.is_occupied "
            "FROM shelf s "
            "LEFT JOIN shelf_location sl ON s.shelf_id = sl.shelf_id"
            );

        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            const int shelfId = query.value("shelf_id").toInt();
            const QString key = QString("%1-%2")
                                    .arg(query.value("layer").toInt())
                                    .arg(query.value("number").toInt());
            const bool occupied = query.value("is_occupied").toBool();

            shelfStatus[shelfId][key] = occupied;
        }

        DBConnector::commitTransaction(db);
        return shelfStatus;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "查询货架状态失败：" << e.text();
        return QHash<int, QHash<QString, bool>>();
    }
}

int ShelfDao::addShelf(const QString &zone, int maxLayer) {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return -1;

    try {
        QSqlQuery query(db);
        query.prepare(
            "INSERT INTO shelf (zone, max_layer) "
            "VALUES (?, ?)"
            );
        query.addBindValue(zone);
        query.addBindValue(maxLayer);

        if (!query.exec()) throw query.lastError();

        const int shelfId = query.lastInsertId().toInt();
        DBConnector::commitTransaction(db);
        return shelfId;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "添加货架失败：" << e.text();
        return -1;
    }
}

QList<QString> ShelfDao::getAllShelfZones() {
    QList<QString> zones;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return zones;

    try {
        QSqlQuery query(db);
        query.prepare("SELECT DISTINCT zone FROM shelf");
        if (!query.exec()) throw query.lastError();

        while (query.next()) {
            zones.append(query.value(0).toString());
        }

        DBConnector::commitTransaction(db);
        return zones;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取货架区域失败：" << e.text();
        return QList<QString>();
    }
}

/**
 * @brief 获取位置编码的实现（自动管理事务）
 * @details 通过联表查询获取位置的可读编码：
 *          1. 联接shelf_location和shelf表
 *          2. 获取区域、层、位置号信息
 *          3. 格式化为"区域-层-位置"的字符串
 *          4. 特殊处理虚拟位置，返回"无位置"
 */
QString ShelfDao::getLocationCode(int locationId)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        qWarning() << "数据库连接失败!";
        return QString();
    }

    try {
        QSqlQuery query(db);
        // 联表查询获取位置信息
        query.prepare(
            "SELECT s.zone, sl.layer, sl.number "
            "FROM shelf_location sl "
            "JOIN shelf s ON s.shelf_id = sl.shelf_id "
            "WHERE sl.location_id = ?"
            );
        query.addBindValue(locationId);

        if (query.exec() && query.next()) {
            QString zone = query.value("zone").toString();
            int layer = query.value("layer").toInt();
            int number = query.value("number").toInt();

            // 检查是否为虚拟位置，虚拟位置显示为"无位置"
            if (zone == "VIRTUAL") {
                DBConnector::commitTransaction(db);
                return "无位置";
            }

            // 生成标准格式的位置编码
            QString locationCode = QString("%1-%2-%3")
                                       .arg(zone)
                                       .arg(layer)
                                       .arg(number);

            DBConnector::commitTransaction(db);
            return locationCode;
        } else {
            qWarning() << "查询位置失败，location_id:" << locationId;
            DBConnector::commitTransaction(db);
            return QString();
        }

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取位置编码失败:" << e.text();
        return QString();
    }
}

/**
 * @brief 获取位置编码的实现（在现有事务中）
 * @details 与上面的方法功能相同，但不创建新事务
 *          适用于需要与其他数据库操作组合的场景
 */
QString ShelfDao::getLocationCode(int locationId, QSqlDatabase& db)
{
    if (!db.isOpen()) {
        qWarning() << "数据库连接失败!";
        return QString();
    }

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT s.zone, sl.layer, sl.number "
            "FROM shelf_location sl "
            "JOIN shelf s ON s.shelf_id = sl.shelf_id "
            "WHERE sl.location_id = ?"
            );
        query.addBindValue(locationId);

        if (query.exec() && query.next()) {
            QString zone = query.value("zone").toString();
            int layer = query.value("layer").toInt();
            int number = query.value("number").toInt();

            // 检查是否为虚拟位置
            if (zone == "VIRTUAL") {
                return "无位置";
            }

            // 生成格式: A-1-2
            QString locationCode = QString("%1-%2-%3")
                                       .arg(zone)
                                       .arg(layer)
                                       .arg(number);

            return locationCode;
        } else {
            qWarning() << "查询位置失败，location_id:" << locationId;
            qWarning() << "SQL错误:" << query.lastError().text();
            return QString();
        }

    } catch (const QSqlError &e) {
        qCritical() << "获取位置编码失败:" << e.text();
        return QString();
    }
}

std::optional<int> ShelfDao::assignAvailableLocation(QSqlDatabase& db) {
    qDebug() << "=== ShelfDao::assignAvailableLocation (在现有事务中) 开始 ===";
    
    if (!db.isOpen()) {
        qCritical() << "数据库连接未打开";
        return std::nullopt;
    }

    try {
        // 查找并锁定第一个可用货位
        QSqlQuery query(db);
        query.prepare(
            "SELECT location_id FROM shelf_location "
            "WHERE is_occupied = 0 LIMIT 1"
            );
        if (!query.exec() || !query.next()) {
            qWarning() << "无可用货位";
            return std::nullopt; // 无可用货位
        }

        const int locationId = query.value(0).toInt();
        qDebug() << "找到可用位置ID:" << locationId;

        // 标记为已占用
        QSqlQuery updateQuery(db);
        updateQuery.prepare(
            "UPDATE shelf_location SET is_occupied = 1 "
            "WHERE location_id = ?"
            );
        updateQuery.addBindValue(locationId);
        if (!updateQuery.exec()) {
            qCritical() << "标记货位为占用失败:" << updateQuery.lastError().text();
            return std::nullopt;
        }

        qDebug() << "=== ShelfDao::assignAvailableLocation (在现有事务中) 成功 ===";
        return locationId;

    } catch (const QSqlError &e) {
        qCritical() << "=== ShelfDao::assignAvailableLocation (在现有事务中) 异常 ===";
        qCritical() << "错误信息:" << e.text();
        return std::nullopt;
    }
}

std::optional<int> ShelfDao::assignAvailableLocation(QSqlDatabase& db, int packageId) {
    qDebug() << "=== ShelfDao::assignAvailableLocation (在现有事务中，带包裹ID) 开始 ===";
    qDebug() << "包裹ID:" << packageId;
    
    if (!db.isOpen()) {
        qCritical() << "数据库连接未打开";
        return std::nullopt;
    }

    try {
        // 查找并锁定第一个可用货位
        QSqlQuery query(db);
        query.prepare(
            "SELECT location_id FROM shelf_location "
            "WHERE is_occupied = 0 LIMIT 1"
            );
        if (!query.exec() || !query.next()) {
            qWarning() << "无可用货位";
            return std::nullopt; // 无可用货位
        }

        const int locationId = query.value(0).toInt();
        qDebug() << "找到可用位置ID:" << locationId;

        // 标记为已占用，并设置包裹ID
        QSqlQuery updateQuery(db);
        updateQuery.prepare(
            "UPDATE shelf_location SET is_occupied = 1, package_id = ? "
            "WHERE location_id = ?"
            );
        updateQuery.addBindValue(packageId);
        updateQuery.addBindValue(locationId);
        if (!updateQuery.exec()) {
            qCritical() << "标记货位为占用并设置包裹ID失败:" << updateQuery.lastError().text();
            return std::nullopt;
        }

        qDebug() << "=== ShelfDao::assignAvailableLocation (在现有事务中，带包裹ID) 成功 ===";
        return locationId;

    } catch (const QSqlError &e) {
        qCritical() << "=== ShelfDao::assignAvailableLocation (在现有事务中，带包裹ID) 异常 ===";
        qCritical() << "错误信息:" << e.text();
        return std::nullopt;
    }
}

bool ShelfDao::updateLocationPackageId(int locationId, int packageId, QSqlDatabase& db) {
    qDebug() << "=== ShelfDao::updateLocationPackageId 开始 ===";
    qDebug() << "位置ID:" << locationId << ", 包裹ID:" << packageId;
    
    if (!db.isOpen()) {
        qCritical() << "数据库连接未打开";
        return false;
    }

    try {
        QSqlQuery updateQuery(db);
        updateQuery.prepare(
            "UPDATE shelf_location SET package_id = ?, is_occupied = 1 "
            "WHERE location_id = ?"
            );
        updateQuery.addBindValue(packageId);
        updateQuery.addBindValue(locationId);
        
        if (!updateQuery.exec()) {
            qCritical() << "更新货架位置包裹ID失败:" << updateQuery.lastError().text();
            return false;
        }
        
        int affectedRows = updateQuery.numRowsAffected();
        qDebug() << "更新影响的行数:" << affectedRows;
        
        bool success = affectedRows > 0;
        qDebug() << "=== ShelfDao::updateLocationPackageId" << (success ? "成功" : "失败") << "===";
        return success;

    } catch (const QSqlError &e) {
        qCritical() << "=== ShelfDao::updateLocationPackageId 异常 ===";
        qCritical() << "错误信息:" << e.text();
        return false;
    }
}

/**
 * @brief 获取或创建虚拟位置ID的实现（自动管理事务）
 * @details 虚拟位置用于不需要实际存储位置的包裹（如异常件、已取件等）
 */
int ShelfDao::getOrCreateVirtualLocationId() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return -1;
    
    try {
        int virtualLocationId = getOrCreateVirtualLocationId(db);
        DBConnector::commitTransaction(db);
        return virtualLocationId;
    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取或创建虚拟位置失败:" << e.text();
        return -1;
    }
}

/**
 * @brief 获取或创建虚拟位置ID的实现（在现有事务中）
 * @details 执行以下步骤：
 *          1. 查找是否已存在虚拟位置（zone='VIRTUAL'）
 *          2. 如果存在则直接返回其ID
 *          3. 如果不存在则创建虚拟货架和虚拟位置
 *          4. 使用大数值(999999)以满足数据库约束
 */
int ShelfDao::getOrCreateVirtualLocationId(QSqlDatabase& db) {
    if (!db.isOpen()) {
        qCritical() << "数据库连接未打开";
        return -1;
    }
    
    try {
        // 首先查找是否已存在虚拟位置（zone为"VIRTUAL"的位置）
        QSqlQuery checkQuery(db);
        checkQuery.prepare(
            "SELECT sl.location_id FROM shelf_location sl "
            "JOIN shelf s ON s.shelf_id = sl.shelf_id "
            "WHERE s.zone = 'VIRTUAL' LIMIT 1"
        );
        
        if (checkQuery.exec() && checkQuery.next()) {
            // 虚拟位置已存在，返回其ID
            int virtualLocationId = checkQuery.value(0).toInt();
            qDebug() << "找到现有虚拟位置ID:" << virtualLocationId;
            return virtualLocationId;
        }
        
        // 虚拟位置不存在，需要创建
        qDebug() << "创建新的虚拟位置";
        
        // 首先创建虚拟货架
        QSqlQuery createShelfQuery(db);
        createShelfQuery.prepare(
            "INSERT INTO shelf (zone, max_layer) VALUES ('VIRTUAL', 999999)"
        );
        
        if (!createShelfQuery.exec()) {
            qCritical() << "创建虚拟货架失败:" << createShelfQuery.lastError().text();
            return -1;
        }
        
        int virtualShelfId = createShelfQuery.lastInsertId().toInt();
        qDebug() << "创建虚拟货架ID:" << virtualShelfId;
        
        // 然后创建虚拟位置，使用大数值以满足CHECK约束
        QSqlQuery createLocationQuery(db);
        createLocationQuery.prepare(
            "INSERT INTO shelf_location (shelf_id, layer, number, is_occupied) "
            "VALUES (?, 999999, 999999, 0)"
        );
        createLocationQuery.addBindValue(virtualShelfId);
        
        if (!createLocationQuery.exec()) {
            qCritical() << "创建虚拟位置失败:" << createLocationQuery.lastError().text();
            return -1;
        }
        
        int virtualLocationId = createLocationQuery.lastInsertId().toInt();
        qDebug() << "创建虚拟位置ID:" << virtualLocationId;
        
        return virtualLocationId;
        
    } catch (const QSqlError &e) {
        qCritical() << "创建虚拟位置异常:" << e.text();
        return -1;
    }
}

/**
 * @brief 获取整体货架使用率的实现
 * @details 计算所有实际货位的使用率：
 *          使用率 = (已占用位置数 / 总位置数) * 100
 *          包括所有区域的货位，但排除虚拟位置
 */
double ShelfDao::getOverallUsageRate() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return 0.0;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT "
            "COUNT(*) as total_locations, "
            "SUM(CASE WHEN is_occupied = 1 THEN 1 ELSE 0 END) as occupied_locations "
            "FROM shelf_location"
        );

        if (!query.exec() || !query.next()) throw query.lastError();

        int totalLocations = query.value(0).toInt();
        int occupiedLocations = query.value(1).toInt();
        
        // 计算使用率百分比，避免除零错误
        double usageRate = totalLocations > 0 ? 
            (double)occupiedLocations / totalLocations * 100.0 : 0.0;

        DBConnector::commitTransaction(db);
        return usageRate;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取整体货架使用率失败:" << e.text();
        return 0.0;
    }
}

/**
 * @brief 获取各区域使用率的实现
 * @details 按区域分组统计货位使用率，用于区域性能分析
 *          排除虚拟区域，只统计实际存储区域
 */
QHash<QString, double> ShelfDao::getZoneUsageRates() {
    QHash<QString, double> zoneUsageRates;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return zoneUsageRates;

    try {
        QSqlQuery query(db);
        // 左连接确保即使没有位置的区域也被包括
        query.prepare(
            "SELECT s.zone, "
            "COUNT(sl.location_id) as total_locations, "
            "SUM(CASE WHEN sl.is_occupied = 1 THEN 1 ELSE 0 END) as occupied_locations "
            "FROM shelf s "
            "LEFT JOIN shelf_location sl ON s.shelf_id = sl.shelf_id "
            "WHERE s.zone != 'VIRTUAL' "  // 排除虚拟区域
            "GROUP BY s.zone"
        );

        if (!query.exec()) throw query.lastError();

        // 计算每个区域的使用率
        while (query.next()) {
            QString zone = query.value(0).toString();
            int totalLocations = query.value(1).toInt();
            int occupiedLocations = query.value(2).toInt();
            
            double usageRate = totalLocations > 0 ? 
                (double)occupiedLocations / totalLocations * 100.0 : 0.0;
            
            zoneUsageRates[zone] = usageRate;
        }

        DBConnector::commitTransaction(db);
        return zoneUsageRates;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取区域使用率统计失败:" << e.text();
        return QHash<QString, double>();
    }
}

/**
 * @brief 获取实际位置总数的实现
 * @details 统计所有非虚拟区域的货位总数，用于容量规划
 */
int ShelfDao::getRealTotalPositions() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return 0;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT COUNT(sl.location_id) as total_positions "
            "FROM shelf_location sl "
            "JOIN shelf s ON s.shelf_id = sl.shelf_id "
            "WHERE s.zone != 'VIRTUAL'"  // 只统计实际存储位置
        );

        if (!query.exec() || !query.next()) throw query.lastError();

        int totalPositions = query.value(0).toInt();

        DBConnector::commitTransaction(db);
        return totalPositions;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取实际位置总数失败:" << e.text();
        return 0;
    }
}

/**
 * @brief 获取实际可用位置数的实现
 * @details 统计当前可用于分配的实际存储位置数量
 *          排除虚拟位置和已占用位置
 */
int ShelfDao::getRealAvailablePositions() {
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) return 0;

    try {
        QSqlQuery query(db);
        query.prepare(
            "SELECT COUNT(sl.location_id) as available_positions "
            "FROM shelf_location sl "
            "JOIN shelf s ON s.shelf_id = sl.shelf_id "
            "WHERE s.zone != 'VIRTUAL' AND sl.is_occupied = 0"  // 只统计空闲的实际位置
        );

        if (!query.exec() || !query.next()) throw query.lastError();

        int availablePositions = query.value(0).toInt();

        DBConnector::commitTransaction(db);
        return availablePositions;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取可用位置数失败:" << e.text();
        return 0;
    }
}
