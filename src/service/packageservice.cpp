/**
 * @file packageservice.cpp
 * @brief 快件服务实现文件
 * @details 实现快件管理的核心业务逻辑
 * @author
 * @date
 * @version
 * 
 * 实现特色：
 * - 事务安全：关键操作确保数据一致性，失败时自动回滚
 * - 智能分配：自动化货位分配和释放，优化存储空间利用
 * - 多公司支持：统一处理圆通、顺丰、中通等快递公司业务
 * - 权限控制：严格的基于角色的访问控制机制
 * - 异常处理：完善的错误处理和异常恢复机制
 * 
 * 核心实现：
 * - 快件创建：生成单号 -> 分配货位 -> 创建记录 -> 异常回滚
 * - 状态管理：状态更新 -> 货位操作 -> 日志记录
 * - 取件流程：权限验证 -> 状态检查 -> 更新记录 -> 释放资源
 * - 搜索服务：权限过滤 -> 条件筛选 -> 结果排序
 * - 编码管理：规则解析 -> 模式替换 -> 唯一性检查
 * 
 * 性能优化：
 * - 精确查询：单号查询直接使用索引
 * - 批量操作：减少数据库交互次数
 * - 智能缓存：规则模式的临时缓存
 * - 条件优化：多条件查询的执行优化
 * 
 * 安全机制：
 * - 权限验证：每个操作都进行用户权限检查
 * - 数据完整性：关联数据的一致性维护
 * - 异常安全：操作失败时的资源清理
 * - 防重复：单号和取件码的唯一性保证
 */

#include "packageservice.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QRegularExpression>
#include"coderuledao.h"
/*注释掉的原始createPackage方法，保留作为参考
Package PackageService::createPackage(const Package& package) {
    // 生成取件码
    Package newPackage = package;

    // 如果没有提供trackingNo，则自动生成
    if (newPackage.trackingNo().isEmpty()) {
        QString trackingNo = generateTrackingNumber();
        newPackage.setTrackingNo(trackingNo);
    }
    
    // 根据trackingNo设置快递公司属性
    if (newPackage.trackingNo().startsWith("YTO")) {
        newPackage.setCourierCompany(Package::YTO);
    } else if (newPackage.trackingNo().startsWith("SF")) {
        newPackage.setCourierCompany(Package::SF);
    } else if (newPackage.trackingNo().startsWith("ZTO")) {
        newPackage.setCourierCompany(Package::ZTO);
    }
    
    QString pickupCode = generatePickupCode(newPackage);
    newPackage.setPickupCode(pickupCode);

    qDebug() << "=== PackageService::createPackage 开始分配位置 ===";
    qDebug() << "包裹追踪号:" << newPackage.trackingNo();

    // 通过ShelfDao自动分配位置
    auto locationIdOpt = ShelfDao::assignAvailableLocation();
    if (!locationIdOpt.has_value()) {
        qWarning() << "无法分配位置给快件:" << newPackage.trackingNo();
        return Package();
    }

    qDebug() << "成功分配位置ID:" << locationIdOpt.value();
    // 设置locationId到Package对象中
    newPackage.setLocationId(locationIdOpt.value());
    
    qDebug() << "=== PackageService::createPackage 开始创建包裹 ===";
    // 创建快件
    QString trackingNo = PackageDao::createPackage(newPackage);
    if (trackingNo.isEmpty()) {
        qWarning() << "创建快件失败:" << newPackage.trackingNo();
        return Package();
    }

    qDebug() << "快件创建成功:" << trackingNo;
    qDebug() << "=== PackageService::createPackage 完成 ===";
    return newPackage;
}
*/

/**
 * @brief 根据快递公司创建新快件
 * @param package 快件基本信息
 * @param companyName 快递公司名称
 * @return 创建成功的Package对象，失败时返回空Package
 * 
 * 实现流程：
 * 1. 根据公司名称生成符合格式的快件单号
 * 2. 设置快递公司属性和生成安全的取件码
 * 3. 检查并分配可用的存储位置
 * 4. 将完整信息保存到数据库
 * 5. 失败时执行资源回滚和清理
 * 
 * 容错机制：
 * - 单号生成失败：使用默认规则重试
 * - 货位分配失败：返回错误，不创建记录
 * - 数据库创建失败：自动释放已分配货位
 * - 异常处理：完整的错误日志记录
 */
