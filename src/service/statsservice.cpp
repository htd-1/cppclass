/**
 * @file statsservice.cpp
 * @brief 统计服务实现文件
 * @details 实现系统统计分析的核心业务逻辑
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 高性能：直接委托给DAO层的优化查询，减少数据传输
 * - 实时准确：基于当前数据库状态提供实时统计结果
 * - 多维分析：支持按状态、类型、公司、时间等多维度统计
 * - 智能缓存：某些统计结果支持缓存机制，提高查询效率
 * - 本地化支持：提供中文友好的统计结果展示
 * 
 * 核心实现：
 * - 快件统计：状态分布、类型分析、异常监控
 * - 用户统计：数量统计、角色分布、活跃度分析
 * - 货架统计：使用率计算、区域分布、容量监控
 * - 时间统计：每日趋势、增长分析、周期规律
 * - 综合统计：系统健康、JSON格式输出、API友好
 * 
 * 性能优化：
 * - DAO层聚合：在数据库层面进行统计计算
 * - 条件优化：针对不同筛选条件的查询优化
 * - 结果缓存：部分统计结果的临时缓存
 * - 批量处理：减少数据库连接和查询次数
 * 
 * 数据一致性：
 * - 实时计算：确保统计结果反映最新数据状态
 * - 事务隔离：避免统计过程中的数据不一致
 * - 异常处理：统计失败时的默认值和错误处理
 */

#include "statsservice.h"
#include "../lib/packagedao.h"
#include "../lib/userdao.h"
#include "../lib/shelfdao.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

/**
 * @brief 按状态统计快件数量
 * @return 快件状态到数量的映射关系
 * 
 * 实现说明：
 * - 直接委托给PackageDao::getStatusStats()
 * - 在数据库层面进行聚合统计，性能优异
 * - 返回所有状态的完整分布情况
 */
QHash<Package::Status, int> StatsService::getPackageStatusStats() {
    return PackageDao::getStatusStats();
}

/**
 * @brief 按类型统计快件数量
 * @return 快件类型到数量的映射关系
 * 
 * 实现说明：
 * - 通过PackageDao获取快件类型统计
 * - 包含文件、包裹、生鲜等所有类型
 * - 用于业务类型分析和存储规划
 */
QHash<QString, int> StatsService::getPackageTypeStats() {
    return PackageDao::getTypeStats();
}

/**
 * @brief 获取异常快件列表
 * @return 所有异常状态的快件列表
 * 
 * 实现说明：
 * - 委托给PackageDao查询所有异常快件
 * - 返回完整的异常快件信息
 * - 用于异常处理分析和监控
 */
QList<Package> StatsService::getAnomalyPackages() {
    return PackageDao::getAnomalyPackages();
}

/**
 * @brief 获取系统用户总数
 * @return 注册用户总数量
 * 
 * 实现说明：
 * - 通过UserDao获取用户总数统计
 * - 包含所有角色和状态的用户
 * - 用于系统规模评估和容量规划
 */
int StatsService::getTotalUsers() {
    return UserDao::getTotalUserCount();
}

/**
 * @brief 获取用户角色分布统计
 * @return 用户角色到数量的映射关系
 * 
 * 实现说明：
 * - 委托给UserDao按角色统计用户数量
 * - 返回Admin、Manager、Courier、Customer的分布
 * - 用于权限管理和组织结构分析
 */
QHash<User::Role, int> StatsService::getRoleDistribution() {
    return UserDao::getRoleDistribution();
}

/**
 * @brief 获取用户角色分布统计（中文版本）
 * @return 角色中文名称到数量的映射关系
 * 
 * 实现流程：
 * 1. 获取基础的角色统计数据
 * 2. 将角色枚举转换为中文名称
 * 3. 构建用户友好的统计结果
 * 
 * 角色中文映射：
 * - Admin -> "管理员"：系统最高权限用户
 * - Manager -> "站点管理"：站点运营管理用户
 * - Courier -> "快递员"：配送服务人员
 * - Customer -> "普通用户"：系统最终用户
 */
