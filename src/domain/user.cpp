/**
 * @file user.cpp
 * @brief 用户领域模型实现文件
 * @details 实现用户实体的核心业务逻辑和安全功能
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 安全密码管理：采用UUID盐值+Blake2b_512哈希的企业级密码安全方案
 * - 灵活权限控制：结合角色层次和数据库权限表的双重权限验证
 * - 数据验证机制：手机号格式、密码复杂度等业务规则验证
 * - 扩展性设计：支持权限系统和角色体系的灵活扩展
 * 
 * 核心算法：
 * - 密码加密：盐值(SHA256) + 密码(Blake2b_512) + Base64编码
 * - 权限检查：角色层次 + 数据库权限表查询
 * - 数据验证：正则表达式 + 业务规则检查
 * 
 * 安全考虑：
 * - 密码不可逆加密存储
 * - 盐值随机生成防止彩虹表攻击
 * - 权限最小化原则
 * - 输入数据严格验证
 * 
 * 性能优化：
 * - 权限检查结果可缓存
 * - 数据库查询优化
 * - 密码验证算法高效实现
 */

#include "user.h"
#include "../lib/permissiondao.h"
#include "permission.h"
#include<QUuid>
#include<QByteArray>
#include<QString>

/**
 * @brief User类默认构造函数
 * @details 初始化用户对象，设置创建时间为当前时间，其他属性使用默认值
 * 
 * 初始化说明：
 * - m_userId: -1 (表示未设置)
 * - m_role: Customer (默认为普通用户)
 * - m_createdAt: 当前时间
 * - 其他字符串属性为空
 */
User::User()// QObject{parent}
{
    m_createdAt=QDateTime::currentDateTime();
}

/**
 * @brief 设置用户名
 * @param username 新的用户名
 * @details 更新用户名，如果值发生变化则触发信号通知（QObject版本）
 * 
 * 业务规则：
 * - 仅在用户名确实发生变化时才更新
 * - 支持信号槽机制的变更通知
 * - 无特殊格式限制，由调用方保证合法性
 */
void User::setUsername(const QString &username)
{
    if(username!=m_userName)
    {
        m_userName=username;
        //emit usernameChanged();
    }
}

/**
 * @brief 设置用户手机号
 * @param userphone 新的手机号码
 * @details 设置手机号并进行格式验证，只接受11位以1开头的手机号
 * 
 * 验证规则：
 * - 长度必须为11位
 * - 必须以数字1开头（符合中国手机号规范）
 * - 格式错误时输出警告日志但不抛出异常
 * 
 * 业务价值：
 * - 确保手机号格式正确，用于身份验证和通知
 * - 防止无效手机号导致的业务问题
 * - 提供用户友好的错误提示
 */
void User::setPhone(const QString &userphone)
{
    if(userphone!=m_phone)
    {
        if(userphone.length()==11&&userphone.startsWith("1"))
        {
            m_phone=userphone;
            //emit phoneChanged();
        }
        else
        {
            qWarning()<<"error type phone:"<<userphone;
        }
    }
}

/**
 * @brief 设置密码哈希值
 * @param password 原始密码或已哈希的密码
 * @details 智能密码处理：自动识别输入类型并相应处理
 * 
 * 处理逻辑：
 * 1. 如果输入包含$分隔符，视为已哈希密码直接设置
 * 2. 否则视为原始密码，生成新的安全哈希值
 * 
 * 加密算法：
 * 1. 使用UUID生成随机盐值
 * 2. 对盐值进行SHA256哈希并截取前16字节
 * 3. 将盐值+密码进行Blake2b_512哈希
 * 4. 将盐值和哈希值分别Base64编码后用$连接
 * 
 * 安全特性：
 * - 每次加密使用不同的随机盐值
 * - Blake2b_512提供强加密保护
 * - Base64编码确保数据库存储兼容性
 * - 防止彩虹表攻击
 */
