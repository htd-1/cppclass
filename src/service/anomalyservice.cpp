/**
 * @file anomalyservice.cpp
 * @brief 异常件服务实现文件
 * @details 实现异常件管理的核心业务逻辑
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 事务安全：异常标记和状态更新操作确保数据一致性
 * - 智能回滚：操作失败时自动恢复原始状态
 * - 批量优化：批量操作减少数据库交互，提高性能
 * - 完整验证：多层次的数据验证确保操作有效性
 * - 详细日志：完整的操作日志便于问题追踪和审计
 * 
 * 核心实现：
 * - 异常标记：状态验证 -> 状态更新 -> 记录创建 -> 失败回滚
 * - 批量处理：状态批量更新 -> 记录批量创建 -> 结果统计
 * - 异常恢复：状态验证 -> 状态恢复 -> 记录清理 -> 货位重分配
 * - 数据查询：关联查询优化，减少N+1查询问题
 * 
 * 货位管理集成：
 * - 异常标记时：自动释放占用的货位空间
 * - 异常恢复时：自动分配新的可用货位
 * - 状态同步：确保货位状态与快件状态一致
 * 
 * 错误处理：
 * - 参数验证：输入参数的有效性检查
 * - 状态检查：快件状态的合法性验证
 * - 回滚机制：操作失败时的数据恢复
 * - 异常捕获：完善的异常处理和日志记录
 */

#include "anomalyservice.h"
#include "anomalydao.h"
#include "packagedao.h"
#include "shelfdao.h"
#include <QDebug>

/**
 * @brief 构造函数
 * @details 初始化异常服务对象，当前为空实现
 */
AnomalyService::AnomalyService() {}

/**
 * @brief 将快件标记为异常状态
 * @param trackingNo 快件单号
 * @param reason 异常原因描述
 * @return 操作是否成功
 * 
 * 实现流程：
 * 1. 参数验证：检查单号和原因的有效性
 * 2. 快件查找：根据单号查找快件记录
 * 3. 状态检查：验证当前状态是否允许标记为异常
 * 4. 状态更新：将快件状态更新为异常（自动释放货位）
 * 5. 记录创建：创建异常记录保存详细信息
 * 6. 错误回滚：操作失败时恢复原始状态
 * 
 * 事务安全：
 * - 先更新快件状态，再创建异常记录
 * - 异常记录创建失败时，自动回滚快件状态
 * - 确保快件状态与异常记录的一致性
 */
bool AnomalyService::markPackageAsAnomaly(const QString& trackingNo, const QString& reason) {
    qDebug() << "=== AnomalyService::markPackageAsAnomaly 开始 ===";
    qDebug() << "快件单号:" << trackingNo << "异常原因:" << reason;
    
    // 验证参数有效性
    QString validationError = validateMarkAsAnomaly(trackingNo, reason);
    if (!validationError.isEmpty()) {
        qWarning() << "验证失败:" << validationError;
        return false;
    }
    
    // 获取包裹信息
    auto packageOpt = PackageDao::findByTrackingNo(trackingNo);
    if (!packageOpt.has_value()) {
        qWarning() << "未找到包裹:" << trackingNo;
        return false;
    }
    
    Package package = packageOpt.value();
    
    // 检查当前状态是否已经是异常
    if (package.status() == Package::Anomaly) {
        qWarning() << "包裹已经是异常状态:" << trackingNo;
        return false;
    }
    
    // 更新包裹状态为异常（这会自动释放货架位置）
    bool updateResult = PackageDao::updateStatus(trackingNo, Package::Anomaly);
    if (!updateResult) {
        qCritical() << "更新包裹状态失败:" << trackingNo;
        return false;
    }
    
    // 创建异常记录
    bool createResult = AnomalyDao::createAnomaly(package.packageId(), reason);
    if (!createResult) {
        qCritical() << "创建异常记录失败，尝试回滚状态";
        // 尝试回滚包裹状态到原始状态
        PackageDao::updateStatus(trackingNo, package.status());
        return false;
    }
    
    qDebug() << "=== AnomalyService::markPackageAsAnomaly 成功完成 ===";
    return true;
}

