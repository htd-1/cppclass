/**
 * @file anomalyservice.h
 * @brief 异常件服务头文件
 * @details 定义异常件管理的核心业务逻辑服务类
 * @author
 * @date
 * @version
 * 
 * 设计理念：
 * - 异常处理：专注于快件异常情况的识别、标记和处理
 * - 状态管理：维护快件正常状态与异常状态之间的转换
 * - 批量操作：支持高效的批量异常标记和处理
 * - 货位管理：异常快件的货位自动释放和重新分配
 * 
 * 核心功能：
 * - 异常标记：将正常快件标记为异常状态
 * - 异常恢复：将异常快件恢复为正常待取状态
 * - 批量处理：支持多个快件的批量异常操作
 * - 异常查询：获取未处理和已处理的异常件列表
 * - 处理追踪：记录异常处理人员和处理时间
 * - 数据验证：确保异常标记操作的有效性
 * 
 * 异常类型：
 * - 收件人信息错误：联系方式、地址等信息有误
 * - 包裹损坏：运输过程中包裹受损
 * - 无人签收：多次派送无人接收
 * - 地址不详：收件地址不明确或不存在
 * - 拒收退回：收件人拒绝接收包裹
 * - 其他异常：系统预定义外的特殊情况
 * 
 * 业务流程：
 * 1. 异常发现：快递员或系统识别异常情况
 * 2. 异常标记：选择异常类型并提交异常原因
 * 3. 货位释放：异常件自动释放占用的存储空间
 * 4. 异常处理：客服或管理员处理异常情况
 * 5. 状态恢复：处理完成后恢复正常状态或其他处理
 * 
 * 数据一致性：
 * - 状态同步：快件状态与异常记录保持一致
 * - 货位管理：异常状态变化时自动处理货位分配
 * - 事务安全：关键操作确保数据完整性
 * - 回滚机制：操作失败时自动恢复原始状态
 * 
 * 使用示例：
 * ```cpp
 * // 标记单个异常
 * bool success = AnomalyService::markPackageAsAnomaly("YTO20241201001", "收件人电话错误");
 * 
 * // 批量标记异常
 * QStringList trackingNos = {"YTO001", "YTO002", "YTO003"};
 * int count = AnomalyService::batchMarkPackagesAsAnomaly(trackingNos, "地址不详");
 * 
 * // 获取未处理异常列表
 * auto anomalies = AnomalyService::getUnhandledAnomalies();
 * 
 * // 恢复异常件
 * bool restored = AnomalyService::restorePackageFromAnomaly("YTO20241201001");
 * ```
 */

#ifndef ANOMALYSERVICE_H
#define ANOMALYSERVICE_H

#include "anomaly.h"
#include "package.h"
#include <QString>
#include <QList>

/**
 * @brief 异常件服务类
 * @details 提供异常件管理的核心业务逻辑，是快递系统异常处理的中心组件
 * 
 * 主要职责：
 * 1. 异常件的标记和状态管理
 * 2. 异常件的批量处理操作
 * 3. 异常件的查询和信息获取
 * 4. 异常件的恢复和状态转换
 * 5. 异常处理流程的跟踪记录
 * 6. 相关数据的验证和完整性保证
 * 
 * 设计特点：
 * - 静态方法：无状态设计，所有方法为静态方法
 * - 事务安全：关键操作保证数据一致性
 * - 批量优化：支持高效的批量操作
 * - 智能货位：异常状态变化时自动管理货位
 * - 完整追踪：详细的操作日志和状态记录
 * 
 * 状态流转：
 * 正常状态(待取件/已入库) -> 异常状态(Anomaly) -> 已处理/恢复正常
 * 
 * 安全机制：
 * - 状态验证：只有特定状态的快件才能标记为异常
 * - 数据回滚：操作失败时自动恢复原始状态
 * - 权限控制：配合上层权限验证确保操作安全
 * - 完整性检查：确保快件和异常记录的数据一致性
 */
class AnomalyService {
public:
    AnomalyService();           ///< 构造函数
    ~AnomalyService() = default; ///< 默认析构函数

    /**
     * @brief 将快件标记为异常（单个）
     * @param trackingNo 快件单号
     * @param reason 异常原因（2-200个字符）
     * @return 是否成功标记为异常
     * 
     * 执行流程：
     * 1. 验证输入参数的有效性
     * 2. 查找并验证快件是否存在
     * 3. 检查快件当前状态是否允许标记为异常
     * 4. 更新快件状态为异常（自动释放货位）
     * 5. 创建异常记录保存异常信息
     * 6. 操作失败时自动回滚状态
     * 
     * 异常原因示例：
     * - "收件人电话错误"
     * - "包裹外包装损坏"
     * - "地址不详，无法送达"
     * - "收件人拒收"
     */
    static bool markPackageAsAnomaly(const QString& trackingNo, const QString& reason);