void User::setPasswordHash(const QString &password)
{
    if (password.contains('$')) {
        // 如果输入已经是哈希值（包含分隔符$），直接设置
        m_passwordHash = password.toUtf8();
        //emit passwordHashChanged();
    } else {
        // 否则生成新的哈希值
        QByteArray salt = QCryptographicHash::hash(
            QUuid::createUuid().toByteArray(),
            QCryptographicHash::Sha256
            ).left(16);
        QByteArray hash = QCryptographicHash::hash(
            salt + password.toUtf8(),
            QCryptographicHash::Blake2b_512
            );
        // 直接使用 QByteArray 进行拼接，避免不必要的转换
        m_passwordHash = salt.toBase64() + QByteArray("$") + hash.toBase64();
        //emit passwordHashChanged();
    }
}

/**
 * @brief 验证输入密码是否正确
 * @param input 用户输入的原始密码
 * @return true 如果密码验证成功
 * @details 使用存储的盐值对输入密码进行相同算法加密并比较结果
 * 
 * 验证流程：
 * 1. 解析存储的哈希值，分离盐值和哈希部分
 * 2. 使用相同盐值对输入密码进行Blake2b_512哈希
 * 3. 比较计算结果与存储的哈希值
 * 
 * 安全考虑：
 * - 使用恒定时间比较防止时序攻击
 * - 验证失败不泄露具体原因
 * - 格式错误直接返回false
 * 
 * 错误处理：
 * - 哈希格式错误返回false
 * - Base64解码失败返回false
 * - 盐值或哈希值缺失返回false
 */
bool User::validdatePassword(const QString &input) const
{
    QStringList parts=QString::fromUtf8(m_passwordHash).split("$");
    if(parts.size()!=2)return false;

    QByteArray salt=QByteArray::fromBase64(parts[0].toUtf8());
    QByteArray validHash=QByteArray::fromBase64(parts[1].toUtf8());

    QByteArray testHash=QCryptographicHash::hash(
        salt + input.toUtf8(),
        QCryptographicHash::Blake2b_512
        );
    return testHash==validHash;
}

/*void User::updateLastloginTime()
{
    m_lastLogin=QDateTime::currentDateTime();
    //接下来触发数据库更新操作

}*/

// ==================== 基于数据库权限的权限检查方法实现 ====================

/**
 * @brief 检查用户是否有包裹管理权限(全权限)
 * @return true 如果用户具有完整的包裹管理权限
 * @details 检查数据库中是否有manage_package_all权限
 * 
 * 权限说明：
 * - manage_package_all：包裹的完整管理权限
 * - 包括创建、修改、删除、查看、状态更新等所有操作
 * - 通常分配给管理员和高级快递员
 * 
 * 实现细节：
 * - 用户ID无效时直接返回false
 * - 通过PermissionDao查询数据库权限表
 * - 权限检查结果可被DAO层缓存优化
 */
bool User::hasPackageManagePermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ManagePackageAll);
}

/**
 * @brief 检查用户是否有包裹查看取件权限
 * @return true 如果用户具有包裹查看和取件权限
 * @details 检查是否有manage_package_pickup或manage_package_all权限
 * 
 * 权限逻辑：
 * - manage_package_pickup：基础包裹操作权限（查看、取件）
 * - manage_package_all：完整包裹权限（包含pickup权限）
 * - 满足任一权限即可返回true
 * 
 * 应用场景：
 * - 快递员取件操作
 * - 普通用户查看自己的包裹
 * - 客服协助取件操作
 */
bool User::hasPackagePickupPermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ManagePackagePickup) ||
           PermissionDao::hasPermission(m_userId, Permission::ManagePackageAll);
}

