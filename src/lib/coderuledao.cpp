/**
 * @file coderuledao.cpp
 * @brief 编码规则数据访问对象（DAO）实现文件
 * @details 实现了编码规则相关的数据库操作功能，包括快件编码规则的管理、激活状态控制等功能。
 *          该文件负责快件追踪号生成规则的数据管理，支持多种编码模式的动态切换和统计功能。
 * @author
 * @version
 * @date
 */

#include "coderuledao.h"
#include"dbconnector.h"
#include<QSqlDatabase>
#include<QDebug>
#include<QSqlError>
#include<QSqlQuery>

/**
 * @brief 获取当前激活编码规则的实现
 * @details 查询active=1的编码规则，系统中应该只有一个激活的规则
 *          如果没有找到激活规则则返回空字符串
 */
QString CodeRuleDao::getActivePattern()
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return QString();
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT pattern FROM code_rule WHERE active = 1 LIMIT 1");

        if (!query.exec()) {
            throw query.lastError();
        }

        QString pattern;
        if (query.next()) {
            pattern = query.value(0).toString();
        }

        DBConnector::commitTransaction(db);
        return pattern;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取编码规则失败:" << e.text();
        return QString();
    }
}

/**
 * @brief 获取当前激活编码规则ID的实现
 * @details 返回激活规则的数据库主键ID，用于规则管理
 *          失败或未找到时返回-1
 */
int CodeRuleDao::getActiveRuleId()
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return -1;
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT rule_id FROM code_rule WHERE active = 1 LIMIT 1");

        if (!query.exec()) {
            throw query.lastError();
        }

        int ruleId = -1;
        if (query.next()) {
            ruleId = query.value(0).toInt();
        }

        DBConnector::commitTransaction(db);
        return ruleId;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取激活编码规则ID失败:" << e.text();
        return -1;
    }
}

/**
 * @brief 获取所有编码规则的实现
 * @details 返回系统中所有定义的编码规则，按规则ID排序
 *          返回格式为QPair<规则ID, 编码模式>的列表
 */
QList<QPair<int, QString>> CodeRuleDao::getAllRules()
{
    QList<QPair<int, QString>> rules;
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return rules;
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT rule_id, pattern FROM code_rule ORDER BY rule_id");

        if (!query.exec()) {
            throw query.lastError();
        }

        // 构建规则列表
        while (query.next()) {
            int ruleId = query.value(0).toInt();
            QString pattern = query.value(1).toString();
            rules.append(qMakePair(ruleId, pattern));
        }

        DBConnector::commitTransaction(db);
        return rules;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取所有编码规则失败:" << e.text();
        return QList<QPair<int, QString>>();
    }
}

/**
 * @brief 设置激活编码规则的实现
 * @details 执行以下步骤：
 *          1. 将所有规则设置为非激活状态（active=0）
 *          2. 将指定规则设置为激活状态（active=1）
 *          确保系统中只有一个激活的编码规则
 */
bool CodeRuleDao::setActiveRule(int ruleId)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return false;
    }

    try {
        QSqlQuery query(db);

        // 先将所有规则设为非激活
        query.prepare("UPDATE code_rule SET active = 0");
        if (!query.exec()) {
            throw query.lastError();
        }

        // 设置指定规则为激活
        query.prepare("UPDATE code_rule SET active = 1 WHERE rule_id = ?");
        query.addBindValue(ruleId);
        if (!query.exec()) {
            throw query.lastError();
        }

        DBConnector::commitTransaction(db);
        return true;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "设置激活规则失败:" << e.text();
        return false;
    }
}

/**
 * @brief 检查快件单号是否已存在的实现
 * @details 在package表中查询指定的追踪号是否已经存在
 *          用于确保快件单号的唯一性，防止重复生成
 */
bool CodeRuleDao::isTrackingNoExists(const QString& trackingNo)
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return false;
    }

    try {
        QSqlQuery query(db);
        query.prepare("SELECT COUNT(*) FROM package WHERE tracking_no = ?");
        query.addBindValue(trackingNo);

        if (!query.exec()) {
            throw query.lastError();
        }

        bool exists = false;
        if (query.next()) {
            exists = query.value(0).toInt() > 0;
        }

        DBConnector::commitTransaction(db);
        return exists;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "检查快件单号是否存在失败:" << e.text();
        return false;
    }
}

/**
 * @brief 获取今日快件数量的实现
 * @details 统计当天创建的快件总数，使用DATE函数比较创建日期
 *          用于编码规则中的序号生成，如日期+序号的编码模式
 */
int CodeRuleDao::getTodayPackageCount()
{
    QSqlDatabase db = DBConnector::beginTransaction();
    if (!db.isOpen()) {
        DBConnector::rollbackTransaction(db);
        return 0;
    }

    try {
        QSqlQuery query(db);
        // 使用SQLite的DATE函数比较日期
        query.prepare("SELECT COUNT(*) FROM package WHERE DATE(created_at) = DATE('now')");

        if (!query.exec()) {
            throw query.lastError();
        }

        int count = 0;
        if (query.next()) {
            count = query.value(0).toInt();
        }

        DBConnector::commitTransaction(db);
        return count;

    } catch (const QSqlError &e) {
        DBConnector::rollbackTransaction(db);
        qCritical() << "获取今日快件数量失败:" << e.text();
        return 0;
    }
}