    /**
     * @brief 批量将快件标记为异常
     * @param trackingNos 快件单号列表
     * @param reason 异常原因（统一的异常原因）
     * @return 成功标记的快件数量
     * 
     * 批量处理特点：
     * - 逐个验证每个快件的状态
     * - 跳过已经是异常状态的快件
     * - 跳过不存在的快件
     * - 批量创建异常记录，提高效率
     * - 返回实际成功处理的数量
     * 
     * 适用场景：
     * - 同一批次快件出现相同问题
     * - 运输过程中的批量异常
     * - 定期的异常件处理操作
     */
    static int batchMarkPackagesAsAnomaly(const QStringList& trackingNos, const QString& reason);

    /**
     * @brief 获取未处理的异常件列表（包含包裹信息）
     * @return 异常件列表，每个元素包含Package和Anomaly的配对信息
     * 
     * 返回数据：
     * - Package：快件的完整信息（单号、收件人、状态等）
     * - Anomaly：异常的详细信息（原因、创建时间、处理状态等）
     * 
     * 用途：
     * - 异常件处理工作台
     * - 客服处理界面
     * - 异常件统计报表
     */
    static QList<QPair<Package, Anomaly>> getUnhandledAnomalies();

    /**
     * @brief 获取所有异常件列表（包含包裹信息，包括已处理的）
     * @return 完整的异常件历史列表
     * 
     * 包含内容：
     * - 未处理的异常件
     * - 已处理的异常件
     * - 已恢复的异常件
     * 
     * 适用场景：
     * - 异常件历史查询
     * - 统计分析和报表
     * - 审计和追踪记录
     */
    static QList<QPair<Package, Anomaly>> getAllAnomalies();

    /**
     * @brief 将异常件恢复为正常状态
     * @param trackingNo 快件单号
     * @return 是否成功恢复
     * 
     * 恢复流程：
     * 1. 验证快件是否为异常状态
     * 2. 更新快件状态为待取件（自动分配新货位）
     * 3. 删除对应的异常记录
     * 4. 记录恢复操作日志
     * 
     * 应用场景：
     * - 异常问题已解决，快件可正常取件
     * - 异常标记错误，需要恢复正常状态
     * - 客服处理完成后的状态恢复
     */
    static bool restorePackageFromAnomaly(const QString& trackingNo);

    /**
     * @brief 标记异常为已处理
     * @param trackingNo 快件单号
     * @param handledBy 处理人员ID
     * @return 是否成功标记为已处理
     * 
     * 处理标记：
     * - 不改变快件状态，仅标记异常记录为已处理
     * - 记录处理人员和处理时间
     * - 用于跟踪异常处理进度
     * 
     * 使用场景：
     * - 异常已联系处理但未最终解决
     * - 需要记录处理人员的操作
     * - 异常处理流程的状态跟踪
     */
    static bool markAnomalyAsHandled(const QString& trackingNo, int handledBy);

    /**
     * @brief 获取异常件的详细信息
     * @param trackingNo 快件单号
     * @return 异常信息的optional对象，不存在时返回nullopt
     * 
     * 返回信息：
     * - 异常ID和创建时间
     * - 异常原因和类型
     * - 处理状态和处理人员
     * - 处理时间等详细信息
     */
    static std::optional<Anomaly> getAnomalyInfo(const QString& trackingNo);

    /**
     * @brief 验证是否可以标记为异常
     * @param trackingNo 快件单号
     * @param reason 异常原因
     * @return 验证结果，空字符串表示通过，否则返回错误信息
     * 
     * 验证项目：
     * - 快件单号是否为空
     * - 异常原因是否符合长度要求
     * - 快件是否存在
     * - 快件状态是否允许标记为异常
     * 
     * 错误信息示例：
     * - "快件单号不能为空"
     * - "异常原因长度必须在2-200个字符之间"
     * - "未找到指定的快件"
     * - "已取件的快件不能标记为异常"
     */
    static QString validateMarkAsAnomaly(const QString& trackingNo, const QString& reason);

private:
    /**
     * @brief 获取包裹ID
     * @param trackingNo 快件单号
     * @return 包裹的数据库ID，不存在时返回0
     * @details 内部辅助方法，用于根据快件单号获取包裹的数据库主键ID
     */
    static int getPackageId(const QString& trackingNo);
};

#endif // ANOMALYSERVICE_H 