Package PackageService::createPackageByCompany(const Package& package, const QString& companyName) {
    qDebug() << "=== createPackageByCompany 开始 ===";
    qDebug() << "指定快递公司:" << companyName;
  
    Package newPackage = package;

    // 根据快递公司生成快件单号
    if (newPackage.trackingNo().isEmpty()) {
        QString trackingNo = generateTrackingNumberByCompany(companyName);
        newPackage.setTrackingNo(trackingNo);
        qDebug() << "生成的快件单号:" << trackingNo;
    }
    
    // 根据trackingNo设置快递公司属性
    if (newPackage.trackingNo().startsWith("YTO")) {
        newPackage.setCourierCompany(Package::YTO);
    } else if (newPackage.trackingNo().startsWith("SF")) {
        newPackage.setCourierCompany(Package::SF);
    } else if (newPackage.trackingNo().startsWith("ZTO")) {
        newPackage.setCourierCompany(Package::ZTO);
    }
    
    QString pickupCode = generatePickupCode(newPackage);
    newPackage.setPickupCode(pickupCode);

    qDebug() << "=== createPackageByCompany 开始分配位置 ===";
    qDebug() << "包裹追踪号:" << newPackage.trackingNo();

    // 检查包裹是否已经有位置ID，如果没有则分配位置
    if (newPackage.locationId() <= 0) {
        // 通过ShelfDao自动分配位置
        auto locationIdOpt = ShelfDao::assignAvailableLocation();
        if (!locationIdOpt.has_value()) {
            qWarning() << "无法分配位置给快件:" << newPackage.trackingNo();
            return Package();
        }

        qDebug() << "成功分配位置ID:" << locationIdOpt.value();
        // 设置locationId到Package对象中
        newPackage.setLocationId(locationIdOpt.value());
    } else {
        qDebug() << "包裹已有位置ID:" << newPackage.locationId();
    }

    qDebug() << "=== createPackageByCompany 开始创建包裹 ===";
    // 创建快件
    QString trackingNo = PackageDao::createPackage(newPackage);
    if (trackingNo.isEmpty()) {
        qWarning() << "创建快件失败:" << newPackage.trackingNo();
        
        // 如果创建失败，需要释放刚才分配的位置
        if (newPackage.locationId() > 0) {
            qDebug() << "创建包裹失败，释放位置ID:" << newPackage.locationId();
            ShelfDao::releaseLocation(newPackage.locationId());
        }
        
        return Package();
    }

    qDebug() << "快件创建成功:" << trackingNo;
    qDebug() << "=== createPackageByCompany 完成 ===";
    return newPackage;
}

/**
 * @brief 更新快件状态
 * @param trackingNo 快件单号
 * @param newStatus 新的快件状态
 * @return 更新是否成功
 * 
 * 状态管理逻辑：
 * - 已取件(Collected)状态：自动释放占用的货位空间
 * - 异常件(Anomaly)状态：保留货位，等待处理
 * - 待取件(ReadyForPick)状态：确保货位已分配
 * - 状态变更：记录操作时间和相关日志
 * 
 * 实现细节：
 * - 委托给PackageDao处理具体的状态更新
 * - PackageDao会自动处理相关的货位操作
 * - 包含完整的成功/失败日志记录
 */
bool PackageService::updateStatus(const QString& trackingNo, Package::Status newStatus) {
    // 直接使用PackageDao更新状态，PackageDao会处理位置释放
    bool success = PackageDao::updateStatus(trackingNo, newStatus);
    if (success) {
        qDebug() << "快件状态更新成功:" << trackingNo << "新状态:" << newStatus;
    } else {
        qWarning() << "快件状态更新失败:" << trackingNo;
    }
    return success;
}