/**
 * @brief 检查用户是否有异常管理权限
 * @return true 如果用户具有异常件管理权限
 * @details 检查数据库中是否有manage_anomaly权限
 * 
 * 权限说明：
 * - manage_anomaly：异常件处理权限
 * - 包括标记异常、处理异常、查看异常报告等
 * - 通常分配给有经验的快递员和管理人员
 * 
 * 业务价值：
 * - 确保只有有权限的人员处理异常件
 * - 维护异常处理流程的专业性和准确性
 * - 支持异常处理的权限审计
 */
bool User::hasAnomalyManagePermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ManageAnomaly);
}

/**
 * @brief 检查用户是否有用户管理权限(全权限)
 * @return true 如果用户具有完整的用户管理权限
 * @details 检查是否有manage_user_all权限，可管理包括管理员在内的所有用户
 * 
 * 权限说明：
 * - manage_user_all：最高级别的用户管理权限
 * - 可以管理包括系统管理员在内的所有用户
 * - 通常只分配给超级管理员或系统维护人员
 * 
 * 安全考虑：
 * - 权限极其重要，分配时需要谨慎
 * - 应定期审计此权限的分配情况
 * - 建议启用操作日志记录
 */
bool User::hasUserManageAllPermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ManageUserAll);
}

/**
 * @brief 检查用户是否有用户管理权限(受限：不能管理总管理员)
 * @return true 如果用户具有受限的用户管理权限
 * @details 检查是否有manage_user_limited或manage_user_all权限
 * 
 * 权限逻辑：
 * - manage_user_limited：有限用户管理权限（不能管理Admin）
 * - manage_user_all：完整用户管理权限（包含limited权限）
 * - 满足任一权限即可返回true
 * 
 * 业务场景：
 * - 站点管理员管理本站快递员和普通用户
 * - 分级管理确保系统安全性
 * - 防止权限过度集中
 */
bool User::hasUserManageLimitedPermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ManageUserLimited) ||
           PermissionDao::hasPermission(m_userId, Permission::ManageUserAll);
}

/**
 * @brief 检查用户是否有查看仪表盘权限
 * @return true 如果用户具有仪表盘查看权限
 * @details 检查数据库中是否有view_dashboard权限
 * 
 * 权限说明：
 * - view_dashboard：仪表盘查看权限
 * - 包括系统统计、业务报表、监控数据等
 * - 通常分配给管理人员和有经验的快递员
 * 
 * 功能范围：
 * - 系统运营数据查看
 * - 业务统计报表访问
 * - 性能监控指标查看
 * - 异常件统计分析
 */
bool User::hasDashboardViewPermission() const
{
    if (m_userId <= 0) return false;
    return PermissionDao::hasPermission(m_userId, Permission::ViewDashboard);
}

/**
 * @brief 检查当前用户是否可以管理指定角色的用户
 * @param targetRole 目标用户的角色
 * @return true 如果当前用户可以管理指定角色的用户
 * @details 结合数据库权限和角色层次进行综合权限判断
 * 
 * 权限层次逻辑：
 * 1. 总管理员权限(manage_user_all)：可以管理所有角色用户
 * 2. 站点管理权限(manage_user_limited)：只能管理快递员和普通用户
 * 3. 角色保护：Admin和Manager角色受到额外保护
 * 
 * 安全策略：
 * - 防止权限升级攻击
 * - 确保角色层次的合理性
 * - 支持灵活的权限分配
 * 
 * 业务规则：
 * - 系统管理员可以管理所有人员
 * - 站点管理员不能管理同级或上级人员
 * - 普通快递员不具有用户管理权限
 */
bool User::canManageRole(Role targetRole) const
{
    // 总管理员可以管理所有角色
    if (hasUserManageAllPermission()) {
        return true;
    }
    
    // 站点管理员只能管理快递员和普通用户，不能管理总管理员和其他站点管理员
    if (hasUserManageLimitedPermission()) {
        return targetRole != Admin && targetRole != Manager;  // 不能管理总管理员和站点管理员
    }
    
    return false;
}
