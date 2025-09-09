/**
 * @file permission.cpp
 * @brief 权限领域模型实现文件
 * @details 实现权限管理的核心业务逻辑和转换功能
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 权限类型转换：提供枚举与字符串之间的双向转换服务
 * - 默认权限策略：采用最小权限原则确保系统安全
 * - 标准化映射：统一的权限代码和描述映射机制
 * - 容错处理：未知权限的安全降级处理
 * 
 * 核心功能：
 * - 权限初始化：安全的默认权限设置
 * - 类型转换：高效的枚举与字符串转换算法
 * - 权限映射：完整的权限代码与描述映射表
 * - 安全保障：未知权限的安全处理机制
 * 
 * 安全考虑：
 * - 最小权限原则：默认分配最低权限
 * - 安全降级：未知权限自动降级到安全级别
 * - 类型安全：严格的枚举类型管理
 * - 一致性保证：权限代码与类型的映射一致性
 * 
 * 扩展性：
 * - 便于新增权限类型
 * - 支持权限描述的本地化
 * - 可配置的权限映射关系
 * - 向后兼容的权限代码体系
 */

#include "permission.h"

/**
 * @brief Permission类默认构造函数
 * @details 初始化权限对象，设置安全的默认值
 * 
 * 初始化策略：
 * - m_permId: -1 (表示未分配权限ID)
 * - m_type: ManagePackagePickup (默认最低权限级别)
 * - m_permCode: 空字符串 (等待设置权限代码)
 * 
 * 安全原则：
 * - 采用最小权限原则，默认分配最低级别权限
 * - 确保新建权限对象不会意外获得高级权限
 * - 明确的初始状态便于后续权限验证和管理
 */
Permission::Permission()
    : m_permId(-1)
    , m_type(ManagePackagePickup)
{
}

/**
 * @brief 权限类型转换为中文字符串
 * @param type 权限类型枚举值
 * @return 对应的中文权限名称
 * @details 将权限类型枚举转换为用户友好的中文描述文本
 * 
 * 权限映射表：
 * - ManagePackageAll -> "包裹管理"：完整包裹管理权限
 * - ManagePackagePickup -> "包裹查看取件"：基础包裹操作权限
 * - ManageAnomaly -> "异常管理"：异常件处理权限
 * - ManageUserAll -> "用户管理"：完整用户管理权限
 * - ManageUserLimited -> "用户管理(限制)"：受限用户管理权限
 * - ViewDashboard -> "查看仪表盘"：仪表盘查看权限
 * - 默认 -> "未知权限"：容错处理标识
 */
QString Permission::typeToString(Type type)
{
    switch (type) {
        case ManagePackageAll:
            return "包裹管理";
        case ManagePackagePickup:
            return "包裹查看取件";
        case ManageAnomaly:
            return "异常管理";
        case ManageUserAll:
            return "用户管理";
        case ManageUserLimited:
            return "用户管理(限制)";
        case ViewDashboard:
            return "查看仪表盘";
        default:
            return "未知权限";
    }
}

/**
 * @brief 权限代码字符串转换为权限类型枚举
 * @param permCode 权限代码字符串
 * @return 对应的权限类型枚举值
 * @details 将数据库存储的权限代码转换为系统内部枚举类型
 * 
 * 权限代码映射表：
 * - "manage_package_all" -> ManagePackageAll：完整包裹管理权限
 * - "manage_package_pickup" -> ManagePackagePickup：基础包裹操作权限
 * - "manage_anomaly" -> ManageAnomaly：异常件管理权限
 * - "manage_user_all" -> ManageUserAll：完整用户管理权限
 * - "manage_user_limited" -> ManageUserLimited：受限用户管理权限
 * - "view_dashboard" -> ViewDashboard：仪表盘查看权限
 * - 其他/未知 -> ManagePackagePickup：默认最低权限（安全降级）
 * 
 * 安全策略：
 * - 未知权限代码自动降级到最低权限级别
 * - 防止权限配置错误导致的安全问题
 * - 支持系统的向后兼容和升级
 */
Permission::Type Permission::stringToType(const QString& permCode)
{
    if (permCode == "manage_package_all") {
        return ManagePackageAll;
    } else if (permCode == "manage_package_pickup") {
        return ManagePackagePickup;
    } else if (permCode == "manage_anomaly") {
        return ManageAnomaly;
    } else if (permCode == "manage_user_all") {
        return ManageUserAll;
    } else if (permCode == "manage_user_limited") {
        return ManageUserLimited;
    } else if (permCode == "view_dashboard") {
        return ViewDashboard;
    } else {
        return ManagePackagePickup; // 默认最低权限
    }
} 