/**
 * @brief 删除快件及相关数据
 * @param trackingNo 要删除的快件单号
 * @return 删除操作是否成功
 * 
 * 删除流程：
 * 1. 根据单号查找快件，获取package_id
 * 2. 删除关联的异常记录（维护数据完整性）
 * 3. 删除快件主记录（PackageDao自动处理货位释放）
 * 4. 记录操作日志和结果状态
 * 
 * 数据一致性：
 * - 先删除关联数据，再删除主记录
 * - 即使异常记录删除失败，也继续删除主记录
 * - 货位释放由PackageDao层自动处理
 * - 完整的操作日志记录便于审计
 */
bool PackageService::deletePackage(const QString& trackingNo) {
    qDebug() << "=== PackageService::deletePackage 开始 ===";
    qDebug() << "要删除的快件单号:" << trackingNo;
    
    // 首先查找包裹信息，获取package_id
    auto package = findByTrackingNo(trackingNo);
    if (!package) {
        qWarning() << "要删除的包裹不存在:" << trackingNo;
        return false;
    }
    
    int packageId = package->packageId();
    qDebug() << "包裹ID:" << packageId;
    
    // 先删除相关的异常记录，确保数据一致性
    bool anomalyDeleteResult = AnomalyDao::deleteByPackageId(packageId);
    if (anomalyDeleteResult) {
        qDebug() << "成功删除包裹相关的异常记录，包裹ID:" << packageId;
    } else {
        qDebug() << "删除包裹异常记录失败或没有相关异常记录，包裹ID:" << packageId;
        // 注意：这里不直接返回false，因为可能包裹没有异常记录，这是正常情况
    }
    
    // 然后删除包裹记录（PackageDao会处理货位释放）
    bool packageDeleteResult = PackageDao::deletePackage(trackingNo);
    if (packageDeleteResult) {
        qDebug() << "快件删除成功:" << trackingNo;
        qDebug() << "=== PackageService::deletePackage 完成 ===";
    } else {
        qWarning() << "快件删除失败:" << trackingNo;
    }
    
    return packageDeleteResult;
}

/**
 * @brief 根据快件单号查找快件
 * @param trackingNo 快件单号
 * @return 快件对象的智能指针
 * 
 * 实现说明：
 * - 通过PackageDao查询数据库
 * - 将查询结果封装为智能指针返回
 * - 未找到时返回nullptr，便于调用方判断
 */
std::shared_ptr<Package> PackageService::findByTrackingNo(const QString& trackingNo) {
    auto package = PackageDao::findByTrackingNo(trackingNo);
    if (!package) {
        return nullptr;
    }
    return std::make_shared<Package>(*package);
}

/**
 * @brief 获取所有待取件的快件列表
 * @return 状态为待取件的快件列表
 * 
 * 实现说明：
 * - 直接委托给PackageDao查询待取件快件
 * - 返回状态为ReadyForPick的所有快件
 * - 用于快递员工作台和取件管理
 */
QList<Package> PackageService::getPendingPackages() {
    return PackageDao::findPendingPackage();
}

/**
 * @brief 根据用户角色获取有权限查看的快件列表
 * @param currentUser 当前登录用户
 * @return 用户有权限查看的快件列表
 * 
 * 权限控制逻辑：
 * - Admin（系统管理员）：可查看所有快件，用于系统管理
 * - Manager（站点管理）：可查看所有快件，用于站点运营
 * - Courier（快递员）：可查看所有快件，用于配送管理
 * - Customer（普通用户）：只能查看自己收到的快件
 * - 未登录用户：返回空列表，确保数据安全
 * 
 * 安全考虑：
 * - 严格的角色权限验证
 * - 普通用户数据隔离
 * - 默认拒绝访问策略
 */
QList<Package> PackageService::getPackagesByUserRole(std::shared_ptr<User> currentUser) {
    // 如果是管理员或者站点管理员，可以查看所有包裹
    if (currentUser && (currentUser->role() == User::Admin || 
                       currentUser->role() == User::Manager ||
                       currentUser->role() == User::Courier)) {
        return PackageDao::findAllPackages();
    }
    
    // 普通用户只能查看自己收到的包裹
    if (currentUser && currentUser->role() == User::Customer) {
        return PackageDao::findPackagesByReceiver(currentUser->userId());
    }
    
    return QList<Package>(); // 默认返回空列表
}