QHash<QString, int> StatsService::getUserRoleDistribution() {
    QHash<QString, int> stats;
    auto roleStats = UserDao::getRoleDistribution();
    
    for (auto it = roleStats.constBegin(); it != roleStats.constEnd(); ++it) {
        QString roleName;
        switch (it.key()) {
            case User::Admin:
                roleName = "管理员";
                break;
            case User::Manager:
                roleName = "站点管理";
                break;
            case User::Courier:
                roleName = "快递员";
                break;
            case User::Customer:
                roleName = "普通用户";
                break;
            default:
                roleName = "未知";
                break;
        }
        stats[roleName] = it.value();
    }
    return stats;
}

/**
 * @brief 获取用户活跃度统计
 * @param days 统计天数，默认30天
 * @return 用户ID到活跃度分数的映射关系
 * 
 * 实现说明：
 * - 委托给UserDao进行活跃度计算
 * - 基于用户在指定时间内的操作活动
 * - 活跃度分数反映用户的参与程度
 */
QHash<int, int> StatsService::getUserActivityStats(int days) {
    return UserDao::getUserActivityStats(days);
}

/**
 * @brief 获取货架整体使用率
 * @return 使用率百分比（0-100）
 * 
 * 实现说明：
 * - 通过ShelfDao计算整体使用率
 * - 已占用位置数 / 总可用位置数 * 100
 * - 用于存储空间的整体评估
 */
double StatsService::getShelfUsageRate() {
    return ShelfDao::getOverallUsageRate();
}

/**
 * @brief 获取各区域货架分布统计
 * @return 区域名称到使用率的映射关系
 * 
 * 实现说明：
 * - 委托给ShelfDao按区域统计使用率
 * - 返回各个存储区域的详细使用情况
 * - 用于识别使用不均衡的区域
 */
QHash<QString, double> StatsService::getZoneDistribution() {
    return ShelfDao::getZoneUsageRates();
}

/**
 * @brief 获取实际可用货架使用率
 * @return 实际使用率百分比（排除虚拟位置）
 * 
 * 实现流程：
 * 1. 获取各区域的使用率统计
 * 2. 排除系统虚拟位置的影响
 * 3. 计算所有真实区域的平均使用率
 * 4. 返回更准确的空间利用评估
 * 
 * 计算逻辑：
 * - 使用区域统计方法，自动排除虚拟位置
 * - 计算所有真实区域的平均使用率
 * - 提供更精确的空间利用指标
 */
double StatsService::getRealShelfUsageRate() {
    // 使用区域统计方法，它已经排除了虚拟位置
    auto zoneStats = ShelfDao::getZoneUsageRates();
    if (zoneStats.isEmpty()) return 0.0;
    
    // 计算所有真实区域的平均使用率
    double totalUsage = 0.0;
    int zoneCount = 0;
    for (auto it = zoneStats.constBegin(); it != zoneStats.constEnd(); ++it) {
        totalUsage += it.value();
        zoneCount++;
    }
    
    return zoneCount > 0 ? totalUsage / zoneCount : 0.0;
}

/**
 * @brief 获取实际可用位置数量
 * @return 当前可用的存储位置数量
 * 
 * 实现说明：
 * - 通过ShelfDao获取真实的可用位置统计
 * - 排除虚拟位置，只统计物理存储空间
 * - 用于实时库存容量监控和预警
 */
int StatsService::getAvailablePositions() {
    return ShelfDao::getRealAvailablePositions();
}

/**
 * @brief 获取今日新增快件数量
 * @return 今天新入库的快件数量
 * 
 * 实现流程：
 * 1. 获取今天的日期
 * 2. 查询今日的快件进出统计
 * 3. 提取新增快件数量（第一个值）
 * 4. 返回今日业务增长指标
 * 
 * 应用场景：
 * - 日常业务量监控
 * - 业务增长趋势分析
 * - 工作负载评估
 */
