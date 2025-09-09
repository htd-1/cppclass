/**
 * @file statsservice.h
 * @brief 统计服务头文件
 * @details 定义系统统计分析的核心业务逻辑服务类
 * @author
 * @date
 * @version
 * 
 * 设计理念：
 * - 数据驱动：基于真实业务数据提供准确的统计分析
 * - 多维分析：支持按状态、类型、时间、公司等多个维度统计
 * - 实时监控：提供实时的系统运行状况和业务指标
 * - 决策支持：为管理决策提供数据支撑和趋势分析
 * 
 * 核心功能：
 * - 快件统计：按状态、类型、公司维度的快件数据分析
 * - 用户统计：用户分布、角色分析、活跃度统计
 * - 货架统计：存储空间使用率、区域分布分析
 * - 时间统计：每日进出库、增长趋势分析
 * - 综合统计：系统健康状况、运营效率指标
 * 
 * 统计维度：
 * - 状态维度：待取件、已取件、异常件等状态分布
 * - 类型维度：文件、包裹、生鲜等类型分析
 * - 公司维度：圆通、顺丰、中通等快递公司对比
 * - 时间维度：日、周、月等时间序列分析
 * - 空间维度：货架区域、使用率分布
 * 
 * 应用场景：
 * - 管理仪表盘：实时显示关键业务指标
 * - 运营分析：识别业务瓶颈和优化机会
 * - 趋势预测：基于历史数据预测未来趋势
 * - 容量规划：存储空间和系统容量规划
 * - 绩效评估：各部门和人员绩效评估
 * 
 * 数据来源：
 * - PackageDao：快件相关统计数据
 * - UserDao：用户相关统计数据
 * - ShelfDao：货架相关统计数据
 * - 实时计算：基于当前系统状态的实时统计
 * 
 * 使用示例：
 * ```cpp
 * StatsService service;
 * 
 * // 获取快件状态统计
 * auto statusStats = service.getPackageStatusStats();
 * 
 * // 获取今日业务数据
 * int todayNew = service.getTodayNewPackages();
 * int todayCollected = service.getTodayCollectedPackages();
 * 
 * // 获取货架使用率
 * double usageRate = service.getShelfUsageRate();
 * 
 * // 获取系统健康状况
 * auto healthStats = service.getSystemHealthStats();
 * ```
 */

#ifndef STATSSERVICE_H
#define STATSSERVICE_H

#include <QString>
#include <QHash>
#include <QDateTime>
#include <QList>
#include <QPair>
#include <QJsonDocument>
#include "package.h"
#include "user.h"

/**
 * @brief 统计服务类
 * @details 提供系统各类数据的统计分析服务，是业务决策和运营监控的数据支撑
 * 
 * 主要职责：
 * 1. 快件业务数据的多维度统计分析
 * 2. 用户行为和分布的统计监控
 * 3. 存储资源使用情况的统计分析
 * 4. 系统运行状况的综合评估
 * 5. 业务趋势和增长的时间序列分析
 * 6. 多快递公司的对比分析统计
 * 
 * 设计特点：
 * - 无状态设计：每次调用都基于最新数据进行计算
 * - 高性能：优化的查询策略，减少不必要的数据加载
 * - 灵活筛选：支持多种筛选条件的组合统计
 * - 实时准确：基于当前数据库状态提供实时统计
 * - 结构化输出：统一的数据结构便于界面展示
 * 
 * 统计分类：
 * 1. 快件统计：状态分布、类型分析、公司对比
 * 2. 用户统计：总数、角色分布、活跃度分析
 * 3. 货架统计：使用率、区域分布、可用空间
 * 4. 时间统计：每日进出、增长趋势、周期分析
 * 5. 综合统计：系统健康、运营效率、关键指标
 */
class StatsService {
public:
    StatsService() = default;  ///< 默认构造函数
    ~StatsService() = default; ///< 默认析构函数

    // ==================== 快件统计 ====================
    
    /**
     * @brief 按状态统计快件数量
     * @return 快件状态->数量的映射关系
     * 
     * 统计内容：
     * - Package::ReadyForPick：待取件数量
     * - Package::Collected：已取件数量  
     * - Package::Anomaly：异常件数量
     * - 其他状态：系统定义的其他状态
     * 
     * 应用场景：
     * - 仪表盘状态分布图表
     * - 业务处理优先级判断
     * - 系统负载评估
     */
    QHash<Package::Status, int> getPackageStatusStats();

