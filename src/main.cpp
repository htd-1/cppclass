#include "cell_main.h"
#include "DBConnector.h"
#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    qDebug() << "应用程序已启动";
    
    // 注释掉全局样式表加载，验证局部样式

    // 加载深色主题样式表
    QFile styleFile(":/styles/dark_theme.qss");
    if (styleFile.open(QIODevice::ReadOnly)) {
        QTextStream stream(&styleFile);
        QString styleSheet = stream.readAll();
        a.setStyleSheet(styleSheet);
        qDebug() << "深色主题样式表加载成功";
    } else {
        qWarning() << "无法加载深色主题样式表";
    }

    qDebug() << "全局样式表已注释，使用局部样式";
    
    try {
        // 初始化数据库连接池
        DBConnector::initializePool();
        //qDebug() << "数据库连接池初始化完成";
        
        /*// 【调试功能】如需清空所有数据重新开始，取消下面的注释：
        if (!DBConnector::clearAllData()) {
            qCritical() << "清空数据库失败";
            QMessageBox::warning(nullptr, "数据库警告", "清空数据库失败");
        } else {
            qDebug() << "数据库已清空，准备重新初始化";
        }
        
        // 初始化数据库表结构和基础数据
        if (!DBConnector::initializeDatabase()) {
            qCritical() << "数据库初始化失败";
            QMessageBox::critical(nullptr, "数据库错误", "数据库初始化失败，程序无法启动");
            return -1;
        }
        qDebug() << "数据库初始化完成";
        */
        // 创建主窗口
        qDebug() << "正在创建主窗口...";
        Cell_Main w;
        
        qDebug() << "主窗口创建成功，正在显示...";
        w.show();
        
        qDebug() << "窗口显示命令执行完成";
        
        return a.exec();
    } catch (const std::exception& e) {
        qDebug() << "标准异常:" << e.what();
        QMessageBox::critical(nullptr, "错误", QString("程序发生异常: %1").arg(e.what()));
        return -1;
    } catch (...) {
        qDebug() << "未知异常";
        QMessageBox::critical(nullptr, "错误", "程序发生未知异常");
        return -1;
    }
}
