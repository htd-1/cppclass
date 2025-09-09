/**
 * @file anomaly.h
 * @brief 异常件领域模型头文件
 * @details 定义快递管理系统中异常件的业务模型和处理逻辑
 * @author
 * @date
 * @version
 * 
 * 领域特色：
 * - 异常分类管理：支持损坏、丢失、缺件、超时、地址问题等多种异常类型
 * - 智能文本解析：自动识别异常原因中的类型和备注信息
 * - 处理状态跟踪：记录异常件的处理状态和处理人员
 * - 业务规则验证：异常原因有效性、处理条件等业务规则检查
 * 
 * 设计理念：
 * - 领域驱动设计：封装异常件相关的所有业务逻辑
 * - 类型安全：使用枚举确保异常类型的准确性
 * - 文本智能：支持结构化和非结构化的异常描述
 * - 扩展友好：便于新增异常类型和处理规则
 * 
 * 核心功能：
 * - 异常类型管理：预定义的异常类型体系
 * - 异常原因解析：智能解析原因文本获取类型和备注
 * - 处理状态管理：异常件的处理流程和状态跟踪
 * - 数据验证：异常信息的完整性和有效性验证
 */

#ifndef ANOMALY_H
#define ANOMALY_H

#include <QString>
#include <QDateTime>
#include <QList>

/**
 * @brief 异常件领域模型类
 * @details 快递管理系统中异常件的完整业务模型，管理异常件的生命周期
 * 
 * 职责范围：
 * - 异常信息管理：异常类型、原因、处理状态等基本信息
 * - 文本智能解析：从原因文本中提取类型和备注信息
 * - 业务规则验证：异常原因有效性、处理条件等验证
 * - 类型系统支持：标准化的异常类型分类和描述
 * 
 * 业务特性：
 * - 多类型支持：损坏、丢失、缺件、超时、地址问题等
 * - 智能解析：自动识别原因文本中的类型标识
 * - 状态管理：处理状态、处理人员的完整跟踪
 * - 扩展能力：支持新增异常类型和处理规则
 * 
 * 数据安全：
 * - 输入验证：异常原因长度和格式检查
 * - 状态一致性：处理状态的逻辑一致性保证
 * - 业务规则：符合异常处理流程的业务约束
 */
class Anomaly {
public:
    /**
     * @brief 异常类型枚举
     * @details 定义系统支持的所有异常类型，便于分类管理和统计分析
     */
    enum Type {
        Unknown = 0,        ///< 未知类型：无法归类或未指定的异常
        Damaged = 1,        ///< 损坏：包裹在运输或存储过程中发生损坏
        Lost = 2,           ///< 丢失：包裹在运输过程中丢失或下落不明
        Missing = 3,        ///< 缺件：包裹内容物缺失或不完整
        Timeout = 4,        ///< 超时：包裹长时间未被取件或处理超时
        AddressIssue = 5    ///< 地址问题：收件地址错误或无法送达
    };

    /**
     * @brief 默认构造函数
     * @details 初始化异常件对象，设置默认值
     */
    Anomaly();
    
    /**
     * @brief 默认析构函数
     */
    ~Anomaly() = default;

    // ==================== Getter方法 ====================
    
    /**
     * @brief 获取异常ID
     * @return 异常记录的唯一标识ID
     */
    int anomalyId() const { return m_anomalyId; }
    
    /**
     * @brief 获取关联的快件ID
     * @return 异常件对应的快件ID
     */
    int packageId() const { return m_packageId; }
    
    /**
     * @brief 获取异常原因
     * @return 异常的详细原因描述
     */
    QString reason() const { return m_reason; }
    
    /**
     * @brief 获取处理状态
     * @return true表示已处理，false表示未处理
     */
    bool handled() const { return m_handled; }
    
    /**
     * @brief 获取处理人员ID
     * @return 处理此异常的用户ID
     */
    int handledBy() const { return m_handledBy; }
    
    /**
     * @brief 获取异常类型
     * @return 异常类型枚举值
     */
    Type type() const { return m_type; }

    // ==================== Setter方法 ====================
    
    /**
     * @brief 设置异常ID
     * @param id 异常记录ID
     */
    void setAnomalyId(int id) { m_anomalyId = id; }
    
    /**
     * @brief 设置关联的快件ID
     * @param packageId 快件ID
     */
    void setPackageId(int packageId) { m_packageId = packageId; }
    