    /**
     * @brief 按类型统计快件数量
     * @return 快件类型->数量的映射关系
     * 
     * 统计内容：
     * - 文件：文档、合同等纸质物品
     * - 包裹：一般快递包裹
     * - 生鲜：需要特殊保存的商品
     * - 其他：用户自定义类型
     * 
     * 用途：
     * - 业务类型分析
     * - 存储空间规划
     * - 处理流程优化
     */
    QHash<QString, int> getPackageTypeStats();

    /**
     * @brief 获取异常快件列表
     * @return 所有异常状态的快件列表
     * 
     * 返回数据：
     * - 完整的异常快件信息
     * - 用于异常处理分析
     * - 支持进一步的筛选和处理
     */
    QList<Package> getAnomalyPackages();

    // ==================== 用户统计 ====================

    /**
     * @brief 获取系统用户总数
     * @return 注册用户总数量
     * 
     * 统计范围：
     * - 包含所有角色的用户
     * - 包含活跃和非活跃用户
     * - 用于系统规模评估
     */
    int getTotalUsers();

    /**
     * @brief 获取用户角色分布统计
     * @return 用户角色->数量的映射关系
     * 
     * 角色统计：
     * - User::Admin：系统管理员数量
     * - User::Manager：站点管理员数量
     * - User::Courier：快递员数量
     * - User::Customer：普通用户数量
     */
    QHash<User::Role, int> getRoleDistribution();

    /**
     * @brief 获取用户角色分布统计（中文版本）
     * @return 角色中文名称->数量的映射关系
     * 
     * 中文角色映射：
     * - "管理员"：系统管理员
     * - "站点管理"：站点管理员
     * - "快递员"：配送人员
     * - "普通用户"：最终用户
     * 
     * 用途：
     * - 界面友好的统计显示
     * - 报表和图表展示
     * - 用户理解的角色分析
     */
    QHash<QString, int> getUserRoleDistribution();

    /**
     * @brief 获取用户活跃度统计
     * @param days 统计天数，默认30天
     * @return 用户ID->活跃度分数的映射关系
     * 
     * 活跃度计算：
     * - 基于用户在指定天数内的活动
     * - 活跃度分数反映用户参与程度
     * - 用于用户行为分析和系统优化
     */
    QHash<int, int> getUserActivityStats(int days = 30);

    // ==================== 货架统计 ====================

    /**
     * @brief 获取货架整体使用率
     * @return 使用率百分比（0-100）
     * 
     * 计算方式：
     * - 已占用位置数 / 总可用位置数 * 100
     * - 反映存储空间的利用效率
     * - 用于容量规划和扩容决策
     */
    double getShelfUsageRate();

    /**
     * @brief 获取各区域货架分布统计
     * @return 区域名称->使用率的映射关系
     * 
     * 区域统计：
     * - 按货架区域分别统计使用率
     * - 识别使用不均衡的区域
     * - 支持空间优化和重新分配
     */
    QHash<QString, double> getZoneDistribution();

    /**
     * @brief 获取实际可用货架使用率
     * @return 实际使用率百分比（排除虚拟位置）
     * 
     * 实际计算：
     * - 排除系统虚拟位置
     * - 只统计真实的物理存储空间
     * - 提供更准确的空间利用评估
     */
    double getRealShelfUsageRate();

    /**
     * @brief 获取实际可用位置数量
     * @return 当前可用的存储位置数量
     * 
     * 用途：
     * - 实时库存容量监控
     * - 新快件入库可行性判断
     * - 存储空间预警机制
     */
    int getAvailablePositions();

    /**
     * @brief 获取今日新增快件数量
     * @return 今天新入库的快件数量
     * 
     * 统计范围：
     * - 当天创建的所有快件
     * - 用于日常业务量监控
     * - 支持业务增长趋势分析
     */
    int getTodayNewPackages();

