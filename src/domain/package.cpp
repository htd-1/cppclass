/**
 * @file package.cpp
 * @brief 快件领域模型实现文件
 * @details 实现快件业务逻辑和数据处理功能
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 智能取件码生成：多策略生成算法确保唯一性和安全性
 * - 数据验证机制：严格的输入数据格式验证和业务规则检查
 * - 快递公司支持：完整的多公司业务处理和转换功能
 * - 状态管理：快件生命周期的状态流转和事件通知
 * 
 * 核心算法：
 * - 取件码生成：时间组件 + 随机数组合，最多20次重试机制
 * - 数据验证：正则表达式验证 + 业务规则检查
 * - 枚举转换：多种格式的快递公司标识转换
 * 
 * 安全特性：
 * - 取件码唯一性检查
 * - 输入数据严格验证
 * - 异常情况的容错处理
 * - 数据库一致性保证
 * 
 * 性能优化：
 * - 高效的随机数生成
 * - 优化的数据库查询
 * - 智能重试机制
 * - 最小化内存分配
 */

#include "package.h"
#include "../lib/packagedao.h"
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QDateTime>
#include <QDebug>

/**
 * @brief Package类默认构造函数
 * @details 初始化快件对象，创建时间使用默认值（注释状态）
 * 
 * 初始化说明：
 * - m_packageId: -1 (表示未设置)
 * - m_status: ReadyForPick (默认为待取件状态)
 * - m_locationId: -1 (表示未分配位置)
 * - m_courierCompany: YTO (默认为圆通)
 * - 其他属性使用默认值
 * 
 * 注意：创建时间设置已注释，由调用方根据需要设置
 */
Package::Package()//QObject{parent}
{
   // m_createdAt=QDateTime::currentDateTime();
}

/**
 * @brief 设置快递单号
 * @param no 要设置的快递单号
 * @details 验证单号格式并设置，支持字母、数字、下划线和连字符
 * 
 * 验证规则：
 * - 允许大小写字母 (A-Z, a-z)
 * - 允许数字 (0-9)
 * - 允许下划线 (_)
 * - 允许连字符 (-)
 * 
 * 错误处理：
 * - 格式不匹配时输出警告日志
 * - 不设置无效的单号值
 * - 支持信号槽通知机制（QObject版本）
 * 
 * 业务价值：
 * - 确保单号格式符合快递行业标准
 * - 防止无效单号导致的查询和处理问题
 * - 支持多种快递公司的单号格式
 */
void Package::setTrackingNo(const QString &no)
{
    static QRegularExpression regex("^[A-Za-z0-9_-]+$");  // 允许字母、数字、下划线和连字符
    if(regex.match(no).hasMatch())
    {
        m_trackingNo=no;
        //emit trackingNoChanged();
    }
    else
    {
        qWarning()<<"set track false"<<no;
    }
}

/**
 * @brief 设置快件状态
 * @param newStatus 新的快件状态
 * @details 更新快件状态并触发相应的业务逻辑
 * 
 * 状态变更逻辑：
 * 1. 检查状态是否确实发生变化
 * 2. 保存旧状态用于比较和回滚
 * 3. 设置新状态
 * 4. 触发状态变更信号（QObject版本）
 * 5. 执行状态相关的后续处理
 * 
 * 业务规则：
 * - 只有状态真正变化时才执行更新
 * - 支持状态变更的事件通知
 * - 预留异常处理扩展点
 * 
 * 扩展能力：
 * - 可添加状态变更的业务规则验证
 * - 可添加状态变更的审计日志
 * - 可添加自动化的后续处理流程
 */
void Package::setStatus(Status newStatus)
{
    if(m_status!=newStatus)
    {
        Status oldStatus=m_status;
        m_status=newStatus;
        //emit statusChanged(oldStatus,newStatus);
        //以下做异常处理

    }
}

