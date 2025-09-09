/**
 * @file package.h
 * @brief 快件领域模型头文件
 * @details 定义快递管理系统的核心业务实体 - 快件包裹
 * @author
 * @date
 * @version
 * 
 * 领域特色：
 * - 业务核心实体：快递包裹的完整业务模型
 * - 多公司支持：圆通、顺丰、中通等主流快递公司
 * - 状态生命周期：待取件、已取件、异常件的完整状态管理
 * - 安全取件码：自动生成6位数字取件码确保取件安全
 * - 位置管理：支持货架编码和位置ID的双重定位
 * 
 * 设计理念：
 * - 领域驱动设计：封装快件相关的所有业务逻辑
 * - 数据完整性：严格的数据验证和格式检查
 * - 业务规则：快递行业标准的业务流程支持
 * - 扩展性：支持新增快递公司和状态类型
 * 
 * 核心功能：
 * - 快件基本信息管理：单号、类型、重量、收发件人等
 * - 状态生命周期：从入库到取件的完整状态跟踪
 * - 位置管理：货架分配、位置编码、存储管理
 * - 取件安全：取件码生成、验证、唯一性保证
 * - 公司支持：多快递公司的统一业务处理
 */

#ifndef PACKAGE_H
#define PACKAGE_H
//
//#include <QObject>
#include <QDateTime>
#include "User.h"

/**
 * @brief 快件领域模型类
 * @details 快递管理系统的核心业务实体，管理快件的完整生命周期
 * 
 * 职责范围：
 * - 快件基本信息：单号、类型、重量、时间等属性管理
 * - 状态管理：快件从入库到取件的状态流转
 * - 位置管理：货架分配、位置编码、存储位置
 * - 安全控制：取件码生成、验证、防重复机制
 * - 业务规则：快递行业标准的验证和处理规则
 * 
 * 业务特性：
 * - 多公司支持：统一处理不同快递公司的业务
 * - 智能编码：自动生成符合规范的取件码
 * - 状态流转：严格的状态变更控制和通知
 * - 数据验证：单号格式、位置编码等数据完整性保证
 * 
 * 扩展能力：
 * - 支持新增快递公司类型
 * - 支持新增包裹状态
 * - 支持自定义验证规则
 * - 支持业务流程扩展
 */
class Package //public QObject
{
    /*Q_OBJECT
    Q_PROPERTY(int packageId READ packageId CONSTANT)
    Q_PROPERTY(QString trackingNo READ trackingNo WRITE setTrackingNo NOTIFY trackingNoChanged)
    Q_PROPERTY(Status status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(QString locationCode READ locationCode NOTIFY locationCodeChanged)
    Q_PROPERTY(QString type READ type WRITE setType NOTIFY typeChanged)*/
public:
    /**
     * @brief 默认构造函数
     * @details 创建快件对象，初始化默认状态为待取件
     */
    Package();
    
    /**
     * @brief 默认析构函数
     */
    ~Package()=default;
    
    /**
     * @brief 快件状态枚举
     * @details 定义快件在系统中的生命周期状态
     */
    enum Status
    {
        //Pending,      ///< 待处理（预留状态）
        //InTransit,    ///< 运输中（预留状态）
        //Arrived,      ///< 已到达（预留状态）
        ReadyForPick,   ///< 待取件：快件已入库等待取件
        Collected,      ///< 已取件：快件已被收件人取走
        //Returned,     ///< 已退回（预留状态）
        Anomaly         ///< 异常件：包裹出现异常需要特殊处理
    };
    
    /**
     * @brief 快递公司枚举
     * @details 支持的快递公司类型，便于分类管理和统计
     */
    enum CourierCompany
    {
        All = 0,        ///< 全部公司（用于查询筛选）
        YTO = 1,        ///< 圆通速递
        SF = 2,         ///< 顺丰速运
        ZTO = 3         ///< 中通快递
    };
    
    //Q_ENUM(Status)
    //explicit Package(QObject *parent = nullptr);
    
    // ==================== Getter方法 ====================
    
    /**
     * @brief 获取快件ID
     * @return 快件的唯一标识ID
     */
    int packageId()const{return m_packageId;}
    
    /**
     * @brief 获取快件类型
     * @return 快件类型（如：文件、包裹、生鲜等）
     */
    QString type()const{return m_type;}
    
    /**
     * @brief 获取快递单号
     * @return 快件的追踪单号
     */
    QString trackingNo()const{return m_trackingNo;}
    
    /**
     * @brief 获取货架位置编码
     * @return 快件存储的货架位置编码
     */
    QString  locationCode()const{return m_locationCode;}
    
    /**
     * @brief 获取位置ID
     * @return 快件存储位置的数据库ID
     */
    int locationId()const{return m_locationId;}
    
    /**
     * @brief 获取快件状态
     * @return 当前快件状态枚举值
     */
    Status status()const{return m_status;}
    
    /**
     * @brief 获取取件码
     * @return 6位数字取件码
     */
    QString pickupCode()const{return m_pickupCode;}
    
    /**
     * @brief 获取收件人ID
     * @return 收件人的用户ID
     */
    int receiver()const{return m_receiver;}
    