int StatsService::getTodayNewPackages() {
    QDate today = QDate::currentDate();
    auto dailyStats = PackageDao::getDailyStats(today, today);
    
    if (dailyStats.contains(today)) {
        return dailyStats[today].first; // first是新增数量
    }
    return 0;
}

/**
 * @brief 获取今日取件数量
 * @return 今天已取走的快件数量
 * 
 * 实现流程：
 * 1. 获取今天的日期
 * 2. 查询今日的快件进出统计
 * 3. 提取取件数量（第二个值）
 * 4. 返回今日服务效率指标
 * 
 * 应用场景：
 * - 服务效率监控
 * - 用户活跃度分析
 * - 运营指标评估
 */
int StatsService::getTodayCollectedPackages() {
    QDate today = QDate::currentDate();
    auto dailyStats = PackageDao::getDailyStats(today, today);
    
    if (dailyStats.contains(today)) {
        return dailyStats[today].second; // second是取件数量
    }
    return 0;
}

/**
 * @brief 获取每日快件进出统计
 * @param startDate 开始日期，默认为30天前
 * @param endDate 结束日期，默认为今天
 * @return 日期到(新增数量,取件数量)的映射关系
 * 
 * 实现说明：
 * - 直接委托给PackageDao进行时间范围查询
 * - 返回指定时间段内每天的进出库统计
 * - 用于业务趋势分析和图表展示
 */
QHash<QDate, QPair<int, int>> StatsService::getDailyPackageStats(const QDate& startDate, const QDate& endDate) {
    return PackageDao::getDailyStats(startDate, endDate);
}

/**
 * @brief 获取系统运行状况统计
 * @return 包含各项关键指标的JSON文档
 * 
 * 构建流程：
 * 1. 收集快件状态分布统计
 * 2. 收集用户相关统计信息
 * 3. 收集货架使用统计数据
 * 4. 构建结构化的JSON响应
 * 5. 返回完整的系统健康报告
 * 
 * JSON结构：
 * - package_status：快件状态分布（待取件、已取件、异常件）
 * - user_stats：用户统计（总数、角色分布）
 * - shelf_stats：货架统计（整体使用率、区域分布）
 * 
 * 应用场景：
 * - 系统健康监控仪表盘
 * - API接口数据输出
 * - 第三方系统集成
 * - 管理报表生成
 */
QJsonDocument StatsService::getSystemHealthStats() {
    QJsonObject healthStats;
    
    // 快件状态统计
    QJsonObject packageStatus;
    auto statusStats = getPackageStatusStats();
    for (auto it = statusStats.constBegin(); it != statusStats.constEnd(); ++it) {
        QString statusName;
        switch (it.key()) {
            case Package::ReadyForPick:
                statusName = "待取件";
                break;
            case Package::Collected:
                statusName = "已取件";
                break;
            case Package::Anomaly:
                statusName = "异常件";
                break;
            default:
                statusName = "其他";
                break;
        }
        packageStatus[statusName] = it.value();
    }
    healthStats["package_status"] = packageStatus;
    
    // 用户统计
    QJsonObject userStats;
    userStats["total_users"] = getTotalUsers();
    auto roleDistribution = getUserRoleDistribution();
    QJsonObject roles;
    for (auto it = roleDistribution.constBegin(); it != roleDistribution.constEnd(); ++it) {
        roles[it.key()] = it.value();
    }
    userStats["role_distribution"] = roles;
    healthStats["user_stats"] = userStats;
    
    // 货架统计
    QJsonObject shelfStats;
    shelfStats["overall_usage_rate"] = getShelfUsageRate();
    auto zoneStats = getZoneDistribution();
    QJsonObject zones;
    for (auto it = zoneStats.constBegin(); it != zoneStats.constEnd(); ++it) {
        zones[it.key()] = it.value();
    }
    shelfStats["zone_usage"] = zones;
    healthStats["shelf_stats"] = shelfStats;
    
    return QJsonDocument(healthStats);
}

