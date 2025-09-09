/**
 * @file anomaly.cpp
 * @brief 异常件领域模型实现文件
 * @details 实现异常件的业务逻辑和智能处理功能
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 智能文本解析：多策略的异常原因解析算法
 * - 业务规则验证：完整的数据有效性和处理条件检查
 * - 类型识别算法：支持结构化和非结构化文本的类型识别
 * - 扩展性设计：便于新增异常类型和解析规则
 * 
 * 核心算法：
 * - 文本解析：优先级匹配 + 关键字识别 + 模糊匹配
 * - 类型识别：首行精确匹配 + 全文关键字搜索
 * - 备注提取：标识符定位 + 文本分割 + 格式清理
 * 
 * 业务规则：
 * - 原因长度限制：2-500字符的合理范围
 * - 处理条件验证：完整信息 + 未处理状态
 * - 类型安全保证：严格的枚举类型管理
 * 
 * 性能优化：
 * - 高效的字符串操作
 * - 智能的匹配优先级
 * - 最小化内存分配
 * - 缓存友好的算法设计
 */

#include "anomaly.h"
#include <QDebug>

/**
 * @brief Anomaly类默认构造函数
 * @details 初始化异常件对象，设置所有属性的默认值
 * 
 * 初始化说明：
 * - m_anomalyId: 0 (表示新建异常，未分配ID)
 * - m_packageId: 0 (表示未关联快件)
 * - m_handled: false (默认为未处理状态)
 * - m_handledBy: 0 (表示无处理人员)
 * - m_type: Unknown (默认为未知类型)
 * - m_reason: 空字符串 (等待设置异常原因)
 * 
 * 设计考虑：
 * - 安全的默认状态确保对象可用性
 * - 明确的初始状态便于后续验证
 * - 符合业务流程的状态初始化
 */
Anomaly::Anomaly()
    : m_anomalyId(0)
    , m_packageId(0)
    , m_handled(false)
    , m_handledBy(0)
    , m_type(Unknown)
{
}

/**
 * @brief 设置异常原因
 * @param reason 异常原因描述文本
 * @details 设置原因并自动解析异常类型，同时验证原因的有效性
 * 
 * 处理流程：
 * 1. 验证原因文本的有效性（长度、格式等）
 * 2. 设置原因文本到成员变量
 * 3. 自动解析原因中的异常类型
 * 4. 更新内部的类型字段
 * 
 * 智能解析：
 * - 从原因文本中识别异常类型标识
 * - 支持结构化和非结构化的原因描述
 * - 自动更新类型字段保持数据一致性
 * 
 * 错误处理：
 * - 无效原因输出警告日志
 * - 不设置无效的原因文本
 * - 保持对象状态的一致性
 */
void Anomaly::setReason(const QString& reason) {
    if (isValidReason(reason)) {
        m_reason = reason;
        m_type = parseTypeFromReason(reason);
    } else {
        qWarning() << "无效的异常原因:" << reason;
    }
}

/**
 * @brief 验证异常原因是否有效
 * @param reason 待验证的异常原因文本
 * @return true 如果原因有效，false 否则
 * @details 检查异常原因的基本格式和长度要求
 * 
 * 验证规则：
 * - 非空检查：原因不能为空字符串
 * - 最小长度：至少2个字符，确保描述的基本完整性
 * - 最大长度：不超过500个字符，避免过长描述影响存储和显示
 * 
 * 业务考虑：
 * - 2字符最小长度确保有意义的描述
 * - 500字符最大长度平衡描述完整性和系统性能
 * - 严格验证确保数据质量
 * 
 * 应用场景：
 * - 用户输入验证
 * - 数据导入检查
 * - API接口参数验证
 */
bool Anomaly::isValidReason(const QString& reason) {
    return !reason.isEmpty() && reason.length() >= 2 && reason.length() <= 500;
}

/**
 * @brief 获取当前异常类型的中文描述
 * @return 异常类型的用户友好描述
 * @details 返回当前异常实例类型的中文文本描述
 * 
 * 实现说明：
 * - 委托给静态方法getTypeText处理类型转换
 * - 确保类型描述的一致性和准确性
 * - 支持UI显示和报表生成
 */