/**
 * @brief 验证取件码是否正确
 * @param trackingNo 快件单号
 * @param pickupCode 用户提供的取件码
 * @return 验证是否通过
 * 
 * 验证流程：
 * 1. 根据单号查找快件记录
 * 2. 比较用户提供的取件码与存储的取件码
 * 3. 返回比较结果
 * 
 * 安全特性：
 * - 快件不存在时返回false
 * - 取件码完全匹配才返回true
 * - 不泄露具体的失败原因
 */
bool PackageService::validatePickupCode(const QString& trackingNo, const QString& pickupCode) {
    auto package = findByTrackingNo(trackingNo);
    if (!package) {
        return false;
    }
    return package->pickupCode() == pickupCode;
}

/**
 * @brief 快速取件功能 - 通过取件码取件
 * @param pickupCode 取件码
 * @param currentUser 当前用户
 * @param trackingNo 输出参数，返回找到的快件单号
 * @return 取件结果信息，空字符串表示成功，否则返回错误信息
 * 
 * 取件流程：
 * 1. 验证输入参数的有效性（取件码、用户登录状态）
 * 2. 根据取件码查找对应的快件记录
 * 3. 验证快件状态是否允许取件
 * 4. 检查用户是否有权限取走该快件
 * 5. 更新快件状态为已取件并释放货位
 * 
 * 安全机制：
 * - 只有状态为待取件的快件才能被取走
 * - 普通用户只能取自己的快件
 * - 管理员和快递员可以代为取件
 * - 详细的错误信息便于用户理解失败原因
 * 
 * 错误处理：
 * - 取件码为空：提示输入取件码
 * - 用户未登录：提示登录后操作
 * - 快件不存在：提示检查取件码
 * - 快件已取走：提示快件状态
 * - 权限不足：提示快件归属问题
 */
QString PackageService::quickPickupByCode(const QString& pickupCode, std::shared_ptr<User> currentUser, QString& trackingNo) {
    qDebug() << "=== PackageService::quickPickupByCode 开始 ===";
    qDebug() << "取件码:" << pickupCode << "用户:" << (currentUser ? currentUser->username() : "未登录");
    
    // 1. 验证输入参数
    if (pickupCode.isEmpty()) {
        return "取件码不能为空";
    }
    
    if (!currentUser) {
        return "用户未登录，无法取件";
    }
    
    // 2. 通过取件码查找快件
    auto package = findByPickupCode(pickupCode);
    if (!package) {
        return "未找到对应的快件，请检查取件码是否正确";
    }
    
    qDebug() << "找到快件:" << package->trackingNo() << "状态:" << package->status();
    trackingNo = package->trackingNo(); // 设置输出参数
    
    // 3. 验证快件状态
    if (package->status() != Package::ReadyForPick) {
        if (package->status() == Package::Collected) {
            return "该快件已被取走";
        } else if (package->status() == Package::Anomaly) {
            return "该快件为异常件，请联系客服处理";
        } else {
            return "快件状态异常，无法取件";
        }
    }
    
    // 4. 验证用户权限
    if (!canUserPickupPackage(*package, currentUser)) {
        return "您无权取走此快件，该快件不属于您";
    }
    
    // 5. 更新快件状态为已取件
    bool success = updateStatus(package->trackingNo(), Package::Collected);
    if (!success) {
        return "取件失败，请重试或联系客服";
    }
    
    qDebug() << "快速取件成功:" << package->trackingNo();
    qDebug() << "=== PackageService::quickPickupByCode 完成 ===";
    return QString(); // 空字符串表示成功
}

/**
 * @brief 通过取件码查找快件
 * @param pickupCode 取件码
 * @return 快件对象的智能指针，未找到时返回nullptr
 * 
 * 实现说明：
 * - 通过PackageDao根据取件码查询快件
 * - 将查询结果封装为智能指针返回
 * - 取件码是快件的唯一标识，用于快速定位
 */
std::shared_ptr<Package> PackageService::findByPickupCode(const QString& pickupCode) {
    auto packageOpt = PackageDao::findByPickupCode(pickupCode);
    if (!packageOpt.has_value()) {
        return nullptr;
    }
    return std::make_shared<Package>(packageOpt.value());
}