    /**
     * @brief 获取今日取件数量
     * @return 今天已取走的快件数量
     * 
     * 统计范围：
     * - 当天状态更新为已取件的快件
     * - 反映服务效率和用户活跃度
     * - 用于日常运营指标监控
     */
    int getTodayCollectedPackages();

    // ==================== 快递公司维度统计 ====================

    /**
     * @brief 按快递公司筛选获取包裹状态统计
     * @param companyFilter 快递公司筛选条件
     * @return 状态->数量的映射关系
     * 
     * 支持的公司筛选：
     * - "全部"：所有快递公司
     * - "圆通"：圆通速递(YTO)
     * - "顺丰"：顺丰速运(SF)
     * - "中通"：中通快递(ZTO)
     * 
     * 用途：
     * - 快递公司业务对比
     * - 合作伙伴效果评估
     * - 业务分配优化
     */
    QHash<Package::Status, int> getPackageStatusStatsByCompany(const QString& companyFilter);

    /**
     * @brief 按快递公司筛选获取包裹类型统计
     * @param companyFilter 快递公司筛选条件
     * @return 类型->数量的映射关系
     * 
     * 分析内容：
     * - 各快递公司承运的快件类型分布
     * - 不同公司的业务特色分析
     * - 业务合作策略优化依据
     */
    QHash<QString, int> getPackageTypeStatsByCompany(const QString& companyFilter);

    /**
     * @brief 按快递公司筛选获取今日新增包裹数量
     * @param companyFilter 快递公司筛选条件
     * @return 今日该公司的新增快件数量
     * 
     * 用途：
     * - 各公司日常业务量对比
     * - 合作伙伴活跃度监控
     * - 业务增长趋势分析
     */
    int getTodayNewPackagesByCompany(const QString& companyFilter);

    /**
     * @brief 按快递公司筛选获取今日取件数量
     * @param companyFilter 快递公司筛选条件
     * @return 今日该公司快件的取件数量
     * 
     * 监控指标：
     * - 各公司快件的取件效率
     * - 用户对不同公司的偏好
     * - 服务质量对比分析
     */
    int getTodayCollectedPackagesByCompany(const QString& companyFilter);

    // ==================== 综合统计 ====================

    /**
     * @brief 获取每日快件进出统计
     * @param startDate 开始日期，默认为30天前
     * @param endDate 结束日期，默认为今天
     * @return 日期->(新增数量,取件数量)的映射关系
     * 
     * 时间序列分析：
     * - 每日新增快件数量趋势
     * - 每日取件数量趋势
     * - 库存积压和流转效率分析
     * - 业务周期性规律识别
     * 
     * 用途：
     * - 业务趋势图表展示
     * - 周期性规律分析
     * - 容量规划和资源调配
     */
    QHash<QDate, QPair<int, int>> getDailyPackageStats(
        const QDate& startDate = QDate::currentDate().addDays(-30),
        const QDate& endDate = QDate::currentDate()
    );

    /**
     * @brief 获取系统运行状况统计
     * @return 包含各项关键指标的JSON文档
     * 
     * 健康指标包含：
     * - package_status：快件状态分布
     * - user_stats：用户统计信息
     * - shelf_stats：货架使用情况
     * - zone_usage：区域使用分布
     * 
     * JSON结构：
     * ```json
     * {
     *   "package_status": {"待取件": 100, "已取件": 200},
     *   "user_stats": {"total_users": 50, "role_distribution": {...}},
     *   "shelf_stats": {"overall_usage_rate": 75.5, "zone_usage": {...}}
     * }
     * ```
     * 
     * 应用场景：
     * - 系统健康监控仪表盘
     * - API接口数据输出
     * - 第三方系统集成
     */
    QJsonDocument getSystemHealthStats();

private:
    /**
     * @brief 更新统计缓存
     * @param date 缓存更新的目标日期
     * @details 内部方法，用于维护统计数据的缓存机制，提高查询性能
     */
    void updateStatsCache(const QDate& date);

    /**
     * @brief 计算用户活跃度分数
     * @param userId 用户ID
     * @param days 统计天数
     * @return 活跃度分数
     * @details 内部算法，根据用户在指定时间内的行为计算活跃度评分
     */
    int calculateUserActivity(int userId, int days);
};

#endif // STATSSERVICE_H 