/**
 * @brief 更新统计缓存
 * @param date 缓存更新的目标日期
 * 
 * 实现说明：
 * - 委托给PackageDao更新指定日期的统计缓存
 * - 用于维护统计数据的缓存机制
 * - 提高频繁查询的性能表现
 */
void StatsService::updateStatsCache(const QDate& date) {
    PackageDao::updateStatsCache(date);
}

/**
 * @brief 计算用户活跃度分数
 * @param userId 用户ID
 * @param days 统计天数
 * @return 活跃度分数
 * 
 * 当前实现：
 * - 占位方法，返回默认值0
 * - 可根据具体需求实现活跃度计算算法
 * - 可考虑登录频次、操作次数、使用时长等因素
 */
int StatsService::calculateUserActivity(int userId, int days) {
    Q_UNUSED(userId);
    Q_UNUSED(days);
    // 这里可以根据需要实现用户活跃度计算逻辑
    return 0;
}

/**
 * @brief 按快递公司筛选获取包裹状态统计
 * @param companyFilter 快递公司筛选条件
 * @return 状态到数量的映射关系
 * 
 * 实现流程：
 * 1. 检查是否为"全部"筛选条件
 * 2. "全部"时直接返回总体统计结果
 * 3. 否则获取所有包裹进行公司筛选
 * 4. 根据单号前缀识别快递公司
 * 5. 统计筛选后的状态分布
 * 
 * 公司识别规则：
 * - YTO开头：圆通速递
 * - SF开头：顺丰速运
 * - ZTO开头：中通快递
 * - 其他：未识别公司
 */
QHash<Package::Status, int> StatsService::getPackageStatusStatsByCompany(const QString& companyFilter) {
    QHash<Package::Status, int> result;
    
    if (companyFilter == "全部") {
        return getPackageStatusStats(); // 复用现有方法
    }
    
    // 获取所有包裹然后筛选
    auto allPackages = PackageDao::findAllPackages(); // 获取所有包裹
    
    // 筛选快递公司包裹
    QList<Package> filteredPackages;
    for (const Package& package : allPackages) {
        QString packageCompany;
        if (package.trackingNo().startsWith("YTO")) {
            packageCompany = "圆通";
        } else if (package.trackingNo().startsWith("SF")) {
            packageCompany = "顺丰";
        } else if (package.trackingNo().startsWith("ZTO")) {
            packageCompany = "中通";
        } else {
            packageCompany = "其他";
        }
        
        if (packageCompany == companyFilter) {
            filteredPackages.append(package);
        }
    }
    
    // 统计各状态数量
    for (const Package& package : filteredPackages) {
        result[package.status()]++;
    }
    
    return result;
}

/**
 * @brief 按快递公司筛选获取包裹类型统计
 * @param companyFilter 快递公司筛选条件
 * @return 类型到数量的映射关系
 * 
 * 实现流程：
 * 1. 检查是否为"全部"筛选条件
 * 2. "全部"时直接返回总体类型统计
 * 3. 否则获取所有包裹进行公司筛选
 * 4. 根据单号前缀识别快递公司
 * 5. 统计筛选后的类型分布
 * 
 * 应用场景：
 * - 各快递公司业务类型对比
 * - 合作伙伴业务分析
 * - 业务类型优化决策
 */
QHash<QString, int> StatsService::getPackageTypeStatsByCompany(const QString& companyFilter) {
    QHash<QString, int> result;
    
    if (companyFilter == "全部") {
        return getPackageTypeStats(); // 复用现有方法
    }
    
    // 获取所有包裹然后筛选
    auto allPackages = PackageDao::findAllPackages(); // 获取所有包裹
    
    // 筛选快递公司包裹
    QList<Package> filteredPackages;
    for (const Package& package : allPackages) {
        QString packageCompany;
        if (package.trackingNo().startsWith("YTO")) {
            packageCompany = "圆通";
        } else if (package.trackingNo().startsWith("SF")) {
            packageCompany = "顺丰";
        } else if (package.trackingNo().startsWith("ZTO")) {
            packageCompany = "中通";
        } else {
            packageCompany = "其他";
        }
        
        if (packageCompany == companyFilter) {
            filteredPackages.append(package);
        }
    }
    
    // 统计各类型数量
    for (const Package& package : filteredPackages) {
        result[package.type()]++;
    }
    
    return result;
}