/**
 * @brief 验证用户是否可以取该快件
 * @param package 快件对象
 * @param currentUser 当前用户
 * @return 是否有权限取件
 * 
 * 权限验证规则：
 * - 管理员（Admin）：可以取任何快件，用于系统管理
 * - 站点管理（Manager）：可以取任何快件，用于站点运营
 * - 快递员（Courier）：可以取任何快件，用于配送服务
 * - 普通用户（Customer）：只能取自己的快件，基于收件人ID匹配
 * 
 * 安全考虑：
 * - 用户未登录时拒绝所有取件操作
 * - 普通用户严格限制只能取自己的快件
 * - 管理级别用户可以代为取件，提供客服支持
 */
bool PackageService::canUserPickupPackage(const Package& package, std::shared_ptr<User> currentUser) {
    if (!currentUser) {
        return false;
    }
    
    // 管理员、站点管理和快递员可以取任何快件
    if (currentUser->role() == User::Admin || 
        currentUser->role() == User::Manager || 
        currentUser->role() == User::Courier) {
        qDebug() << "管理权限用户可以取件:" << currentUser->username();
        return true;
    }
    
    // 普通用户只能取自己的快件
    if (currentUser->role() == User::Customer) {
        bool canPickup = (package.receiver() == currentUser->userId());
        qDebug() << "普通用户取件验证:" << currentUser->username() 
                 << "快件收件人ID:" << package.receiver() 
                 << "用户ID:" << currentUser->userId()
                 << "权限:" << (canPickup ? "允许" : "拒绝");
        return canPickup;
    }
    
    return false;
}

/**
 * @brief 根据编码规则生成快件单号
 * @return 生成的快件单号
 * 
 * 生成流程：
 * 1. 从DAO层获取当前激活的编码规则模式
 * 2. 使用当前时间替换时间占位符
 * 3. 根据今日快件数量生成序号
 * 4. 检查单号唯一性，避免重复
 * 5. 失败时使用备用生成方案
 * 
 * 支持的占位符：
 * - {YYYYMMDD}：年月日（如20241201）
 * - {YYYY}/{MM}/{DD}：年/月/日分别替换
 * - {HH}/{mm}/{ss}：时/分/秒分别替换
 * - {NNNN}：4位序号，从1开始递增
 * - {NNN}等：其他位数的序号占位符
 * 
 * 唯一性保证：
 * - 检查生成的单号是否已存在
 * - 存在冲突时添加随机后缀
 * - 最多尝试10次，失败时使用时间戳方案
 */
QString PackageService::generateTrackingNumber()
{
    // 从DAO层获取激活的编码规则
    QString pattern = CodeRuleDao::getActivePattern();

    if (pattern.isEmpty()) {
        qWarning() << "未找到激活的编码规则，使用默认规则";
        pattern = "PKG{YYYYMMDD}{HHmmss}{NNN}";
    }

    qDebug() << "使用编码规则:" << pattern;

    // 解析模式并生成单号
    QString result = pattern;
    QDateTime now = QDateTime::currentDateTime();

    // 替换时间模式
    result = result.replace("{YYYYMMDD}", now.toString("yyyyMMdd"));
    result = result.replace("{YYYY}", now.toString("yyyy"));
    result = result.replace("{MM}", now.toString("MM"));
    result = result.replace("{DD}", now.toString("dd"));
    result = result.replace("{HH}", now.toString("HH"));
    result = result.replace("{mm}", now.toString("mm"));
    result = result.replace("{ss}", now.toString("ss"));

    // 替换序号模式
    if (result.contains("{NNNN}")) {
        // 从DAO层获取今日快件数量
        int todayCount = CodeRuleDao::getTodayPackageCount();
        QString seqNum = QString::number(todayCount + 1).rightJustified(4, '0');
        result = result.replace("{NNNN}", seqNum);
    }

    // 处理其他序号模式
    QRegularExpression seqRegex("\\{N{2,}\\}");
    QRegularExpressionMatchIterator matches = seqRegex.globalMatch(result);
    while (matches.hasNext()) {
        QRegularExpressionMatch match = matches.next();
        QString placeholder = match.captured();
        int width = placeholder.length() - 2; // 去掉{}的长度

        int todayCount = CodeRuleDao::getTodayPackageCount();
        QString seqNum = QString::number(todayCount + 1).rightJustified(width, '0');
        result = result.replace(placeholder, seqNum);
    }

    // 检查单号是否已存在，如果存在则重新生成
    int attempts = 0;
    QString finalResult = result;
    while (attempts < 10) {
        if (!CodeRuleDao::isTrackingNoExists(finalResult)) {
            break; // 单号不存在，可以使用
        }
        // 单号已存在，添加随机后缀
        finalResult = result + QString::number(QRandomGenerator::global()->bounded(10, 99));
        attempts++;
    }

    if (attempts >= 10) {
        qWarning() << "生成唯一快件单号失败，使用带时间戳的备用方案";
        finalResult = QString("PKG%1%2")
                          .arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz"))
                          .arg(QRandomGenerator::global()->bounded(100, 999));
    }

    qDebug() << "生成的快件单号:" << finalResult;
    return finalResult;
}

