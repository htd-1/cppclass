/**
 * @file shelfdao.h
 * @brief 货架数据访问对象（DAO）头文件
 * @details 定义了货架和存储位置相关的数据库操作接口，包括货位分配、释放、状态查询等功能。
 *          该模块负责快件存储系统的空间管理，支持动态货位分配和统计分析。
 * @author
 * @version
 * @date
 */

#ifndef SHELFDAO_H
#define SHELFDAO_H
#include <QList>
#include <QString>
#include <optional>
#include<QSqlQuery>
#include<QHash>

/**
 * @class ShelfDao
 * @brief 货架数据访问对象
 * @details 提供货架和存储位置相关的数据库操作功能，包括：
 *          - 货位的分配和释放
 *          - 货架状态查询和管理
 *          - 虚拟位置处理（用于异常件等）
 *          - 货架使用率统计分析
 *          - 区域管理功能
 *          支持事务操作，确保货位操作的原子性
 */
class ShelfDao
{
public:
    /**
     * @brief 分配可用货位（返回位置ID，失败返回空）
     * @return std::optional<int> 成功返回位置ID，失败返回std::nullopt
     * @details 自动查找并分配第一个可用的货位，并标记为已占用。
     *          该方法会自动创建和管理数据库事务。
     */
    static std::optional<int> assignAvailableLocation();

    /**
     * @brief 分配可用货位（在现有事务中）
     * @param db 数据库连接引用
     * @return std::optional<int> 成功返回位置ID，失败返回std::nullopt
     * @details 在现有事务中分配货位，不会创建新的事务。
     *          适用于需要与其他数据库操作组合的场景。
     */
    static std::optional<int> assignAvailableLocation(QSqlDatabase& db);

    /**
     * @brief 分配可用货位并设置包裹ID（在现有事务中）
     * @param db 数据库连接引用
     * @param packageId 要关联的包裹ID
     * @return std::optional<int> 成功返回位置ID，失败返回std::nullopt
     * @details 分配货位的同时直接设置包裹ID，避免额外的更新操作
     */
    static std::optional<int> assignAvailableLocation(QSqlDatabase& db, int packageId);

    /**
     * @brief 释放货位（根据位置ID）
     * @param locationId 要释放的位置ID
     * @return bool 释放成功返回true，失败返回false
     * @details 将指定位置标记为未占用，并清除关联的包裹ID。
     *          该方法会自动创建和管理数据库事务。
     */
    static bool releaseLocation(int locationId);

    /**
     * @brief 释放货位（在现有事务中）
     * @param locationId 要释放的位置ID
     * @param db 数据库连接引用
     * @return bool 释放成功返回true，失败返回false
     * @details 在现有事务中释放货位，不会创建新的事务。
     *          提供详细的调试日志信息。
     */
    static bool releaseLocation(int locationId, QSqlDatabase& db);
    
    /**
     * @brief 更新货架位置的包裹ID
     * @param locationId 位置ID
     * @param packageId 包裹ID
     * @param db 数据库连接引用
     * @return bool 更新成功返回true，失败返回false
     * @details 在现有事务中更新位置的包裹关联信息
     */
    static bool updateLocationPackageId(int locationId, int packageId, QSqlDatabase& db);

    /**
     * @brief 查询货架状态（返回格式：货架ID -> [层号-位置号: 是否占用]）
     * @return QHash<int, QHash<QString, bool>> 货架状态映射
     * @details 返回所有货架的详细状态信息，用于货架管理界面显示。
     *          内层QHash的键格式为"层号-位置号"，值表示是否被占用。
     */
    static QHash<int, QHash<QString, bool>> getShelfStatus();

    /**
     * @brief 添加新货架（区域，最大层数）
     * @param zone 货架所在区域
     * @param maxLayer 最大层数
     * @return int 新货架的ID，失败返回-1
     * @details 创建新货架并自动生成对应的存储位置记录
     */
    static int addShelf(const QString &zone, int maxLayer);

    /**
     * @brief 获取所有货架区域信息（返回区域列表）
     * @return QList<QString> 区域名称列表
     * @details 获取系统中所有已定义的货架区域，用于区域管理
     */
    static QList<QString> getAllShelfZones();
    
    /**
     * @brief 获得货架具体位置编码
     * @param locationId 位置ID
     * @return QString 位置编码，格式通常为"区域-货架-层-位置"
     * @details 将数字位置ID转换为可读的位置编码
     */
    static QString getLocationCode(int locationId);
    
    /**
     * @brief 获得货架具体位置编码（在现有事务中）
     * @param locationId 位置ID
     * @param db 数据库连接引用
     * @return QString 位置编码
     * @details 在现有事务中获取位置编码，避免创建新连接
     */
    static QString getLocationCode(int locationId,QSqlDatabase &db);
    
    /**
     * @brief 获取或创建虚拟位置ID（用于异常件等无实际位置的包裹）
     * @return int 虚拟位置ID
     * @details 为不需要实际存储位置的包裹（如异常件）提供虚拟位置ID，
     *          如果虚拟位置不存在则自动创建。
     */
    static int getOrCreateVirtualLocationId();
    
    /**
     * @brief 获取或创建虚拟位置ID（在现有事务中）
     * @param db 数据库连接引用
     * @return int 虚拟位置ID
     * @details 在现有事务中获取或创建虚拟位置，确保事务一致性
     */
    static int getOrCreateVirtualLocationId(QSqlDatabase& db);

    // 统计相关方法
    /**
     * @brief 获取整体货架使用率
     * @return double 使用率（0-100）
     * @details 计算所有实际货位的使用率，不包括虚拟位置
     */
    static double getOverallUsageRate();

    /**
     * @brief 获取各区域使用率
     * @return QHash<QString, double> 区域->使用率的映射
     * @details 按区域统计货位使用率，用于区域性能分析
     */
    static QHash<QString, double> getZoneUsageRates();

    /**
     * @brief 获取实际可用位置总数（排除虚拟位置）
     * @return int 实际位置总数
     * @details 统计系统中所有实际存储位置的数量
     */
    static int getRealTotalPositions();

    /**
     * @brief 获取实际可用的空闲位置数（排除虚拟位置）
     * @return int 空闲位置数
     * @details 统计当前可用于分配的实际存储位置数量
     */
    static int getRealAvailablePositions();

private:
};

#endif // SHELFDAO_H