QString Anomaly::getTypeDescription() const {
    return getTypeText(m_type);
}

/**
 * @brief 检查是否可以标记为已处理
 * @return true 如果满足处理条件，false 否则
 * @details 验证异常件是否具备标记为已处理的必要条件
 * 
 * 检查条件：
 * 1. 当前状态为未处理 (!m_handled)
 * 2. 关联快件ID有效 (m_packageId > 0)
 * 3. 异常原因非空 (!m_reason.isEmpty())
 * 
 * 业务逻辑：
 * - 已处理的异常不能重复处理
 * - 必须关联有效的快件记录
 * - 必须有明确的异常原因描述
 * 
 * 数据完整性：
 * - 确保处理操作的数据基础
 * - 防止无效状态的异常处理
 * - 维护业务流程的逻辑正确性
 */
bool Anomaly::canMarkAsHandled() const {
    return !m_handled && m_packageId > 0 && !m_reason.isEmpty();
}

/**
 * @brief 获取所有可用的异常类型
 * @return 有效异常类型的列表
 * @details 返回系统支持的所有业务异常类型，不包括Unknown
 * 
 * 返回类型：
 * - Damaged：损坏类异常
 * - Lost：丢失类异常
 * - Missing：缺件类异常
 * - Timeout：超时类异常
 * - AddressIssue：地址问题类异常
 * 
 * 应用场景：
 * - UI选择框数据源
 * - 业务流程类型验证
 * - 统计分析类型范围
 * - 系统配置和扩展
 */
QList<Anomaly::Type> Anomaly::getAllTypes() {
    return {
        Damaged,
        Lost,
        Missing,
        Timeout,
        AddressIssue
    };
}

/**
 * @brief 获取异常类型的中文文本描述
 * @param type 异常类型枚举值
 * @return 对应的中文描述字符串
 * @details 将异常类型枚举转换为用户友好的中文文本
 * 
 * 类型映射：
 * - Damaged -> "损坏"：包裹物理损坏
 * - Lost -> "丢失"：包裹丢失或下落不明
 * - Missing -> "缺件"：包裹内容物缺失
 * - Timeout -> "超时"：处理或取件超时
 * - AddressIssue -> "地址问题"：地址错误或无法送达
 * - Unknown/其他 -> "未知类型"：无法分类的异常
 * 
 * 本地化支持：
 * - 提供标准的中文术语
 * - 便于用户理解和操作
 * - 支持报表和文档生成
 */
QString Anomaly::getTypeText(Type type) {
    switch (type) {
        case Damaged:
            return "损坏";
        case Lost:
            return "丢失";
        case Missing:
            return "缺件";
        case Timeout:
            return "超时";
        case AddressIssue:
            return "地址问题";
        case Unknown:
        default:
            return "未知类型";
    }
}

/**
 * @brief 根据异常类型和备注创建格式化的原因字符串
 * @param type 异常类型枚举值
 * @param remark 备注内容（可选）
 * @return 格式化的异常原因字符串
 * @details 将类型和备注组合成标准格式的原因描述
 * 
 * 格式规则：
 * 1. 仅类型：直接返回类型的中文描述
 * 2. 类型+备注：返回"类型\n备注：备注内容"的格式
 * 
 * 示例输出：
 * - 仅类型："损坏"
 * - 类型+备注："损坏\n备注：包装破损，内容物散落"
 * 
 * 设计优势：
 * - 标准化的格式便于后续解析
 * - 人类可读的结构化描述
 * - 支持程序化处理和用户查看
 * - 便于数据的存储和检索
 */
QString Anomaly::createReasonWithTypeAndRemark(Type type, const QString& remark) {
    QString typeText = getTypeText(type);
    
    if (remark.isEmpty()) {
        return typeText;
    } else {
        return QString("%1\n备注：%2").arg(typeText, remark.trimmed());
    }
}