/**
 * @brief 将用户角色ID转换为中文字符串
 * @param roleId 用户角色枚举值
 * @return 角色对应的中文字符串
 * 
 * 角色映射：
 * - Admin -> "系统管理员"：最高权限，系统全局管理
 * - Manager -> "站点管理"：站点运营，业务流程管理
 * - Courier -> "快递员"：配送服务，快件操作
 * - Customer -> "普通用户"：最终用户，快件查看和取件
 * 
 * 用途：
 * - 用户界面的角色显示
 * - 权限说明和提示信息
 * - 日志记录和审计追踪
 */
QString PackageService::roleIdToString(User::Role roleId)
{
    switch (roleId) {
    case User::Admin:
        return "系统管理员";
    case User::Manager:
        return "站点管理";
    case User::Courier:
        return "快递员";
    case User::Customer:
        return "普通用户";
    default:
        return "未知角色";
    }
}

/**
 * @brief 将用户角色ID转换为英文字符串
 * @param roleId 用户角色枚举值
 * @return 角色对应的英文字符串
 * 
 * 英文角色映射：
 * - Admin -> "Admin"：系统管理员
 * - Manager -> "Manager"：站点管理员
 * - Courier -> "Courier"：快递员
 * - Customer -> "Customer"：普通用户
 * 
 * 应用场景：
 * - 系统日志的英文记录
 * - API接口的角色标识
 * - 国际化支持和多语言环境
 */
QString PackageService::roleIdToEnglishString(User::Role roleId)
{
    switch (roleId) {
    case User::Admin:
        return "Admin";
    case User::Manager:
        return "Manager";
    case User::Courier:
        return "Courier";
    case User::Customer:
        return "Customer";
    default:
        return "Unknown";
    }
}

/**
 * @brief 生成取件码
 * @param package 快件对象
 * @return 生成的取件码
 * 
 * 实现说明：
 * - 委托给Package类的内置方法生成取件码
 * - Package类确保取件码的唯一性和安全性
 * - 取件码通常为6位数字，便于用户记忆和输入
 */
QString PackageService::generatePickupCode(Package& package) {
    return package.generatePickupCode();
}

/**
 * @brief 根据trackingNo前缀判断快递公司
 * @param trackingNo 快件单号
 * @return 快递公司名称 ("圆通", "顺丰", "中通", "其他")
 * 
 * 识别规则：
 * - YTO开头：圆通速递
 * - SF开头：顺丰速运
 * - ZTO开头：中通快递
 * - 其他：未识别的快递公司
 * 
 * 用途：
 * - 快件分类和统计
 * - 界面显示和筛选
 * - 业务流程的公司区分
 */
QString getCompanyFromTrackingNo(const QString& trackingNo) {
    if (trackingNo.startsWith("YTO")) {
        return Package::courierCompanyToString(Package::YTO);
    } else if (trackingNo.startsWith("SF")) {
        return Package::courierCompanyToString(Package::SF);
    } else if (trackingNo.startsWith("ZTO")) {
        return Package::courierCompanyToString(Package::ZTO);
    }
    return "其他";
}

