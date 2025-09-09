/**
 * @file permission.h
 * @brief 权限领域模型头文件
 * @details 定义快递管理系统的权限体系和访问控制模型
 * @author
 * @date
 * @version
 * 
 * 领域特色：
 * - 细粒度权限控制：支持功能级别的精确权限管理
 * - 分级权限体系：区分全权限和受限权限的层次管理
 * - 代码化权限：使用标准化的权限代码便于系统集成
 * - 类型安全：使用枚举确保权限类型的准确性和一致性
 * 
 * 设计理念：
 * - 最小权限原则：每个用户只获得必要的权限
 * - 权限分离：不同功能模块的权限独立管理
 * - 扩展友好：便于新增权限类型和访问控制规则
 * - 系统集成：提供标准化的权限标识和转换机制
 * 
 * 核心功能：
 * - 权限类型定义：标准化的权限分类体系
 * - 权限代码管理：字符串形式的权限标识符
 * - 类型转换：枚举与字符串之间的双向转换
 * - 权限描述：用户友好的权限名称和说明
 */

#ifndef PERMISSION_H
#define PERMISSION_H

#include <QString>

/**
 * @brief 权限领域模型类
 * @details 快递管理系统中权限信息的完整业务模型
 * 
 * 职责范围：
 * - 权限信息管理：权限ID、代码、类型等基本属性
 * - 权限类型定义：标准化的权限分类和层次体系
 * - 权限转换服务：枚举与字符串之间的转换功能
 * - 权限描述提供：用户友好的权限名称和说明
 * 
 * 权限体系：
 * - 包裹管理权限：全权限和受限权限的分级管理
 * - 用户管理权限：全权限和受限权限的分级管理
 * - 异常管理权限：异常件处理的专门权限
 * - 仪表盘权限：系统监控和统计的查看权限
 * 
 * 设计特点：
 * - 类型安全：使用枚举避免权限代码错误
 * - 扩展性好：便于新增权限类型和管理规则
 * - 集成友好：提供标准化的权限标识机制
 * - 用户友好：提供中文权限名称便于理解
 */
class Permission
{
public:
    /**
     * @brief 权限类型枚举
     * @details 定义系统中所有支持的权限类型，对应数据库中的权限代码
     */
    enum Type {
        ManagePackageAll = 1,       ///< 包裹管理(全权限)：包裹的完整管理权限，包括创建、修改、删除、查看、状态更新等
        ManagePackagePickup = 2,    ///< 包裹管理(仅限取件和查看详细)：基础包裹操作权限，仅可查看和取件
        ManageAnomaly = 3,          ///< 异常管理：异常件的标记、处理、查看和管理权限
        ManageUserAll = 4,          ///< 用户管理(all用户)：最高级别用户管理权限，可管理包括管理员在内的所有用户
        ManageUserLimited = 5,      ///< 用户管理(除了总管理员)：受限用户管理权限，不能管理总管理员和同级管理员
        ViewDashboard = 6           ///< 查看仪表盘：系统统计、监控数据、报表的查看权限
    };

    /**
     * @brief 默认构造函数
     * @details 初始化权限对象，设置默认权限类型为最低权限
     */
    Permission();
    
    /**
     * @brief 默认析构函数
     */
    ~Permission() = default;

    // ==================== Getter方法 ====================
    
    /**
     * @brief 获取权限ID
     * @return 权限的唯一标识ID
     */
    int permId() const { return m_permId; }
    
    /**
     * @brief 获取权限代码
     * @return 权限的字符串代码标识
     */
    QString permCode() const { return m_permCode; }
    
    /**
     * @brief 获取权限类型
     * @return 权限类型枚举值
     */
    Type type() const { return m_type; }

    // ==================== Setter方法 ====================
    
    /**
     * @brief 设置权限ID
     * @param permId 权限ID
     */
    void setPermId(int permId) { m_permId = permId; }
    
    /**
     * @brief 设置权限代码
     * @param permCode 权限代码字符串
     */
    void setPermCode(const QString& permCode) { m_permCode = permCode; }
    
    /**
     * @brief 设置权限类型
     * @param type 权限类型枚举值
     */
    void setType(Type type) { m_type = type; }

    // ==================== 静态工具方法 ====================
    
    /**
     * @brief 权限类型转换为中文字符串
     * @param type 权限类型枚举值
     * @return 对应的中文权限名称
     * @details 将权限类型枚举转换为用户友好的中文描述
     * 
     * 类型映射：
     * - ManagePackageAll -> "包裹管理"：完整的包裹管理权限
     * - ManagePackagePickup -> "包裹查看取件"：基础的包裹操作权限
     * - ManageAnomaly -> "异常管理"：异常件处理权限
     * - ManageUserAll -> "用户管理"：完整的用户管理权限
     * - ManageUserLimited -> "用户管理(限制)"：受限的用户管理权限
     * - ViewDashboard -> "查看仪表盘"：仪表盘查看权限
     * 
     * 应用场景：
     * - 用户界面权限显示
     * - 权限说明和帮助文档
     * - 权限审计和报表生成
     */
    static QString typeToString(Type type);

    /**
     * @brief 权限代码字符串转换为权限类型
     * @param permCode 权限代码字符串
     * @return 对应的权限类型枚举值
     * @details 将数据库存储的权限代码转换为系统内部的枚举类型
     * 
     * 代码映射：
     * - "manage_package_all" -> ManagePackageAll
     * - "manage_package_pickup" -> ManagePackagePickup
     * - "manage_anomaly" -> ManageAnomaly
     * - "manage_user_all" -> ManageUserAll
     * - "manage_user_limited" -> ManageUserLimited
     * - "view_dashboard" -> ViewDashboard
     * - 其他/未知 -> ManagePackagePickup（默认最低权限）
     * 
     * 容错处理：
     * - 未知权限代码返回最低权限
     * - 确保系统安全的权限分配
     * - 支持权限系统的向后兼容
     */
    static Type stringToType(const QString& permCode);

private:
    int m_permId;           ///< 权限ID，数据库中的唯一标识
    QString m_permCode;     ///< 权限代码，数据库中的字符串标识
    Type m_type;            ///< 权限类型，系统内部的枚举标识
};

#endif // PERMISSION_H 