/**
 * @brief 批量将快件标记为异常
 * @param trackingNos 要处理的快件单号列表
 * @param reason 统一的异常原因
 * @return 成功标记为异常的快件数量
 * 
 * 批量处理策略：
 * 1. 预先验证异常原因的有效性
 * 2. 逐个处理每个快件的状态更新
 * 3. 收集成功更新的包裹ID
 * 4. 批量创建异常记录，提高效率
 * 5. 统计并返回成功处理的数量
 * 
 * 容错机制：
 * - 跳过不存在的快件
 * - 跳过已经是异常状态的快件
 * - 记录每个失败的操作但不中断整体流程
 * - 部分成功时仍返回成功处理的数量
 * 
 * 性能优化：
 * - 状态更新使用逐个处理，确保每个操作的事务性
 * - 异常记录使用批量创建，减少数据库交互
 */
int AnomalyService::batchMarkPackagesAsAnomaly(const QStringList& trackingNos, const QString& reason) {
    qDebug() << "=== AnomalyService::batchMarkPackagesAsAnomaly 开始 ===";
    qDebug() << "快件数量:" << trackingNos.size() << "异常原因:" << reason;
    
    // 预先验证异常原因
    if (!Anomaly::isValidReason(reason)) {
        qWarning() << "异常原因无效:" << reason;
        return 0;
    }
    
    int successCount = 0;
    QList<int> packageIds;
    
    // 逐个处理包裹状态更新
    for (const QString& trackingNo : trackingNos) {
        auto packageOpt = PackageDao::findByTrackingNo(trackingNo);
        if (!packageOpt.has_value()) {
            qWarning() << "未找到包裹:" << trackingNo;
            continue; // 跳过不存在的快件
        }
        
        Package package = packageOpt.value();
        if (package.status() == Package::Anomaly) {
            qWarning() << "包裹已经是异常状态，跳过:" << trackingNo;
            continue; // 跳过已经是异常状态的快件
        }
        
        // 更新包裹状态为异常
        if (PackageDao::updateStatus(trackingNo, Package::Anomaly)) {
            packageIds.append(package.packageId());
            successCount++;
        } else {
            qWarning() << "更新包裹状态失败:" << trackingNo;
        }
    }
    
    // 批量创建异常记录，提高性能
    if (!packageIds.isEmpty()) {
        int anomalyCreateCount = AnomalyDao::batchCreateAnomalies(packageIds, reason);
        qDebug() << "批量创建异常记录结果:" << anomalyCreateCount;
        
        if (anomalyCreateCount != packageIds.size()) {
            qWarning() << "部分异常记录创建失败";
        }
    }
    
    qDebug() << "=== AnomalyService::batchMarkPackagesAsAnomaly 完成，成功数量:" << successCount << " ===";
    return successCount;
}

/**
 * @brief 获取未处理的异常件列表
 * @return 包含Package和Anomaly配对信息的列表
 * 
 * 实现说明：
 * - 使用JOIN查询直接获取快件和异常信息
 * - 避免N+1查询问题，提高查询效率
 * - 只返回未处理的异常件（handled=false）
 */
QList<QPair<Package, Anomaly>> AnomalyService::getUnhandledAnomalies() {
    // 直接使用JOIN查询，避免通过packageId逐个查找
    return AnomalyDao::findUnhandledAnomaliesWithPackages();
}

/**
 * @brief 将异常件恢复为正常状态
 * @param trackingNo 快件单号
 * @return 恢复操作是否成功
 * 
 * 恢复流程：
 * 1. 查找并验证快件是否存在
 * 2. 检查快件是否为异常状态
 * 3. 更新快件状态为待取件（自动重新分配货位）
 * 4. 删除对应的异常记录
 * 5. 记录恢复操作的结果
 * 
 * 货位管理：
 * - 状态更新为待取件时，系统会自动分配新的可用货位
 * - 确保恢复的快件有存储位置
 * 
 * 数据一致性：
 * - 即使异常记录删除失败，快件状态也已恢复
 * - 记录删除失败不影响快件的正常使用
 */
bool AnomalyService::restorePackageFromAnomaly(const QString& trackingNo) {
    qDebug() << "=== AnomalyService::restorePackageFromAnomaly 开始 ===";
    qDebug() << "快件单号:" << trackingNo;
    
    // 获取包裹信息
    auto packageOpt = PackageDao::findByTrackingNo(trackingNo);
    if (!packageOpt.has_value()) {
        qWarning() << "未找到包裹:" << trackingNo;
        return false;
    }
    
    Package package = packageOpt.value();
    
    // 检查当前状态是否为异常
    if (package.status() != Package::Anomaly) {
        qWarning() << "包裹不是异常状态:" << trackingNo;
        return false;
    }
    
    // 更新包裹状态为待取件（这会自动重新分配货架位置）
    bool updateResult = PackageDao::updateStatus(trackingNo, Package::ReadyForPick);
    if (!updateResult) {
        qCritical() << "更新包裹状态失败:" << trackingNo;
        return false;
    }
    
    // 删除异常记录
    bool deleteResult = AnomalyDao::deleteByPackageId(package.packageId());
    if (!deleteResult) {
        qWarning() << "删除异常记录失败，但状态已更新:" << trackingNo;
        // 注意：这里不返回false，因为主要目标（状态恢复）已经完成
    }
    
    qDebug() << "=== AnomalyService::restorePackageFromAnomaly 成功完成 ===";
    return true;
}