/**
 * @brief 根据用户角色和快递公司筛选获取包裹
 * @param currentUser 当前用户
 * @param companyFilter 快递公司筛选条件
 * @return 筛选后的包裹列表
 * 
 * 筛选流程：
 * 1. 如果筛选条件为"全部"，返回按用户权限的所有包裹
 * 2. 先通过用户权限获取基础包裹列表
 * 3. 根据快递公司条件进一步筛选
 * 4. 返回同时满足权限和公司条件的包裹
 * 
 * 性能优化：
 * - "全部"条件时直接返回，避免不必要的循环
 * - 先权限筛选再公司筛选，减少数据处理量
 */
QList<Package> PackageService::getPackagesByUserRoleAndCompany(std::shared_ptr<User> currentUser, const QString& companyFilter) {
    // 如果筛选条件是"全部"，直接返回按用户权限筛选的结果
    if (companyFilter == "全部" || companyFilter.isEmpty()) {
        return getPackagesByUserRole(currentUser);
    }
    
    // 先通过用户权限获取包裹列表
    QList<Package> packages = getPackagesByUserRole(currentUser);
    
    // 按快递公司筛选
    QList<Package> filteredPackages;
    for (const Package& package : packages) {
        QString packageCompany = getCompanyFromTrackingNo(package.trackingNo());
        if (packageCompany == companyFilter) {
            filteredPackages.append(package);
        }
    }
    
    return filteredPackages;
}

/**
 * @brief 根据快递公司生成快件单号
 * @param companyName 快递公司名称
 * @return 生成的快件单号
 * 
 * 实现流程：
 * 1. 根据公司名称确定对应的编码规则ID
 * 2. 保存当前激活的编码规则
 * 3. 临时激活目标公司的编码规则
 * 4. 使用通用生成方法生成单号
 * 5. 恢复原来的编码规则设置
 * 
 * 公司编码规则映射：
 * - 圆通（YTO）：规则ID=1，格式YTO{YYYYMMDD}{NNNN}
 * - 顺丰（SF）：规则ID=2，格式SF{YYYYMMDD}{NNNN}
 * - 中通（ZTO）：规则ID=3，格式ZTO{YYYYMMDD}{NNNN}
 * 
 * 异常处理：
 * - 规则设置失败时使用默认生成方式
 * - 确保原规则能够正确恢复
 * - 详细的调试日志便于问题追踪
 */
QString PackageService::generateTrackingNumberByCompany(const QString& companyName) {
    qDebug() << "=== generateTrackingNumberByCompany 开始 ===";
    qDebug() << "请求的快递公司:" << companyName;
    
    // 根据快递公司设置对应的编码规则
    int ruleId = 1; // 默认圆通
    
    Package::CourierCompany company = Package::stringToCourierCompany(companyName);
    qDebug() << "转换后的公司枚举值:" << static_cast<int>(company);
    
    switch (company) {
        case Package::YTO:
            ruleId = 1; // YTO{YYYYMMDD}{NNNN}
            qDebug() << "选择圆通规则，ruleId = 1";
            break;
        case Package::SF:
            ruleId = 2; // SF{YYYYMMDD}{NNNN}
            qDebug() << "选择顺丰规则，ruleId = 2";
            break;
        case Package::ZTO:
            ruleId = 3; // ZTO{YYYYMMDD}{NNNN}
            qDebug() << "选择中通规则，ruleId = 3";
            break;
        default:
            ruleId = 1; // 默认圆通
            qDebug() << "使用默认圆通规则，ruleId = 1";
            break;
    }
    
    // 保存当前激活的规则ID，以便恢复
    int originalRuleId = CodeRuleDao::getActiveRuleId();
    qDebug() << "原激活规则ID:" << originalRuleId;
    
    // 临时激活对应规则
    bool setResult = CodeRuleDao::setActiveRule(ruleId);
    qDebug() << "设置新规则结果:" << setResult << "，目标ruleId:" << ruleId;
    
    if (!setResult) {
        qWarning() << "设置激活规则失败，使用默认生成方式";
        return generateTrackingNumber();
    }
    
    // 验证规则是否正确设置
    QString currentPattern = CodeRuleDao::getActivePattern();
    qDebug() << "当前激活的规则模式:" << currentPattern;
    
    // 生成快件单号
    QString trackingNo = generateTrackingNumber();
    qDebug() << "生成的快件单号:" << trackingNo;
    
    // 恢复原来的激活规则
    if (originalRuleId > 0) {
        bool restoreResult = CodeRuleDao::setActiveRule(originalRuleId);
        qDebug() << "恢复原规则结果:" << restoreResult << "，原ruleId:" << originalRuleId;
        
        if (restoreResult) {
            QString restoredPattern = CodeRuleDao::getActivePattern();
            qDebug() << "恢复后的规则模式:" << restoredPattern;
        }
    }
    
    qDebug() << "=== generateTrackingNumberByCompany 完成 ===";
    return trackingNo;
}