/**
 * @brief 从原因字符串中智能解析异常类型
 * @param reason 原因描述字符串
 * @return 识别出的异常类型
 * @details 使用多种策略智能识别原因文本中的异常类型
 * 
 * 解析策略（按优先级）：
 * 1. 首行精确匹配：检查第一行是否为完整的类型名称
 * 2. 全文关键字匹配：在整个文本中搜索类型关键字
 * 3. 同义词识别：支持类似含义词汇的识别
 * 
 * 关键字映射：
 * - "损坏"/"破损" -> Damaged
 * - "丢失" -> Lost  
 * - "缺件" -> Missing
 * - "超时" -> Timeout
 * - "地址" -> AddressIssue
 * 
 * 容错处理：
 * - 空字符串返回Unknown
 * - 无法识别的内容返回Unknown
 * - 大小写不敏感匹配（当前版本为精确匹配）
 * 
 * 性能优化：
 * - 优先级匹配减少不必要的检查
 * - 高效的字符串操作
 * - 避免重复的类型转换
 */
Anomaly::Type Anomaly::parseTypeFromReason(const QString& reason) {
    if (reason.isEmpty()) {
        return Unknown;
    }
    
    QStringList lines = reason.split('\n');
    QString firstLine = lines.first().trimmed();
    
    // 首行精确匹配策略
    if (firstLine == "损坏") {
        return Damaged;
    } else if (firstLine == "丢失") {
        return Lost;
    } else if (firstLine == "缺件") {
        return Missing;
    } else if (firstLine == "超时") {
        return Timeout;
    } else if (firstLine == "地址问题") {
        return AddressIssue;
    }
    
    // 全文关键字匹配策略
    if (reason.contains("损坏", Qt::CaseInsensitive) || reason.contains("破损", Qt::CaseInsensitive)) {
        return Damaged;
    } else if (reason.contains("丢失", Qt::CaseInsensitive)) {
        return Lost;
    } else if (reason.contains("缺件", Qt::CaseInsensitive)) {
        return Missing;
    } else if (reason.contains("超时", Qt::CaseInsensitive)) {
        return Timeout;
    } else if (reason.contains("地址", Qt::CaseInsensitive)) {
        return AddressIssue;
    }
    
    return Unknown;
}

/**
 * @brief 从原因字符串中解析备注内容
 * @param reason 原因描述字符串
 * @return 提取的备注内容，无备注时返回空字符串
 * @details 从结构化或非结构化的原因文本中智能提取备注信息
 * 
 * 解析策略：
 * 1. 标识符解析：查找"备注："标识符及其后续内容
 * 2. 单行推断：单行且非标准类型名称时作为备注处理
 * 3. 格式清理：去除多余的空白字符
 * 
 * 处理逻辑：
 * - 优先处理带"备注："标识的结构化文本
 * - 其次处理单行非类型文本
 * - 最后进行文本清理和格式化
 * 
 * 示例处理：
 * - "损坏\n备注：包装破损" -> "包装破损"
 * - "包装有问题" -> "包装有问题"（单行非标准类型）
 * - "损坏" -> ""（标准类型无备注）
 * 
 * 容错处理：
 * - 无备注内容返回空字符串
 * - 格式异常时尽力提取有效信息
 * - 保持与解析类型方法的一致性
 */
QString Anomaly::parseRemarkFromReason(const QString& reason) {
    if (reason.isEmpty()) {
        return QString();
    }
    
    // 查找"备注："标识符的位置
    int remarkIndex = reason.indexOf("备注：");
    if (remarkIndex == -1) {
        // 没有明确的备注标识，检查是否为单行非标准类型文本
        QStringList lines = reason.split('\n');
        if (lines.size() == 1) {
            QString firstLine = lines.first().trimmed();
            // 如果不是标准类型名称，则视为备注
            if (firstLine != "损坏" && firstLine != "丢失" && firstLine != "缺件" 
                && firstLine != "超时" && firstLine != "地址问题") {
                return firstLine;
            }
        }
        return QString();
    }
    
    // 提取"备注："后的内容并清理格式
    QString remarkContent = reason.mid(remarkIndex + 3).trimmed();
    return remarkContent;
}