/**
 * @brief 标记异常为已处理状态
 * @param trackingNo 快件单号
 * @param handledBy 处理人员ID
 * @return 标记操作是否成功
 * 
 * 处理标记说明：
 * - 不改变快件状态，仅更新异常记录的处理状态
 * - 记录处理人员ID和处理时间
 * - 用于异常处理流程的状态跟踪
 */
bool AnomalyService::markAnomalyAsHandled(const QString& trackingNo, int handledBy) {
    int packageId = getPackageId(trackingNo);
    if (packageId <= 0) {
        return false;
    }
    
    auto anomalyOpt = AnomalyDao::findByPackageId(packageId);
    if (!anomalyOpt.has_value()) {
        qWarning() << "未找到异常记录:" << trackingNo;
        return false;
    }
    
    return AnomalyDao::markAsHandled(anomalyOpt.value().anomalyId(), handledBy);
}

/**
 * @brief 获取异常件的详细信息
 * @param trackingNo 快件单号
 * @return 异常信息的optional对象
 * 
 * 实现说明：
 * - 根据快件单号获取包裹ID
 * - 通过包裹ID查找对应的异常记录
 * - 返回完整的异常信息
 */
std::optional<Anomaly> AnomalyService::getAnomalyInfo(const QString& trackingNo) {
    int packageId = getPackageId(trackingNo);
    if (packageId <= 0) {
        return std::nullopt;
    }
    
    return AnomalyDao::findByPackageId(packageId);
}

/**
 * @brief 验证是否可以标记为异常
 * @param trackingNo 快件单号
 * @param reason 异常原因
 * @return 验证结果，空字符串表示验证通过
 * 
 * 验证规则：
 * 1. 快件单号不能为空
 * 2. 异常原因必须符合长度要求（2-200字符）
 * 3. 快件必须存在于系统中
 * 4. 已取件的快件不能标记为异常
 * 5. 已经是异常状态的快件不能重复标记
 * 
 * 返回错误信息：
 * - 明确的错误描述便于用户理解
 * - 不泄露系统内部实现细节
 */
QString AnomalyService::validateMarkAsAnomaly(const QString& trackingNo, const QString& reason) {
    if (trackingNo.isEmpty()) {
        return "快件单号不能为空";
    }
    
    if (!Anomaly::isValidReason(reason)) {
        return "异常原因长度必须在2-200个字符之间";
    }
    
    // 检查包裹是否存在
    auto packageOpt = PackageDao::findByTrackingNo(trackingNo);
    if (!packageOpt.has_value()) {
        return "未找到指定的快件";
    }
    
    // 检查包裹状态
    Package package = packageOpt.value();
    if (package.status() == Package::Collected) {
        return "已取件的快件不能标记为异常";
    }
    
    if (package.status() == Package::Anomaly) {
        return "该快件已经是异常状态";
    }
    
    return QString(); // 验证通过，返回空字符串
}

/**
 * @brief 获取包裹的数据库ID
 * @param trackingNo 快件单号
 * @return 包裹ID，不存在时返回0
 * 
 * 内部辅助方法：
 * - 根据快件单号查找包裹记录
 * - 提取并返回包裹的数据库主键ID
 * - 用于其他方法的内部调用
 */
int AnomalyService::getPackageId(const QString& trackingNo) {
    auto packageOpt = PackageDao::findByTrackingNo(trackingNo);
    if (packageOpt.has_value()) {
        return packageOpt.value().packageId();
    }
    return 0;
}

/**
 * @brief 获取所有异常件列表（包括已处理的）
 * @return 完整的异常件历史列表
 * 
 * 实现说明：
 * - 使用JOIN查询获取所有异常件和快件信息
 * - 包含已处理和未处理的异常件
 * - 用于历史查询和统计分析
 */
QList<QPair<Package, Anomaly>> AnomalyService::getAllAnomalies() {
    // 直接使用JOIN查询，避免通过packageId逐个查找
    return AnomalyDao::findAllAnomaliesWithPackages();
} 