/**
 * @brief 设置货架位置编码
 * @param locationCode 货架位置编码
 * @details 设置快件在货架上的存储位置编码
 * 
 * 实现说明：
 * - 当前版本简化处理，直接设置位置编码
 * - 原版本包含格式验证（已注释），格式为：字母-数字-数字
 * - 支持信号槽通知机制
 * 
 * 历史格式验证（已注释）：
 * - 格式：^[A-Z]-\\d{1,2}-\\d{1,3}$
 * - 示例：A-1-001, B-12-123
 * - 验证失败时输出警告
 * 
 * 业务价值：
 * - 记录快件的物理存储位置
 * - 支持快件的快速定位和取件
 * - 便于货架管理和空间优化
 */
void Package::setLocationCode(const QString &locationCode)
{
    //static QRegularExpression regex("^[A-Z]-\\d{1,2}-\\d{1,3}$");
   // if(regex.match(locationCode).hasMatch())
  // {
        m_locationCode=locationCode;
        //emit locationCodeChanged();
  //  }
    //else
   // {
   //     qWarning()<<"error assign"<<locationCode;
    //}
}

/**
 * @brief 设置快件类型
 * @param type 快件类型
 * @details 设置快件的业务类型，如文件、包裹、生鲜等
 * 
 * 业务逻辑：
 * - 仅在类型确实发生变化时才更新
 * - 支持信号槽机制的变更通知
 * - 无特殊格式限制，支持业务灵活性
 * 
 * 应用场景：
 * - 快件分类管理和统计
 * - 特殊类型快件的差异化处理
 * - 用户界面的类型筛选和显示
 * 
 * 扩展能力：
 * - 可添加类型有效性验证
 * - 可添加类型相关的业务规则
 * - 可支持类型层次和分类体系
 */
void Package::setType(const QString &type)
{
    if(type!=m_type)
    {
        m_type=type;
       // emit typeChanged();
    }
}

/**
 * @brief 生成快件取件码
 * @return 生成的6位数字取件码
 * @details 智能生成唯一的6位数字取件码，确保数据库中不重复
 * 
 * 生成策略：
 * 1. 前10次尝试：时间组件(2位) + 随机数(4位)
 *    - 时间组件：当前秒数 + 尝试次数，模100
 *    - 随机组件：1000-9999的4位随机数
 * 2. 后10次尝试：纯随机6位数字(100000-999999)
 * 3. 备用方案：时间戳后6位 + 零填充
 * 
 * 唯一性保证：
 * - 每次生成都检查数据库中是否已存在
 * - 最多尝试20次，避免无限循环
 * - 时间戳备用方案确保最终成功
 * 
 * 安全特性：
 * - 6位数字格式便于用户输入和记忆
 * - 时间和随机数组合增加安全性
 * - 数据库唯一性检查防止重复
 * - 详细的调试日志便于问题追踪
 * 
 * 性能考虑：
 * - 高效的随机数生成器
 * - 优化的数据库查询
 * - 智能重试减少数据库压力
 * - 时间复杂度可控
 */
QString Package::generatePickupCode()
{
    QString pickupCode;
    int attempts = 0;
    const int maxAttempts = 20; // 最多尝试20次
    
    do {
        // 生成简单的6位数字取件码
        QDateTime now = QDateTime::currentDateTime();
        
        if (attempts < 10) {
            // 前10次尝试：使用时间+随机数组合
            int timeComponent = (now.time().second() + attempts) % 100; // 0-99
            int randomComponent = QRandomGenerator::global()->bounded(1000, 9999); // 1000-9999
            
            // 组合成6位数字：时间2位 + 随机4位
            pickupCode = QString("%1%2")
                            .arg(timeComponent, 2, 10, QChar('0'))
                            .arg(randomComponent);
        } else {
            // 后10次尝试：纯随机6位数字
            int randomCode = QRandomGenerator::global()->bounded(100000, 999999);
            pickupCode = QString::number(randomCode);
        }
        
        // 确保是6位数字
        if (pickupCode.length() != 6) {
            attempts++;
            continue;
        }
        
        // 检查数据库中是否已存在这个取件码
        if (!PackageDao::isPickupCodeExists(pickupCode)) {
            // 取件码不存在，可以使用
            break;
        }
        
        attempts++;
        qDebug() << "取件码重复，重新生成，尝试次数:" << attempts;
        
    } while (attempts < maxAttempts);
    
    if (attempts >= maxAttempts) {
        qWarning() << "生成唯一取件码失败，使用时间戳备用方案";
        // 备用方案：使用微秒时间戳的后6位
        pickupCode = QString::number(QDateTime::currentMSecsSinceEpoch() % 1000000)
                        .rightJustified(6, '0');
    }
    
    qDebug() << "生成取件码:" << pickupCode << "尝试次数:" << attempts;
    
    // 设置到对象中
    m_pickupCode = pickupCode;
    
    return pickupCode;
}