    /**
     * @brief 设置异常原因
     * @param reason 异常原因描述
     * @details 设置原因并自动解析异常类型，验证原因有效性
     */
    void setReason(const QString& reason);
    
    /**
     * @brief 设置处理状态
     * @param handled 是否已处理
     */
    void setHandled(bool handled) { m_handled = handled; }
    
    /**
     * @brief 设置处理人员ID
     * @param handledBy 处理人员的用户ID
     */
    void setHandledBy(int handledBy) { m_handledBy = handledBy; }
    
    /**
     * @brief 设置异常类型
     * @param type 异常类型枚举值
     */
    void setType(Type type) { m_type = type; }

    // ==================== 业务方法 ====================
    
    /**
     * @brief 验证异常原因是否有效
     * @param reason 异常原因文本
     * @return 是否为有效的异常原因
     * @details 检查原因文本的长度和格式是否符合业务要求
     * 
     * 验证规则：
     * - 不能为空字符串
     * - 长度至少2个字符
     * - 长度不超过500个字符
     * - 确保原因描述的完整性和合理性
     */
    static bool isValidReason(const QString& reason);

    /**
     * @brief 获取当前异常类型的描述
     * @return 异常类型的中文描述
     * @details 返回当前异常实例类型的用户友好描述
     */
    QString getTypeDescription() const;

    /**
     * @brief 检查是否可以标记为已处理
     * @return 是否满足标记为已处理的条件
     * @details 验证异常件是否具备完成处理的必要条件
     * 
     * 检查条件：
     * - 当前状态为未处理
     * - 关联的快件ID有效（大于0）
     * - 异常原因不为空
     * - 确保数据完整性
     */
    bool canMarkAsHandled() const;

    // ==================== 静态工具方法 ====================
    
    /**
     * @brief 获取所有可用的异常类型
     * @return 异常类型列表（不包括Unknown）
     * @details 返回系统支持的所有有效异常类型，用于UI选择和业务处理
     */
    static QList<Type> getAllTypes();

    /**
     * @brief 获取异常类型的中文描述
     * @param type 异常类型枚举值
     * @return 对应的中文描述文本
     * @details 将异常类型枚举转换为用户友好的中文描述
     * 
     * 类型映射：
     * - Damaged -> "损坏"
     * - Lost -> "丢失"
     * - Missing -> "缺件"
     * - Timeout -> "超时"
     * - AddressIssue -> "地址问题"
     * - Unknown -> "未知类型"
     */
    static QString getTypeText(Type type);

    /**
     * @brief 根据异常类型和备注创建格式化的原因字符串
     * @param type 异常类型
     * @param remark 备注内容
     * @return 格式化的异常原因字符串
     * @details 将类型和备注组合成标准格式的原因描述
     * 
     * 格式规则：
     * - 仅类型：直接返回类型文本
     * - 类型+备注：返回"类型\n备注：备注内容"格式
     * - 便于后续解析和显示
     */
    static QString createReasonWithTypeAndRemark(Type type, const QString& remark);

    /**
     * @brief 从原因字符串中解析异常类型
     * @param reason 原因字符串
     * @return 解析出的异常类型
     * @details 智能解析原因文本，识别其中的异常类型标识
     * 
     * 解析策略：
     * 1. 优先匹配第一行的完整类型名称
     * 2. 其次进行全文关键字匹配
     * 3. 支持多种表达方式的识别
     * 4. 无法识别时返回Unknown
     */
    static Type parseTypeFromReason(const QString& reason);

    /**
     * @brief 从原因字符串中解析备注内容
     * @param reason 原因字符串
     * @return 解析出的备注内容
     * @details 从结构化或非结构化的原因文本中提取备注信息
     * 
     * 解析规则：
     * 1. 查找"备注："标识符后的内容
     * 2. 单行非类型文本作为备注
     * 3. 去除多余的空白字符
     * 4. 返回空字符串表示无备注
     */
    static QString parseRemarkFromReason(const QString& reason);

private:
    int m_anomalyId;        ///< 异常记录ID
    int m_packageId;        ///< 关联的快件ID
    QString m_reason;       ///< 异常原因描述
    bool m_handled;         ///< 处理状态：true已处理，false未处理
    int m_handledBy;        ///< 处理人员用户ID
    Type m_type;            ///< 异常类型
};

#endif // ANOMALY_H 
