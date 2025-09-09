/**
 * @file packageservice.h
 * @brief 快件服务头文件
 * @details 定义快件管理的核心业务逻辑服务类
 * @author
 * @date
 * @version
 * 
 * 设计理念：
 * - 业务中心：快件生命周期的完整管理，从创建到取件的全流程控制
 * - 智能分配：自动化货位分配和释放，确保存储空间的高效利用
 * - 安全取件：多层次的取件验证机制，保障快件安全
 * - 多公司支持：统一管理圆通、顺丰、中通等多家快递公司业务
 * 
 * 核心功能：
 * - 快件创建：支持按快递公司创建快件，自动生成单号和取件码
 * - 状态管理：快件状态的全生命周期跟踪和更新
 * - 智能搜索：多维度快件搜索和筛选功能
 * - 取件服务：安全的取件码验证和快速取件功能
 * - 权限控制：基于用户角色的快件访问权限管理
 * - 编码规则：灵活的快件单号生成规则系统
 * 
 * 业务流程：
 * 1. 快件入库：创建快件 -> 分配货位 -> 生成取件码 -> 通知用户
 * 2. 快件查询：权限验证 -> 条件筛选 -> 结果展示
 * 3. 快件取件：取件码验证 -> 权限检查 -> 状态更新 -> 释放货位
 * 4. 快件异常：异常标记 -> 处理跟踪 -> 状态恢复
 * 
 * 支持的快递公司：
 * - 圆通速递（YTO）：编码前缀YTO，适用于大众快件
 * - 顺丰速运（SF）：编码前缀SF，适用于高端快件
 * - 中通快递（ZTO）：编码前缀ZTO，适用于电商快件
 * 
 * 依赖关系：
 * - PackageDao：快件数据访问层
 * - ShelfDao：货架和位置管理
 * - AnomalyDao：异常记录管理
 * - CodeRuleDao：编码规则管理
 * - User：用户权限验证
 * 
 * 使用示例：
 * ```cpp
 * PackageService service;
 * // 创建圆通快件
 * Package pkg = service.createPackageByCompany(newPackage, "圆通");
 * // 快速取件
 * QString result = service.quickPickupByCode("123456", currentUser, trackingNo);
 * // 搜索快件
 * auto packages = service.searchPackages(user, "", Package::ReadyForPick, "", "全部");
 * ```
 */

#ifndef PACKAGESERVICE_H
#define PACKAGESERVICE_H
//
#include <QString>
#include <QList>
#include <QHash>
#include <memory>
#include "packagedao.h"
#include "shelfdao.h"
#include "anomalydao.h"
#include "package.h"

/**
 * @brief 快件服务类
 * @details 提供快件管理的核心业务逻辑，是快递管理系统的核心服务组件
 * 
 * 主要职责：
 * 1. 快件生命周期管理：创建、更新、删除、查询
 * 2. 智能货位分配：自动分配和释放存储位置
 * 3. 取件服务：安全的取件验证和状态更新
 * 4. 权限控制：基于角色的快件访问控制
 * 5. 搜索服务：多维度的快件搜索和筛选
 * 6. 编码管理：灵活的快件单号生成规则
 * 
 * 设计特点：
 * - 事务安全：关键操作保证数据一致性
 * - 智能分配：自动化的货位管理
 * - 多公司支持：统一处理不同快递公司业务
 * - 权限分离：不同角色有不同的操作权限
 * - 异常安全：完善的错误处理和回滚机制
 * 
 * 状态流转：
 * 待处理(Pending) -> 待取件(ReadyForPick) -> 已取件(Collected)
 *                 -> 异常件(Anomaly) -> 已处理(Resolved)
 */
class PackageService {
public:
    PackageService() = default;  ///< 默认构造函数
    ~PackageService() = default; ///< 默认析构函数

    /**
     * @brief 根据快递公司创建新快件
     * @param package 快件基本信息（收件人、类型等）
     * @param companyName 快递公司名称 ("圆通", "顺丰", "中通")，默认为"圆通"
     * @return 创建成功返回完整的Package对象，失败返回空Package
     * 
     * 实现流程：
     * 1. 根据公司名称生成对应格式的快件单号
     * 2. 设置快递公司属性和生成取件码
     * 3. 自动分配可用的货位位置
     * 4. 保存快件信息到数据库
     * 5. 失败时自动释放已分配的资源
     * 
     * 注意事项：
     * - 如果货位分配失败，整个创建过程将失败
     * - 快件单号必须唯一，系统会自动检查重复
     * - 创建失败时会自动回滚已分配的货位
     */
    Package createPackageByCompany(const Package& package, const QString& companyName = "圆通");

    /**
     * @brief 更新快件状态
     * @param trackingNo 快件单号
     * @param newStatus 新状态
     * @return 更新是否成功
     * 
     * 状态管理：
     * - 已取件状态时自动释放货位
     * - 状态变更会记录时间戳
     * - 异常状态需要额外的处理流程
     */
    bool updateStatus(const QString& trackingNo, Package::Status newStatus);

    /**
     * @brief 删除快件
     * @param trackingNo 快件单号
     * @return 删除是否成功
     * 
     * 删除流程：
     * 1. 查找快件记录获取package_id
     * 2. 删除相关的异常记录（如果存在）
     * 3. 删除快件记录（自动释放货位）
     * 4. 确保数据一致性和完整性
     */
    bool deletePackage(const QString& trackingNo);