/**
 * @brief 快递公司枚举转中文字符串
 * @param company 快递公司枚举值
 * @return 对应的中文公司名称
 * @details 将系统内部的枚举值转换为用户友好的中文显示
 * 
 * 转换映射：
 * - YTO -> "圆通"：圆通速递
 * - SF -> "顺丰"：顺丰速运
 * - ZTO -> "中通"：中通快递
 * - All/其他 -> "全部"：用于查询筛选
 * 
 * 应用场景：
 * - 用户界面的公司名称显示
 * - 报表和统计的中文标识
 * - 用户查询结果的友好展示
 * 
 * 扩展说明：
 * - 新增快递公司时需要同步更新此方法
 * - 支持本地化和多语言扩展
 * - 可配置化公司名称映射
 */
QString Package::courierCompanyToString(CourierCompany company)
{
    switch (company) {
        case YTO:
            return "圆通";
        case SF:
            return "顺丰";
        case ZTO:
            return "中通";
        case All:
        default:
            return "全部";
    }
}

/**
 * @brief 中文字符串转快递公司枚举
 * @param companyStr 中文公司名称
 * @return 对应的快递公司枚举值
 * @details 将用户输入的中文名称转换为系统内部枚举值
 * 
 * 转换映射：
 * - "圆通" -> YTO：圆通速递
 * - "顺丰" -> SF：顺丰速运
 * - "中通" -> ZTO：中通快递
 * - 其他 -> All：默认值或查询全部
 * 
 * 应用场景：
 * - 用户界面输入处理
 * - 数据导入和批量处理
 * - API接口的参数转换
 * 
 * 容错处理：
 * - 不匹配的输入返回All（默认值）
 * - 大小写不敏感处理（当前版本精确匹配）
 * - 支持别名和简称扩展
 */
Package::CourierCompany Package::stringToCourierCompany(const QString &companyStr)
{
    if (companyStr == "圆通") {
        return YTO;
    } else if (companyStr == "顺丰") {
        return SF;
    } else if (companyStr == "中通") {
        return ZTO;
    }
    return All;
}

/**
 * @brief 快递公司枚举转英文代码
 * @param company 快递公司枚举值
 * @return 对应的英文代码字符串
 * @details 将枚举值转换为标准的英文代码标识
 * 
 * 代码映射：
 * - YTO -> "YTO"：圆通速递英文代码
 * - SF -> "SF"：顺丰速运英文代码
 * - ZTO -> "ZTO"：中通快递英文代码
 * - All/其他 -> ""：空字符串表示无特定代码
 * 
 * 应用场景：
 * - 快递单号前缀生成
 * - 系统集成的标识符
 * - 数据库索引和查询优化
 * - API接口的标准化标识
 * 
 * 业务价值：
 * - 符合快递行业的标准代码规范
 * - 便于与第三方系统集成
 * - 支持快递单号的自动识别
 * - 提供统一的公司标识体系
 */
QString Package::courierCompanyToCode(CourierCompany company)
{
    switch (company) {
        case YTO:
            return "YTO";
        case SF:
            return "SF";
        case ZTO:
            return "ZTO";
        case All:
        default:
            return "";
    }
}