    /**
     * @brief 获取创建时间
     * @return 快件入库的时间
     */
    QDateTime createdAt()const{return m_createdAt;}
    
    /**
     * @brief 获取寄件人ID
     * @return 寄件人的用户ID
     */
    int sender()const{return m_sender;}
    
    /**
     * @brief 获取重量
     * @return 快件重量（千克）
     */
    float weight()const{return m_weight;}
    
    /**
     * @brief 获取快递公司
     * @return 快递公司枚举值
     */
    CourierCompany courierCompany() const{return m_courierCompany;}
    
    // ==================== Setter方法 ====================
    
    /**
     * @brief 设置创建时间
     * @param createdAt 快件创建时间
     */
    void setCreatedAt(const QDateTime& createdAt ){m_createdAt=createdAt;}
    
    /**
     * @brief 设置快递单号
     * @param no 快递单号
     * @details 验证单号格式（字母、数字、下划线、连字符），格式错误会输出警告
     */
    void setTrackingNo(const QString &no);
    
    /**
     * @brief 设置快件重量
     * @param weight 重量（千克）
     */
    void setWeight(float weight){m_weight=weight;}
    
    /**
     * @brief 设置寄件人ID
     * @param userid 寄件人用户ID
     */
    void setSender(int userid){m_sender=userid;}
    
    /**
     * @brief 设置收件人ID
     * @param userid 收件人用户ID
     */
    void setReceiver(int userid){m_receiver=userid;}
    
    /**
     * @brief 设置快件ID
     * @param id 快件ID
     */
    void setPackageId(int id){m_packageId=id;}
    
    /**
     * @brief 设置位置ID
     * @param locationId 存储位置ID
     */
    void setLocationId(int locationId){m_locationId=locationId;}
    
    /**
     * @brief 设置快件状态
     * @param newStatus 新的快件状态
     * @details 状态变更时触发信号通知（QObject版本）
     */
    void setStatus(Status newStatus);
    
    /**
     * @brief 设置货架位置编码
     * @param locationCode 货架位置编码
     * @details 设置快件在货架上的具体位置编码
     */
    void setLocationCode(const QString &locationCode);
    
    /**
     * @brief 设置快件类型
     * @param type 快件类型
     * @details 类型变更时触发信号通知（QObject版本）
     */
    void setType(const QString &type);
    
    /**
     * @brief 设置取件码
     * @param code 取件码
     * @details 直接设置取件码，通常用于从数据库加载
     */
    void setPickupCode(const QString &code) { m_pickupCode = code; }
    
    /**
     * @brief 设置快递公司
     * @param company 快递公司枚举值
     */
    void setCourierCompany(CourierCompany company) { m_courierCompany = company; }
    
    // ==================== 业务方法 ====================
    
    /**
     * @brief 生成取件码
     * @return 生成的6位数字取件码
     * @details 智能生成唯一的6位数字取件码，确保在数据库中不重复
     * 
     * 生成策略：
     * 1. 前10次尝试：时间组件(2位) + 随机数(4位)
     * 2. 后10次尝试：纯随机6位数字
     * 3. 失败备用方案：时间戳后6位
     * 
     * 安全特性：
     * - 检查数据库唯一性
     * - 最多尝试20次生成
     * - 确保6位数字格式
     * - 避免重复和冲突
     */
    QString generatePickupCode();
    
    // ==================== 静态工具方法 ====================
    
    /**
     * @brief 快递公司枚举转中文字符串
     * @param company 快递公司枚举值
     * @return 快递公司中文名称
     * @details 将枚举值转换为用户友好的中文显示
     */
    static QString courierCompanyToString(CourierCompany company);
    
    /**
     * @brief 中文字符串转快递公司枚举
     * @param companyStr 快递公司中文名称
     * @return 对应的快递公司枚举值
     * @details 将用户输入的中文名称转换为系统内部枚举值
     */
    static CourierCompany stringToCourierCompany(const QString &companyStr);
    
    /**
     * @brief 快递公司枚举转英文代码
     * @param company 快递公司枚举值
     * @return 快递公司英文代码（如：YTO、SF、ZTO）
     * @details 用于生成快递单号前缀和系统标识
     */
    static QString courierCompanyToCode(CourierCompany company);

/*signals:
    void statusChanged(Status oldStatus, Status newStatus);
    void locationCodeChanged();
    void trackingNoChanged();
    void typeChanged();*/
    
private:
    int m_packageId=-1;                         ///< 快件ID，-1表示未设置
    QString m_trackingNo;                       ///< 快递单号
    Status m_status=ReadyForPick;               ///< 当前状态，默认为待取件
    QString m_locationCode;                     ///< 货架编码
    int m_locationId=-1;                        ///< 货架位置ID
    int m_receiver;                             ///< 收件人用户ID
    int m_sender;                               ///< 寄件人用户ID
    QDateTime m_createdAt;                      ///< 创建时间
    QString m_pickupCode;                       ///< 取件码
    QString m_type;                             ///< 类型
    float m_weight;                             ///< 重量（千克）
    CourierCompany m_courierCompany = YTO;      ///< 快递公司，默认为圆通
};

#endif // PACKAGE_H