/**
 * @brief 按快递公司筛选获取今日新增包裹数量
 * @param companyFilter 快递公司筛选条件
 * @return 今日该公司的新增快件数量
 * 
 * 实现流程：
 * 1. 检查是否为"全部"筛选条件
 * 2. "全部"时返回总体今日新增统计
 * 3. 获取所有包裹并筛选今日创建的
 * 4. 根据单号前缀识别快递公司
 * 5. 统计符合条件的快件数量
 * 
 * 应用场景：
 * - 各公司日常业务量对比
 * - 合作伙伴活跃度监控
 * - 业务增长趋势分析
 */
int StatsService::getTodayNewPackagesByCompany(const QString& companyFilter) {
    if (companyFilter == "全部") {
        return getTodayNewPackages(); // 复用现有方法
    }
    
    QDate today = QDate::currentDate();
    
    // 获取今日包裹然后筛选
    auto allPackages = PackageDao::findAllPackages();
    QList<Package> todayPackages;
    for (const Package& package : allPackages) {
        if (package.createdAt().date() == today) {
            todayPackages.append(package);
        }
    }
    
    // 按快递公司筛选
    int count = 0;
    for (const Package& package : todayPackages) {
        QString packageCompany;
        if (package.trackingNo().startsWith("YTO")) {
            packageCompany = "圆通";
        } else if (package.trackingNo().startsWith("SF")) {
            packageCompany = "顺丰";
        } else if (package.trackingNo().startsWith("ZTO")) {
            packageCompany = "中通";
        } else {
            packageCompany = "其他";
        }
        
        if (packageCompany == companyFilter) {
            count++;
        }
    }
    
    return count;
}

/**
 * @brief 按快递公司筛选获取今日取件数量
 * @param companyFilter 快递公司筛选条件
 * @return 今日该公司快件的取件数量
 * 
 * 实现流程：
 * 1. 检查是否为"全部"筛选条件
 * 2. "全部"时返回总体今日取件统计
 * 3. 获取所有已取件且为今日的包裹
 * 4. 根据单号前缀识别快递公司
 * 5. 统计符合条件的取件数量
 * 
 * 监控指标：
 * - 各公司快件的取件效率
 * - 用户对不同公司的偏好
 * - 服务质量对比分析
 */
int StatsService::getTodayCollectedPackagesByCompany(const QString& companyFilter) {
    if (companyFilter == "全部") {
        return getTodayCollectedPackages(); // 复用现有方法
    }
    
    QDate today = QDate::currentDate();
    
    // 获取今日已取件包裹然后筛选
    auto allPackages = PackageDao::findAllPackages();
    QList<Package> todayCollectedPackages;
    for (const Package& package : allPackages) {
        if (package.status() == Package::Collected && package.createdAt().date() == today) {
            todayCollectedPackages.append(package);
        }
    }
    
    // 按快递公司筛选
    int count = 0;
    for (const Package& package : todayCollectedPackages) {
        QString packageCompany;
        if (package.trackingNo().startsWith("YTO")) {
            packageCompany = "圆通";
        } else if (package.trackingNo().startsWith("SF")) {
            packageCompany = "顺丰";
        } else if (package.trackingNo().startsWith("ZTO")) {
            packageCompany = "中通";
        } else {
            packageCompany = "其他";
        }
        
        if (packageCompany == companyFilter) {
            count++;
        }
    }
    
    return count;
} 
 
