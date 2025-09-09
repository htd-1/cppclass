/**
 * @file coderuledao.h
 * @brief 编码规则数据访问对象（DAO）头文件
 * @details 定义了编码规则相关的数据库操作接口，包括快件编码规则的管理、激活状态控制等功能。
 *          该模块负责快件追踪号的生成规则管理，支持多种编码模式的动态切换。
 * @author
 * @version
 * @date
 */

#ifndef CODERULEDAO_H
#define CODERULEDAO_H
#include <QString>
#include <QList>
#include <QPair>

/**
 * @class CodeRuleDao
 * @brief 编码规则数据访问对象
 * @details 提供编码规则相关的数据库操作功能，包括：
 *          - 获取和设置激活的编码规则
 *          - 编码规则的查询和管理
 *          - 快件单号唯一性检查
 *          - 编号统计功能
 *          支持多种编码规则的并存和动态切换
 */
class CodeRuleDao
{
public:
    //CodeRuleDao();
    
    /**
     * @brief 获取当前激活的编码规则
     * @return QString 编码规则模式，失败返回空字符串
     * @details 返回当前生效的编码规则模式字符串，
     *          用于快件追踪号的生成算法
     */
    static QString getActivePattern();

    /**
     * @brief 获取当前激活的编码规则ID
     * @return int 激活规则的ID，失败返回-1
     * @details 返回当前激活编码规则的数据库主键ID，
     *          用于规则管理和状态切换
     */
    static int getActiveRuleId();

    /**
     * @brief 获取所有编码规则
     * @return QList<QPair<int, QString>> 规则列表 (rule_id, pattern, active)
     * @details 返回系统中所有定义的编码规则信息，
     *          包括规则ID和对应的编码模式，按规则ID排序
     */
    static QList<QPair<int, QString>> getAllRules();

    /**
     * @brief 设置激活的编码规则
     * @param ruleId 规则ID
     * @return bool 是否成功
     * @details 将指定ID的编码规则设置为激活状态，
     *          同时将其他所有规则设置为非激活状态，
     *          确保系统中只有一个激活的编码规则
     */
    static bool setActiveRule(int ruleId);

    /**
     * @brief 检查快件单号是否已存在
     * @param trackingNo 快件单号
     * @return bool 是否已存在
     * @details 在package表中检查指定的快件单号是否已经存在，
     *          用于确保快件单号的唯一性
     */
    static bool isTrackingNoExists(const QString& trackingNo);

    /**
     * @brief 获取今日已创建的快件数量
     * @return int 数量
     * @details 统计当天（按创建日期）已经创建的快件总数，
     *          用于编码规则中的序号生成
     */
    static int getTodayPackageCount();
    
private:
    /**
     * @brief 私有构造函数
     * @details 该类设计为工具类，所有方法均为静态方法，不允许实例化
     */
    CodeRuleDao()=default;
    
    /**
     * @brief 私有析构函数
     * @details 配合私有构造函数，确保该类不能被实例化
     */
    ~CodeRuleDao()=default;
};

#endif // CODERULEDAO_H