/**
 * @brief 搜索包裹（支持快递单号、状态和类型筛选）
 * @param currentUser 当前用户
 * @param trackingNo 快递单号（可为空，为空时不按单号筛选）
 * @param status 状态筛选（可选，-1表示不筛选）
 * @param type 类型筛选（可为空，空字符串表示不筛选）
 * @param companyFilter 快递公司筛选
 * @return 筛选后的包裹列表
 * 
 * 搜索策略：
 * 1. 精确单号搜索：仅有单号条件时直接查找，性能最优
 * 2. 复合条件搜索：先获取基础数据，再逐项筛选
 * 3. 权限控制：确保用户只能搜索有权限查看的快件
 * 4. 模糊匹配：单号支持部分匹配，便于用户使用
 * 
 * 筛选维度：
 * - 快递单号：支持精确和模糊匹配
 * - 快件状态：待取件、已取件、异常件等
 * - 快件类型：文件、包裹、生鲜等
 * - 快递公司：圆通、顺丰、中通等
 * 
 * 性能优化：
 * - 单号精确搜索直接使用索引查询
 * - 权限预筛选减少后续处理数据量
 * - 短路逻辑避免不必要的条件检查
 */
QList<Package> PackageService::searchPackages(std::shared_ptr<User> currentUser, 
                                             const QString& trackingNo,
                                             int status,
                                             const QString& type,
                                             const QString& companyFilter) {
    qDebug() << "=== PackageService::searchPackages 开始 ===";
    qDebug() << "搜索条件 - 单号:" << trackingNo << "状态:" << status << "类型:" << type << "公司:" << companyFilter;
    
    // 如果只有快递单号搜索，直接使用findByTrackingNo
    if (!trackingNo.isEmpty() && status == -1 && type.isEmpty() && companyFilter == "全部") {
        QList<Package> result;
        auto package = findByTrackingNo(trackingNo);
        if (package) {
            // 检查用户权限
            if (currentUser && (currentUser->role() == User::Admin || 
                               currentUser->role() == User::Manager ||
                               currentUser->role() == User::Courier ||
                               package->receiver() == currentUser->userId())) {
                result.append(*package);
            }
        }
        qDebug() << "单号精确搜索结果数量:" << result.size();
        return result;
    }
    
    // 先获取基础数据（按用户权限和公司筛选）
    QList<Package> basePackages = getPackagesByUserRoleAndCompany(currentUser, companyFilter);
    
    // 应用筛选条件
    QList<Package> filteredPackages;
    
    for (const Package& package : basePackages) {
        bool match = true;
        
        // 快递单号筛选（支持模糊匹配）
        if (!trackingNo.isEmpty()) {
            if (!package.trackingNo().contains(trackingNo, Qt::CaseInsensitive)) {
                match = false;
            }
        }
        
        // 状态筛选
        if (status != -1 && package.status() != static_cast<Package::Status>(status)) {
            match = false;
        }
        
        // 类型筛选
        if (!type.isEmpty() && type != "全部" && package.type() != type) {
            match = false;
        }
        
        if (match) {
            filteredPackages.append(package);
        }
    }
    
    qDebug() << "搜索结果数量:" << filteredPackages.size();
    qDebug() << "=== PackageService::searchPackages 完成 ===";
    return filteredPackages;
} 