    /**
     * @brief 根据单号查询快件
     * @param trackingNo 快件单号
     * @return 快件信息的智能指针，不存在时返回nullptr
     */
    std::shared_ptr<Package> findByTrackingNo(const QString& trackingNo);

    /**
     * @brief 获取待取件的包裹列表
     * @return 状态为待取件的包裹列表
     * @details 返回所有状态为ReadyForPick的快件
     */
    QList<Package> getPendingPackages();

    /**
     * @brief 根据用户角色获取包裹
     * @param currentUser 当前用户
     * @return 用户有权限查看的包裹列表
     * 
     * 权限规则：
     * - Admin/Manager/Courier：可查看所有包裹
     * - Customer：只能查看自己收到的包裹
     * - 未登录用户：返回空列表
     */
    QList<Package> getPackagesByUserRole(std::shared_ptr<User> currentUser);

    /**
     * @brief 根据用户角色和快递公司筛选获取包裹
     * @param currentUser 当前用户
     * @param companyFilter 快递公司筛选条件
     * @return 筛选后的包裹列表
     */
    QList<Package> getPackagesByUserRoleAndCompany(std::shared_ptr<User> currentUser, const QString& companyFilter);

    /**
     * @brief 验证取件码
     * @param trackingNo 快件单号
     * @param pickupCode 取件码
     * @return 验证是否通过
     */
    bool validatePickupCode(const QString& trackingNo, const QString& pickupCode);

    /**
     * @brief 快速取件功能 - 通过取件码取件
     * @param pickupCode 取件码
     * @param currentUser 当前用户
     * @param trackingNo 输出参数，返回找到的快件单号
     * @return 取件结果信息，空字符串表示成功，否则返回错误信息
     * 
     * 取件流程：
     * 1. 验证取件码有效性
     * 2. 检查快件状态是否可取
     * 3. 验证用户取件权限
     * 4. 更新快件状态为已取件
     * 5. 自动释放货位空间
     * 
     * 安全机制：
     * - 只有状态为待取件的快件才能被取走
     * - 普通用户只能取自己的快件
     * - 管理员和快递员可以代为取件
     */
    QString quickPickupByCode(const QString& pickupCode, std::shared_ptr<User> currentUser, QString& trackingNo);

    /**
     * @brief 通过取件码查找快件
     * @param pickupCode 取件码
     * @return 快件对象的智能指针，未找到时返回nullptr
     */
    std::shared_ptr<Package> findByPickupCode(const QString& pickupCode);

    /**
     * @brief 验证用户是否可以取该快件
     * @param package 快件对象
     * @param currentUser 当前用户
     * @return 是否有权限取件
     * 
     * 权限验证：
     * - 管理员、站点管理、快递员：可以取任何快件
     * - 普通用户：只能取自己的快件
     */
    bool canUserPickupPackage(const Package& package, std::shared_ptr<User> currentUser);

    /**
     * @brief 根据编码规则生成快件单号
     * @return 生成的快件单号
     * @details 使用系统中激活的编码规则生成单号，支持时间戳和序号模式
     */
    QString generateTrackingNumber();

    /**
     * @brief 根据快递公司生成快件单号
     * @param companyName 快递公司名称 ("圆通", "顺丰", "中通")
     * @return 生成的快件单号
     * 
     * 编码规则：
     * - 圆通：YTO{YYYYMMDD}{NNNN}
     * - 顺丰：SF{YYYYMMDD}{NNNN}
     * - 中通：ZTO{YYYYMMDD}{NNNN}
     */
    QString generateTrackingNumberByCompany(const QString& companyName);

    /**
     * @brief 搜索包裹（支持快递单号、状态和类型筛选）
     * @param currentUser 当前用户
     * @param trackingNo 快递单号（可为空，为空时不按单号筛选）
     * @param status 状态筛选（可选，-1表示不筛选）
     * @param type 类型筛选（可为空，空字符串表示不筛选）
     * @param companyFilter 快递公司筛选
     * @return 筛选后的包裹列表
     * 
     * 搜索特性：
     * - 支持单号的模糊匹配
     * - 多条件组合筛选
     * - 权限控制：只返回用户有权限查看的快件
     * - 高性能：精确查询时直接使用索引
     */
    QList<Package> searchPackages(std::shared_ptr<User> currentUser, 
                                 const QString& trackingNo = QString(),
                                 int status = -1,
                                 const QString& type = QString(),
                                 const QString& companyFilter = "全部");

    /**
     * @brief 将用户角色ID转换为中文字符串
     * @param roleId 用户角色枚举值
     * @return 角色对应的中文字符串
     */
    QString roleIdToString(User::Role roleId);

    /**
     * @brief 将用户角色ID转换为英文字符串
     * @param roleId 用户角色枚举值
     * @return 角色对应的英文字符串
     */
    QString roleIdToEnglishString(User::Role roleId);
    
private:
    /**
     * @brief 生成取件码
     * @param package 快件对象
     * @return 生成的取件码
     * @details 委托给Package类的内置方法生成取件码
     */
    QString generatePickupCode(Package& package);
};

#endif // PACKAGESERVICE_H 
