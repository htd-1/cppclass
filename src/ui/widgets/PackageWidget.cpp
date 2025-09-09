/**
 * @file PackageWidget.cpp
 * @brief 快件管理界面组件实现文件
 * @details 实现快件的完整生命周期管理和操作功能
 * @author
 * @date
 * @version
 * 
 * 核心功能：
 * - 快件CRUD操作（创建、读取、更新、删除）
 * - 批量快件状态管理
 * - 多维度搜索和筛选
 * - 快件异常处理
 * - 快速取件操作
 * - 统计数据展示
 * - 实时数据刷新
 * 
 * 业务逻辑：
 * - 快件状态流转（待取件→已取件→异常件）
 * - 货架位置自动分配
 * - 异常原因记录和追踪
 * - 快递公司分类统计
 * - 权限验证和操作控制
 * - 数据验证和完整性检查
 * 
 * 界面特性：
 * - 多选表格支持（ExtendedSelection）
 * - 右键上下文菜单
 * - 实时搜索过滤
 * - 分页导航（已废弃但保留兼容）
 * - 快速操作工具栏
 * - 详细的统计信息面板
 * 
 * 技术实现：
 * - PackageService业务服务集成
 * - AnomalyService异常处理集成
 * - StatsService统计数据集成
 * - QTimer定时数据刷新（30秒间隔）
 * - 复杂的对话框界面创建
 * - 深色主题CSS样式定制
 * - 信号槽通信机制
 * 
 * 数据处理：
 * - 快件列表加载和缓存
 * - 多条件筛选组合
 * - 批量操作事务处理
 * - 异常数据隔离处理
 * - 统计数据实时计算
 * 
 * 用户体验：
 * - 直观的状态颜色标识
 * - 详细的操作结果反馈
 * - 流畅的批量操作体验
 * - 完善的错误处理机制
 */

#include "PackageWidget.h"
#include "ui_PackageWidget.h"
#include "../../service/packageservice.h"
#include "../../service/anomalyservice.h"
#include "../../domain/anomaly.h"
#include "../dialogs/anomalytypedialog.h"
#include <QApplication>
#include <QSplitterHandle>
#include <QHeaderView>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDateTime>
#include <QDialog>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QRandomGenerator>
#include <QMessageBox>
#include <QDebug>
#include <QTextEdit>
#include <QRadioButton>
#include <QButtonGroup>
#include <QSet>
#include <QInputDialog>
#include <QMenu>
#include <QTimer>

PackageWidget::PackageWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PackageWidget)
    , m_packageService(new PackageService())
    , m_statsService(new StatsService())
    , m_authService(nullptr)
    , m_refreshTimer(new QTimer(this))
    , m_isLoading(false)
    , m_currentCompanyFilter("全部")
{
    ui->setupUi(this);
    setupStatusFilter();
    setupTableColumns();
    connectSignals();
    
    // 初始化统计筛选控件
    ui->statisticsCompanyFilter->setCurrentIndex(0); // 默认选择"全部"
    
    // 设置定时刷新间隔但不启动
    m_refreshTimer->setInterval(30000); // 30秒刷新一次
    
    // 不在构造函数中加载数据，等待登录后再加载
}

PackageWidget::PackageWidget(AuthService* authService, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PackageWidget)
    , m_packageService(new PackageService())
    , m_statsService(new StatsService())
    , m_authService(authService)
    , m_refreshTimer(new QTimer(this))
    , m_isLoading(false)
    , m_currentCompanyFilter("全部")
{
    ui->setupUi(this);
    setupStatusFilter();
    setupTableColumns();
    connectSignals();
    
    // 初始化统计筛选控件
    ui->statisticsCompanyFilter->setCurrentIndex(0); // 默认选择"全部"
    
    // 设置定时刷新间隔但不启动
    m_refreshTimer->setInterval(30000); // 30秒刷新一次
    
    // 不在构造函数中加载数据，等待登录后再加载
}

PackageWidget::~PackageWidget()
{
    delete ui;
}

void PackageWidget::setupStatusFilter()
{
    // 清除UI文件中的默认项，添加带数据的项
    ui->statusFilter->clear();
    ui->statusFilter->addItem("全部状态", -1);
    ui->statusFilter->addItem("待取件", static_cast<int>(Package::ReadyForPick));
    ui->statusFilter->addItem("已取件", static_cast<int>(Package::Collected));
    ui->statusFilter->addItem("异常件", static_cast<int>(Package::Anomaly));
}

void PackageWidget::setupTableColumns()
{
    // 设置表格右键菜单
    ui->packageTable->setContextMenuPolicy(Qt::CustomContextMenu);
    // ✅ 禁止直接编辑表格内容
    ui->packageTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // ✅ 设置选择模式为整行选择
    ui->packageTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    // ✅ 设置选择模式为多选（支持Ctrl+点击和Shift+点击）
    ui->packageTable->setSelectionMode(QAbstractItemView::ExtendedSelection);
    
    // 设置表格行高，确保内容不会被遮挡
    ui->packageTable->verticalHeader()->setDefaultSectionSize(35);
    ui->packageTable->verticalHeader()->setMinimumSectionSize(30);
    
    // 设置滚动条策略，确保内容过多时能正常滚动
    ui->packageTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ui->packageTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    // 设置表格列宽（列标题已经在UI文件中定义了）
    QHeaderView* header = ui->packageTable->horizontalHeader();
    header->setStretchLastSection(true);
    ui->packageTable->setColumnWidth(0, 120);  // 快件单号
    ui->packageTable->setColumnWidth(1, 150);  // 收件人 (增加宽度显示用户名+ID)
    ui->packageTable->setColumnWidth(2, 100);  // 电话
    ui->packageTable->setColumnWidth(3, 80);   // 状态
    ui->packageTable->setColumnWidth(4, 100);  // 货架位置
    ui->packageTable->setColumnWidth(5, 150);  // 到件时间
    ui->packageTable->setColumnWidth(6, 80);   // 重量
    
    // 创建右键菜单
    m_contextMenu = new QMenu(this);
    m_viewDetailsAction = m_contextMenu->addAction("查看详情");
    m_updateStatusAction = m_contextMenu->addAction("更新状态");
    m_contextMenu->addSeparator();
    m_deleteAction = m_contextMenu->addAction("删除");
}

void PackageWidget::connectSignals()
{
    // 工具栏按钮
    connect(ui->newPackageButton, &QPushButton::clicked, this, &PackageWidget::createNewPackage);
    connect(ui->batchUpdateButton, &QPushButton::clicked, this, &PackageWidget::batchUpdateStatus);
    connect(ui->refreshButton, &QPushButton::clicked, this, &PackageWidget::refreshPackageList);
    
    // 搜索相关
    connect(ui->searchButton, &QPushButton::clicked, this, &PackageWidget::searchPackages);
    connect(ui->clearButton, &QPushButton::clicked, [this]() {
        ui->searchEdit->clear();
        ui->statusFilter->setCurrentIndex(0);
        ui->typeFilter->setCurrentIndex(0);
        ui->companyFilter->setCurrentIndex(0);
        refreshPackageList();
    });
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &PackageWidget::onSearchTextChanged);
    connect(ui->statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &PackageWidget::onStatusFilterChanged);
    connect(ui->typeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &PackageWidget::onTypeFilterChanged);
    connect(ui->companyFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &PackageWidget::onCompanyFilterChanged);
    
    // 统计信息筛选
    connect(ui->statisticsCompanyFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &PackageWidget::onStatisticsCompanyFilterChanged);
    
    // 快速操作按钮
    connect(ui->quickCollectButton, &QPushButton::clicked, this, &PackageWidget::quickCollectPackage);
    // connect(ui->generateCodeButton, &QPushButton::clicked, this, &PackageWidget::generatePickupCode);
    
    // 分页控件
    connect(ui->firstPageButton, &QPushButton::clicked, this, &PackageWidget::goToFirstPage);
    connect(ui->prevPageButton, &QPushButton::clicked, this, &PackageWidget::goToPrevPage);
    connect(ui->nextPageButton, &QPushButton::clicked, this, &PackageWidget::goToNextPage);
    connect(ui->lastPageButton, &QPushButton::clicked, this, &PackageWidget::goToLastPage);
    
    // 表格相关
    connect(ui->packageTable, &QTableWidget::itemSelectionChanged, 
            this, &PackageWidget::onTableSelectionChanged);
    connect(ui->packageTable, &QWidget::customContextMenuRequested, 
            this, &PackageWidget::onTableContextMenu);
    
    // 右键菜单
    connect(m_viewDetailsAction, &QAction::triggered, this, &PackageWidget::showPackageDetails);
    connect(m_updateStatusAction, &QAction::triggered, this, &PackageWidget::updatePackageStatus);
    connect(m_deleteAction, &QAction::triggered, this, &PackageWidget::deletePackage);
    
    // 定时器
    connect(m_refreshTimer, &QTimer::timeout, this, &PackageWidget::refreshPackageList);
}

void PackageWidget::refreshPackageList()
{
    if (!m_currentUser) {
        qWarning() << "用户未登录，无法刷新包裹列表";
        return;
    }
    
    if (m_isLoading) return;
    m_isLoading = true;
    
    showOperationResult(true, "正在刷新数据...");
    
    try {
        QString companyFilter = ui->companyFilter->currentText();
        
        // 直接获取所有数据，不使用分页
        QList<Package> packages = m_packageService->getPackagesByUserRoleAndCompany(m_currentUser, companyFilter);
        
        // 清除旧数据
        ui->packageTable->setRowCount(0);
        m_currentPackages.clear();
        
        // 填充新数据
        m_currentPackages = packages;
        loadPackagesToTable(packages);
        
        // 更新统计信息
        updateStatistics(packages);
        
        // 更新总记录数显示
        ui->totalRecordsLabel->setText(QString("总记录数: %1").arg(packages.size()));
        ui->pageInfoLabel->setText(QString("共 %1 条记录").arg(packages.size()));
        
        showOperationResult(true, QString("已刷新 %1 条记录").arg(packages.size()));
        
    } catch (const std::exception& e) {
        showOperationResult(false, QString("刷新失败: %1").arg(e.what()));
    }
    
    m_isLoading = false;
}

void PackageWidget::loadPackagesToTable(const QList<Package>& packages)
{
    ui->packageTable->setRowCount(packages.size());
    m_currentPackages = packages;
    
    for (int i = 0; i < packages.size(); ++i) {
        updateTableRow(i, packages[i]);
    }
    
    // 调整表格大小以适应内容
    ui->packageTable->resizeRowsToContents();
}

void PackageWidget::updateTableRow(int row, const Package& package)
{
    //auto locationCode=ShelfDao::getLocationCode(package.locationId());
    // 创建只读的表格项
    auto createReadOnlyItem = [](const QString& text) {
        auto* item = new QTableWidgetItem(text);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable); // 只允许选择，不允许编辑
        return item;
    };

    QString receiverName = "未知用户";
    QString receiverPhone = "未知";
    
    if (m_authService) {
        auto receiver = m_authService->findById(package.receiver());
        if (receiver) {
            receiverName = QString("%1 (ID: %2)").arg(receiver->username()).arg(receiver->userId());
            receiverPhone = receiver->phone();
        }
    }
    
    ui->packageTable->setItem(row, 0, createReadOnlyItem(package.trackingNo()));
    ui->packageTable->setItem(row, 1, createReadOnlyItem(receiverName));
    ui->packageTable->setItem(row, 2, createReadOnlyItem(receiverPhone));
    ui->packageTable->setItem(row, 3, createReadOnlyItem(getStatusText(package.status())));
    ui->packageTable->setItem(row, 4, createReadOnlyItem(package.locationCode()));
    ui->packageTable->setItem(row, 5, createReadOnlyItem(package.createdAt().toString("yyyy-MM-dd hh:mm")));
    ui->packageTable->setItem(row, 6, createReadOnlyItem(QString::number(package.weight(), 'f', 1) + " kg"));
    
    // 设置状态单元格样式
    QTableWidgetItem* statusItem = ui->packageTable->item(row, 3);
    QString styleClass = getStatusStyleClass(package.status());
    if (!styleClass.isEmpty()) {
        statusItem->setData(Qt::UserRole, styleClass);
    }
}

void PackageWidget::updateStatistics(const QList<Package>& packages)
{
    // 使用当前快递公司筛选条件获取统计数据
    QHash<Package::Status, int> statusStats;
    
    // 如果是普通用户，只显示当前用户的包裹统计
    if (m_currentUser && m_currentUser->role() == User::Customer) {
        // 对于普通用户，使用传入的packages参数进行统计（因为这些是用户自己的包裹）
        int totalCount = packages.size();
        int pendingCount = 0;
        int collectedCount = 0;
        int anomalyCount = 0;
        
        for (const Package& pkg : packages) {
            switch (pkg.status()) {
                case Package::ReadyForPick:
                    pendingCount++;
                    break;
                case Package::Collected:
                    collectedCount++;
                    break;
                case Package::Anomaly:
                    anomalyCount++;
                    break;
            }
        }
        
        ui->totalCountLabel->setText(QString("总数量: %1").arg(totalCount));
        ui->pendingCountLabel->setText(QString("待取件: %1").arg(pendingCount));
        ui->collectedCountLabel->setText(QString("已取件: %1").arg(collectedCount));
        ui->anomalyCountLabel->setText(QString("异常件: %1").arg(anomalyCount));
    } else {
        // 对于管理员用户，使用StatsService的按快递公司筛选方法
        statusStats = m_statsService->getPackageStatusStatsByCompany(m_currentCompanyFilter);
        
        int totalCount = 0;
        int pendingCount = statusStats.value(Package::ReadyForPick, 0);
        int collectedCount = statusStats.value(Package::Collected, 0);
        int anomalyCount = statusStats.value(Package::Anomaly, 0);
        
        // 计算总数
        for (auto it = statusStats.begin(); it != statusStats.end(); ++it) {
            totalCount += it.value();
    }
    
    ui->totalCountLabel->setText(QString("总数量: %1").arg(totalCount));
    ui->pendingCountLabel->setText(QString("待取件: %1").arg(pendingCount));
    ui->collectedCountLabel->setText(QString("已取件: %1").arg(collectedCount));
    ui->anomalyCountLabel->setText(QString("异常件: %1").arg(anomalyCount));
    }
}

QString PackageWidget::getStatusText(Package::Status status) const
{
    switch (status) {
        case Package::ReadyForPick: return "待取件";
        case Package::Collected: return "已取件";
        case Package::Anomaly: return "异常件";
        default: return "未知";
    }
}

QString PackageWidget::getStatusStyleClass(Package::Status status) const
{
    switch (status) {
        case Package::ReadyForPick: return "status-pending";
        case Package::Collected: return "status-completed";
        case Package::Anomaly: return "status-error";
        default: return "";
    }
}

void PackageWidget::setCurrentUser(std::shared_ptr<User> user)
{
    m_currentUser = user;
    // 根据用户权限更新UI状态 - 使用新的基于数据库的权限检查
    bool canManagePackages = false;
    bool canPickupPackages = false;
    
    if (user && m_authService) {
        canManagePackages = m_authService->hasPackageManagePermission();
        canPickupPackages = m_authService->hasPackagePickupPermission();
    }
    
    // 根据权限设置按钮状态
    ui->newPackageButton->setEnabled(canManagePackages);
    ui->batchUpdateButton->setEnabled(canManagePackages);
    
    // 快速操作按钮：取件功能所有有权限的用户都可以使用
    ui->quickCollectButton->setEnabled(canPickupPackages);
    
    // 更新详细信息显示的初始文案
    if (user) {
        ui->detailTextEdit->setHtml("<span style='color: #888888;'>请点击快件查看详细信息</span>");
        // 更新状态标签为就绪状态
        if (ui->statusLabel) {
            ui->statusLabel->setText("就绪");
            ui->statusLabel->setStyleSheet("color: #ffffff;");
        }
    } else {
        ui->detailTextEdit->setHtml("<span style='color: #888888;'>请选择一个快件以查看详细信息</span>");
        // 用户未登录时显示请先登录
        if (ui->statusLabel) {
            ui->statusLabel->setText("请先登录");
            ui->statusLabel->setStyleSheet("color: #e74c3c;");
        }
    }
}

void PackageWidget::startRefreshAndTimer()
{
    // 立即刷新一次数据
    refreshPackageList();
    
    // 启动定时器（如果还没启动的话）
    if (!m_refreshTimer->isActive()) {
        m_refreshTimer->start();
        qDebug() << "定时器已启动，每30秒刷新一次包裹数据";
    }
}

void PackageWidget::stopRefreshTimer()
{
    // 停止定时器
    if (m_refreshTimer->isActive()) {
        m_refreshTimer->stop();
        qDebug() << "定时器已停止";
    }
    
    // 清空当前数据
    m_currentPackages.clear();
    ui->packageTable->setRowCount(0);
    ui->detailTextEdit->setHtml("<span style='color: #888888;'>请登录后查看快件信息</span>");
    
    // 更新显示信息
    ui->totalRecordsLabel->setText("总记录数: 0");
    ui->pageInfoLabel->setText("共 0 条记录");
    
    // 重置统计信息
    ui->totalCountLabel->setText("总数量: 0");
    ui->pendingCountLabel->setText("待取件: 0");
    ui->collectedCountLabel->setText("已取件: 0");
    ui->anomalyCountLabel->setText("异常件: 0");
    
    // 设置状态标签为请先登录，并应用样式
    if (ui->statusLabel) {
        ui->statusLabel->setText("请先登录");
        ui->statusLabel->setStyleSheet("color: #e74c3c;"); // 红色
    }
}

void PackageWidget::onTableSelectionChanged()
{
    QList<QTableWidgetItem*> selectedItems = ui->packageTable->selectedItems();
    if (!selectedItems.isEmpty()) {
        int row = selectedItems.first()->row();
        if (row < m_currentPackages.size()) {
            const Package& package = m_currentPackages[row];
            
            // 获取收件人信息 (用户名 + ID)
            QString receiverInfo = "未知用户";
            if (m_authService) {
                auto receiver = m_authService->findById(package.receiver());
                if (receiver) {
                    receiverInfo = QString("%1 (ID: %2)").arg(receiver->username()).arg(receiver->userId());
                }
            }
            
            // 获取发件人信息 (用户名 + ID)
            QString senderInfo = "未知用户";
            if (m_authService) {
                auto sender = m_authService->findById(package.sender());
                if (sender) {
                    senderInfo = QString("%1 (ID: %2)").arg(sender->username()).arg(sender->userId());
                }
            }
            
            QString details = QString(
                "<b>快件单号:</b> %1<br>"
                "<b>收件人:</b> %2<br>"
                "<b>发件人:</b> %3<br>"
                "<b>取件码:</b> <span style='color: #0078d4; font-weight: bold;'>%4</span><br>"
                "<b>状态:</b> %5<br>"
                "<b>位置:</b> %6<br>"
                "<b>创建时间:</b> %7<br>"
            ).arg(package.trackingNo())
             .arg(receiverInfo)
             .arg(senderInfo)
             .arg(package.pickupCode())
             .arg(getStatusText(package.status()))
             .arg(package.locationCode())
             .arg(package.createdAt().toString("yyyy-MM-dd hh:mm:ss"));
            
            ui->detailTextEdit->setHtml(details);
        }
    } else {
        // 当未选择任何项时，显示提示信息
        if (m_authService && m_authService->isLoggedIn()) {
            ui->detailTextEdit->setHtml("<span style='color: #888888;'>请点击快件查看详细信息</span>");
        } else {
            ui->detailTextEdit->setHtml("<span style='color: #888888;'>请选择一个快件以查看详细信息</span>");
        }
    }
}

void PackageWidget::onTableContextMenu(const QPoint& pos)
{
    if (ui->packageTable->itemAt(pos)) {
        // 获取选中的快件信息，更新右键菜单显示用户名
        QList<QTableWidgetItem*> selectedItems = ui->packageTable->selectedItems();
        if (!selectedItems.isEmpty()) {
            int row = selectedItems.first()->row();
            if (row < m_currentPackages.size()) {
                const Package& package = m_currentPackages[row];
                
                // 获取收件人和发件人信息
                QString receiverInfo = "未知用户";
                QString senderInfo = "未知用户";
                
                if (m_authService) {
                    auto receiver = m_authService->findById(package.receiver());
                    if (receiver) {
                        receiverInfo = QString("%1 (ID: %2)").arg(receiver->username()).arg(receiver->userId());
                    }
                    
                    auto sender = m_authService->findById(package.sender());
                    if (sender) {
                        senderInfo = QString("%1 (ID: %2)").arg(sender->username()).arg(sender->userId());
                    }
                }
                
                // 更新右键菜单项的文本，显示用户名和ID
                m_viewDetailsAction->setText(QString("查看详情 - 收件人: %1, 发件人: %2").arg(receiverInfo).arg(senderInfo));
                
                // 根据用户权限控制菜单项的可用性 - 使用新的基于数据库的权限检查
                bool canManagePackages = m_authService && m_authService->hasPackageManagePermission();
                bool canPickupPackages = m_authService && m_authService->hasPackagePickupPermission();
                
                // 查看详情：有包裹查看权限的用户都可以使用
                m_viewDetailsAction->setEnabled(canPickupPackages);
                if (!canPickupPackages) {
                    m_viewDetailsAction->setText("查看详情 (权限不足)");
                } else {
                    m_viewDetailsAction->setText(QString("查看详情 - 收件人: %1, 发件人: %2").arg(receiverInfo).arg(senderInfo));
                }
                
                // 更新状态：只有有包裹管理权限的用户可以使用
                m_updateStatusAction->setEnabled(canManagePackages);
                if (!canManagePackages) {
                    m_updateStatusAction->setText("更新状态 (权限不足)");
                } else {
                    m_updateStatusAction->setText("更新状态");
                }
                
                // 删除：只有有包裹管理权限的用户可以使用
                m_deleteAction->setEnabled(canManagePackages);
                if (!canManagePackages) {
                    m_deleteAction->setText("删除 (权限不足)");
                } else {
                    m_deleteAction->setText("删除");
                }
            }
        }
        
        m_contextMenu->exec(ui->packageTable->mapToGlobal(pos));
    }
}

// 槽函数实现
void PackageWidget::searchPackages() {
    if (!m_currentUser) {
        qWarning() << "用户未登录，无法搜索包裹";
        showOperationResult(false, "请先登录");
        return;
    }
    
    if (m_isLoading) return;
    m_isLoading = true;
    
    // 获取搜索条件
    QString searchText = ui->searchEdit->text().trimmed();
    QString statusText = ui->statusFilter->currentText();
    QString typeText = ui->typeFilter->currentText();
    QString companyText = ui->companyFilter->currentText();
    
    // 转换状态筛选条件
    int statusFilter = -1;  // -1表示不筛选
    if (statusText == "待取件") {
        statusFilter = Package::ReadyForPick;
    } else if (statusText == "已取件") {
        statusFilter = Package::Collected;
    } else if (statusText == "异常件") {
        statusFilter = Package::Anomaly;
    }
    
    // 转换类型筛选条件
    QString typeFilter = (typeText == "全部类型") ? QString() : typeText;
    
    // 根据搜索条件显示不同提示
    QString searchHint;
    if (!searchText.isEmpty()) {
        searchHint = QString("正在搜索快递单号: %1").arg(searchText);
    } else {
        QStringList filters;
        if (statusFilter != -1) filters << QString("状态: %1").arg(statusText);
        if (!typeFilter.isEmpty()) filters << QString("类型: %1").arg(typeText);
        if (companyText != "全部") filters << QString("公司: %1").arg(companyText);
        
        if (filters.isEmpty()) {
            searchHint = "正在获取所有数据...";
        } else {
            searchHint = QString("正在筛选 (%1)...").arg(filters.join(", "));
        }
    }
    
    showOperationResult(true, searchHint);
    
    try {
        // 调用服务层的搜索方法
        QList<Package> packages = m_packageService->searchPackages(
            m_currentUser, 
            searchText,           // 快递单号搜索
            statusFilter,         // 状态筛选
            typeFilter,           // 类型筛选
            companyText           // 公司筛选
        );
        
        // 清除旧数据
        ui->packageTable->setRowCount(0);
        m_currentPackages.clear();
        
        // 填充搜索结果
        m_currentPackages = packages;
        loadPackagesToTable(packages);
        
        // 更新统计信息
        updateStatistics(packages);
        
        // 更新总记录数显示
        ui->totalRecordsLabel->setText(QString("总记录数: %1").arg(packages.size()));
        ui->pageInfoLabel->setText(QString("共 %1 条记录").arg(packages.size()));
        
        // 显示搜索结果
        if (packages.isEmpty()) {
            if (!searchText.isEmpty()) {
                showOperationResult(false, QString("未找到快递单号包含 '%1' 的快件").arg(searchText));
            } else {
                showOperationResult(false, "未找到符合筛选条件的快件");
            }
        } else {
            showOperationResult(true, QString("找到 %1 条符合条件的记录").arg(packages.size()));
        }
        
    } catch (const std::exception& e) {
        showOperationResult(false, QString("搜索失败: %1").arg(e.what()));
    }
    
    m_isLoading = false;
}

void PackageWidget::createNewPackage() {
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasPackageManagePermission()) {
        showOperationResult(false, "您没有权限创建新快件");
        return;
    }

    if (!m_authService) {
        showOperationResult(false, "认证服务未初始化");
        return;
    }

    // 创建对话框 - 符合全局暗色主题
    QDialog dialog(this);
    dialog.setWindowTitle("新建快件");
    dialog.setModal(true);
    dialog.resize(450, 450);  // 稍微增加高度以容纳新的单选按钮
    dialog.setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QLineEdit, QComboBox, QDoubleSpinBox {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "    min-height: 20px;"
        "}"
        "QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus {"
        "    border: 2px solid #0078d4;"
        "    background-color: #484848;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    background-color: #555555;"
        "}"
        "QComboBox::down-arrow {"
        "    border: none;"
        "}"
        "QLineEdit:read-only {"
        "    background-color: #555555;"
        "    color: #cccccc;"
        "}"
        "QRadioButton {"
        "    color: #ffffff;"
        "    font-size: 13px;"
        "}"
        "QRadioButton::indicator {"
        "    width: 18px;"
        "    height: 18px;"
        "    border-radius: 9px;"
        "    border: 2px solid #555555;"
        "    background-color: #404040;"
        "}"
        "QRadioButton::indicator:checked {"
        "    background-color: #0078d4;"
        "    border-color: #0078d4;"
        "}"
        );

    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // 标题
    QLabel* titleLabel = new QLabel("创建新快件");
    titleLabel->setStyleSheet(
        "font-size: 18px; font-weight: bold; color: #ffffff; "
        "margin-bottom: 15px; text-align: center;"
        );
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    // 表单区域
    QFormLayout* formLayout = new QFormLayout();
    formLayout->setVerticalSpacing(12);
    formLayout->setHorizontalSpacing(10);

    // 快件类型选择
    QComboBox* typeCombo = new QComboBox();
    typeCombo->addItem("普通件 (Regular)", "Regular");
    typeCombo->addItem("生鲜件 (Fresh)", "Fresh");
    typeCombo->addItem("贵重件 (Valuable)", "Valuable");
    typeCombo->addItem("文件件 (Document)", "Document");
    typeCombo->setCurrentIndex(0);
    formLayout->addRow("快件类型:", typeCombo);

    // 快递公司选择
    QComboBox* companyCombo = new QComboBox();
    companyCombo->addItem("圆通快递", "圆通");
    companyCombo->addItem("顺丰快递", "顺丰");
    companyCombo->addItem("中通快递", "中通");
    companyCombo->setCurrentIndex(0);
    formLayout->addRow("快递公司:", companyCombo);

    // 重量输入
    QDoubleSpinBox* weightSpinBox = new QDoubleSpinBox();
    weightSpinBox->setRange(0.1, 999.9);
    weightSpinBox->setValue(1.0);
    weightSpinBox->setSuffix(" kg");
    weightSpinBox->setDecimals(1);
    formLayout->addRow("包裹重量:", weightSpinBox);

    // 搜索方式选择单选按钮
    QHBoxLayout* searchTypeLayout = new QHBoxLayout();
    QRadioButton* searchByIdRadio = new QRadioButton("使用用户ID搜索");
    QRadioButton* searchByNameRadio = new QRadioButton("使用用户名搜索");
    
    // 创建按钮组确保互斥
    QButtonGroup* searchButtonGroup = new QButtonGroup();
    searchButtonGroup->addButton(searchByIdRadio, 0);
    searchButtonGroup->addButton(searchByNameRadio, 1);
    
    searchByIdRadio->setChecked(true); // 默认使用ID搜索
    searchTypeLayout->addWidget(searchByIdRadio);
    searchTypeLayout->addWidget(searchByNameRadio);
    formLayout->addRow("搜索方式:", searchTypeLayout);

    // 收件人输入
    QLineEdit* receiverEdit = new QLineEdit();
    receiverEdit->setPlaceholderText("请输入收件人用户ID");
    formLayout->addRow("收件人:", receiverEdit);

    // 收件人信息显示区域
    QLabel* receiverInfoLabel = new QLabel("请输入收件人信息以查看用户详情");
    receiverInfoLabel->setStyleSheet(
        "color: #888888; font-style: italic; padding: 8px; "
        "background-color: #3c3c3c; border-radius: 4px;"
        );
    receiverInfoLabel->setWordWrap(true);
    formLayout->addRow("收件人信息:", receiverInfoLabel);

    // 当前操作人显示 - 使用PackageService的角色转换函数
    QLineEdit* operatorEdit = new QLineEdit();
    QString currentUserRole = m_packageService->roleIdToString(m_currentUser->role());
    operatorEdit->setText(QString("%1 (ID: %2) - %3")
                              .arg(m_currentUser->username())
                              .arg(m_currentUser->userId())
                              .arg(currentUserRole));
    operatorEdit->setReadOnly(true);
    formLayout->addRow("操作员:", operatorEdit);

    mainLayout->addLayout(formLayout);

    // 说明文字
    QLabel* noteLabel = new QLabel("注意：快件单号和取件码将根据系统规则自动生成");
    noteLabel->setStyleSheet(
        "color: #0078d4; font-size: 12px; margin: 10px 0; "
        "text-align: center; font-style: italic;"
        );
    noteLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(noteLabel);

    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);

    QPushButton* okButton = new QPushButton("创建快件");
    QPushButton* cancelButton = new QPushButton("取消");

    okButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #0078d4; color: white; border: none; "
        "    border-radius: 6px; padding: 10px 20px; font-weight: bold;"
        "    font-size: 14px; min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
        "QPushButton:pressed { background-color: #005a9e; }"
        "QPushButton:disabled { background-color: #555555; color: #888888; }"
        );

    cancelButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #666666; color: #ffffff; border: none; "
        "    border-radius: 6px; padding: 10px 20px; font-size: 14px; min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #777777; }"
        "QPushButton:pressed { background-color: #555555; }"
        );

    buttonLayout->addStretch();
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(okButton);
    mainLayout->addLayout(buttonLayout);

    // 搜索方式切换逻辑 - 使用单选按钮的信号
    auto updateSearchMode = [=]() {
        if (searchByIdRadio->isChecked()) {
            receiverEdit->setPlaceholderText("请输入收件人用户ID");
        } else if (searchByNameRadio->isChecked()) {
            receiverEdit->setPlaceholderText("请输入收件人用户名");
        }
        receiverEdit->clear();
        receiverInfoLabel->setText("请输入收件人信息以查看用户详情");
        receiverInfoLabel->setStyleSheet(
            "color: #888888; font-style: italic; padding: 8px; "
            "background-color: #3c3c3c; border-radius: 4px;"
        );
        okButton->setEnabled(false);
    };

    connect(searchByIdRadio, &QRadioButton::toggled, [=](bool checked) {
        if (checked) updateSearchMode();
    });
    connect(searchByNameRadio, &QRadioButton::toggled, [=](bool checked) {
        if (checked) updateSearchMode();
    });

    // 实时验证收件人信息 - 支持用户名和ID双逻辑，使用AuthService
    connect(receiverEdit, &QLineEdit::textChanged, [=](const QString& text) {
        if (text.trimmed().isEmpty()) {
            receiverInfoLabel->setText("请输入收件人信息以查看用户详情");
            receiverInfoLabel->setStyleSheet(
                "color: #888888; font-style: italic; padding: 8px; "
                "background-color: #3c3c3c; border-radius: 4px;"
                );
            okButton->setEnabled(false);
            return;
        }

        std::shared_ptr<User> receiver = nullptr;
        
        if (searchByIdRadio->isChecked()) {
            // 使用ID搜索
            bool ok;
            int receiverId = text.trimmed().toInt(&ok);
            if (!ok || receiverId <= 0) {
                receiverInfoLabel->setText("❌ 收件人ID必须是正整数");
                receiverInfoLabel->setStyleSheet(
                    "color: #e74c3c; padding: 8px; "
                    "background-color: #3c3c3c; border-radius: 4px;"
                    );
                okButton->setEnabled(false);
                return;
            }
            receiver = m_authService->findById(receiverId);
        } else if (searchByNameRadio->isChecked()) {
            // 使用用户名搜索
            QString username = text.trimmed();
            if (username.length() < 2) {
                receiverInfoLabel->setText("❌ 用户名至少需要2个字符");
                receiverInfoLabel->setStyleSheet(
                    "color: #e74c3c; padding: 8px; "
                    "background-color: #3c3c3c; border-radius: 4px;"
                    );
                okButton->setEnabled(false);
                return;
            }
            // 通过AuthService查找用户，不直接调用UserDao
            receiver = m_authService->findByUsername(username);
        }

        if (!receiver) {
            QString errorMsg = searchByIdRadio->isChecked() ? 
                "❌ 收件人不存在，请检查用户ID" : 
                "❌ 收件人不存在，请检查用户名";
            receiverInfoLabel->setText(errorMsg);
            receiverInfoLabel->setStyleSheet(
                "color: #e74c3c; padding: 8px; "
                "background-color: #3c3c3c; border-radius: 4px;"
                );
            okButton->setEnabled(false);
        } else {
            // 使用PackageService的角色转换函数显示收件人角色
            QString receiverRole = m_packageService->roleIdToString(receiver->role());
            receiverInfoLabel->setText(QString("✅ %1 (ID: %2, 电话: %3) - %4")
                                           .arg(receiver->username())
                                           .arg(receiver->userId())
                                           .arg(receiver->phone())
                                           .arg(receiverRole));
            receiverInfoLabel->setStyleSheet(
                "color: #27ae60; padding: 8px; "
                "background-color: #3c3c3c; border-radius: 4px;"
                );
            okButton->setEnabled(true);
        }
    });

    // 连接按钮信号
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

    // 初始状态
    okButton->setEnabled(false);

    // 显示对话框
    if (dialog.exec() == QDialog::Accepted) {
        // 最终验证
        QString receiverText = receiverEdit->text().trimmed();
        if (receiverText.isEmpty()) {
            showOperationResult(false, "请输入收件人信息");
            return;
        }

        std::shared_ptr<User> receiver = nullptr;
        
        if (searchByIdRadio->isChecked()) {
            bool ok;
            int receiverId = receiverText.toInt(&ok);
            if (!ok || receiverId <= 0) {
                showOperationResult(false, "收件人ID必须是正整数");
                return;
            }
            receiver = m_authService->findById(receiverId);
        } else if (searchByNameRadio->isChecked()) {
            // 使用AuthService而不是直接调用UserDao
            receiver = m_authService->findByUsername(receiverText);
        }

        if (!receiver) {
            showOperationResult(false, "收件人不存在，请检查输入信息");
            return;
        }

        // 创建Package对象 - 不设置trackingNo，由service层生成
        Package newPackage;
        newPackage.setType(typeCombo->currentData().toString());
        newPackage.setWeight(static_cast<float>(weightSpinBox->value()));
        newPackage.setStatus(Package::ReadyForPick);
        newPackage.setReceiver(receiver->userId());
        newPackage.setSender(m_currentUser->userId());
        newPackage.setCreatedAt(QDateTime::currentDateTime()); // 自动获取当前时间

        // 显示创建中的提示
        showOperationResult(true, "正在创建快件，请稍候...");
        QApplication::processEvents(); // 刷新UI

        // 获取用户选择的快递公司
        QString selectedCompany = companyCombo->currentData().toString();
        qDebug() << "用户选择的快递公司:" << selectedCompany;

        // 调用PackageService创建快件 - 使用指定快递公司的方法
        Package result = m_packageService->createPackageByCompany(newPackage, selectedCompany);

        if (!result.trackingNo().isEmpty()) {
            // 创建成功
            QString currentUserRole = m_packageService->roleIdToString(m_currentUser->role());
            QString receiverRole = m_packageService->roleIdToString(receiver->role());

            showOperationResult(true,
                                QString("✅ 快件创建成功！\n"
                                        "快件单号: %1\n"
                                        "取件码: %2\n"
                                        "快递公司: %3\n"
                                        "收件人: %4")
                                    .arg(result.trackingNo())
                                    .arg(result.pickupCode())
                                    .arg(companyCombo->currentText())
                                    .arg(receiver->username()));

            // 刷新快件列表
            refreshPackageList();
        }
    }
}

void PackageWidget::onSearchTextChanged() {
    // 可选：实现实时搜索
}

void PackageWidget::onStatusFilterChanged() {
    refreshPackageList();
}

void PackageWidget::onTypeFilterChanged() {
    refreshPackageList();
}

void PackageWidget::onCompanyFilterChanged() {
    // 更新当前快递公司筛选条件
    m_currentCompanyFilter = ui->companyFilter->currentText();
    qDebug() << "快递公司筛选已变更为:" << m_currentCompanyFilter;
    
    // 刷新包裹列表
    refreshPackageList();
    
    // 单独更新统计信息（确保统计信息反映筛选条件）
    updateStatistics(m_currentPackages);
}

void PackageWidget::onStatisticsCompanyFilterChanged() {
    // 获取统计筛选条件
    QString statisticsCompanyFilter = ui->statisticsCompanyFilter->currentText();
    qDebug() << "统计信息快递公司筛选已变更为:" << statisticsCompanyFilter;
    
    // 独立更新统计信息，不影响当前包裹列表
    QHash<Package::Status, int> statusStats;
    
    // 如果是普通用户，统计信息不受筛选影响（仍显示用户自己的所有包裹）
    if (m_currentUser && m_currentUser->role() == User::Customer) {
        updateStatistics(m_currentPackages);
    } else {
        // 对于管理员用户，使用StatsService的按快递公司筛选方法
        statusStats = m_statsService->getPackageStatusStatsByCompany(statisticsCompanyFilter);
        
        int totalCount = 0;
        int pendingCount = statusStats.value(Package::ReadyForPick, 0);
        int collectedCount = statusStats.value(Package::Collected, 0);
        int anomalyCount = statusStats.value(Package::Anomaly, 0);
        
        // 计算总数
        for (auto it = statusStats.begin(); it != statusStats.end(); ++it) {
            totalCount += it.value();
        }
        
        // 直接更新统计标签
        ui->totalCountLabel->setText(QString("总数量: %1").arg(totalCount));
        ui->pendingCountLabel->setText(QString("待取件: %1").arg(pendingCount));
        ui->collectedCountLabel->setText(QString("已取件: %1").arg(collectedCount));
        ui->anomalyCountLabel->setText(QString("异常件: %1").arg(anomalyCount));
    }
}

void PackageWidget::batchUpdateStatus() {
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasPackageManagePermission()) {
        showOperationResult(false, "您没有权限进行批量更新");
        return;
    }
    
    QList<Package> selectedPackages = getSelectedPackages();
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "请先选择要批量更新的快件");
        return;
    }
    
    // 创建批量更新对话框
    createBatchUpdateDialog(selectedPackages);
}

void PackageWidget::quickCollectPackage() {
    // 权限检查 - 使用新的基于数据库的权限检查，取件功能需要包裹查看取件权限
    if (!m_authService || !m_authService->hasPackagePickupPermission()) {
        showOperationResult(false, "您没有权限使用快速取件功能");
        return;
    }
    
    // 创建快速取件对话框
    QDialog dialog(this);
    dialog.setWindowTitle("快速取件");
    dialog.setModal(true);
    dialog.resize(450, 350);
    dialog.setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QLineEdit {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 10px;"
        "    color: #ffffff;"
        "    font-size: 16px;"
        "    min-height: 25px;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid #0078d4;"
        "    background-color: #484848;"
        "}"
        "QPushButton {"
        "    background-color: #0078d4;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 12px 24px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    min-width: 100px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
        "QPushButton:pressed { background-color: #005a9e; }"
        "QPushButton:disabled { background-color: #555555; color: #888888; }"
    );
    
    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    
    // 标题
    QLabel* titleLabel = new QLabel("快速取件");
    titleLabel->setStyleSheet(
        "font-size: 20px; font-weight: bold; color: #0078d4; "
        "margin-bottom: 10px; text-align: center;"
    );
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // 当前用户信息
    QLabel* userLabel = new QLabel(QString("当前用户：%1 (%2)")
                                       .arg(m_currentUser->username())
                                       .arg(m_packageService->roleIdToString(m_currentUser->role())));
    userLabel->setStyleSheet("color: #cccccc; font-size: 12px; margin-bottom: 15px;");
    userLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(userLabel);
    
    // 取件码输入区域
    QLabel* codeLabel = new QLabel("请输入取件码：");
    codeLabel->setStyleSheet("font-weight: bold; color: #0078d4; margin-bottom: 5px;");
    mainLayout->addWidget(codeLabel);
    
    QLineEdit* codeEdit = new QLineEdit();
    codeEdit->setPlaceholderText("输入6位取件码");
    codeEdit->setMaxLength(6); // 限制取件码长度
    codeEdit->setAlignment(Qt::AlignCenter);
    codeEdit->setStyleSheet(codeEdit->styleSheet() + " font-family: 'Courier New'; letter-spacing: 2px;");
    mainLayout->addWidget(codeEdit);
    
    // 说明文字
    QLabel* noteLabel = new QLabel(
        "• 取件码为6位数字\n"
        "• 普通用户只能取自己的快件\n"
        "• 管理员和快递员可以取任何快件"
    );
    noteLabel->setStyleSheet(
        "color: #888888; font-size: 11px; margin: 10px 0; "
        "background-color: #3c3c3c; padding: 10px; border-radius: 4px;"
    );
    noteLabel->setWordWrap(true);
    mainLayout->addWidget(noteLabel);
    
    // 结果显示区域
    QLabel* resultLabel = new QLabel();
    resultLabel->setStyleSheet("margin: 10px 0; padding: 10px; border-radius: 4px;");
    resultLabel->setWordWrap(true);
    resultLabel->setAlignment(Qt::AlignCenter);
    resultLabel->setVisible(false);
    mainLayout->addWidget(resultLabel);
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(15);
    
    QPushButton* pickupButton = new QPushButton("立即取件");
    QPushButton* cancelButton = new QPushButton("取消");
    
    cancelButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #666666; color: #ffffff; border: none; "
        "    border-radius: 6px; padding: 12px 24px; font-size: 14px; min-width: 100px;"
        "}"
        "QPushButton:hover { background-color: #777777; }"
        "QPushButton:pressed { background-color: #555555; }"
    );
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(pickupButton);
    mainLayout->addLayout(buttonLayout);
    
    // 初始状态
    pickupButton->setEnabled(false);
    
    // 实时验证取件码输入
    connect(codeEdit, &QLineEdit::textChanged, [=](const QString& text) {
        bool isValid = text.length() == 6 && text.toLongLong() > 0;
        pickupButton->setEnabled(isValid);
        
        if (resultLabel->isVisible()) {
            resultLabel->setVisible(false);
        }
    });
    
    // 取件按钮点击事件
    connect(pickupButton, &QPushButton::clicked, [=, &dialog]() {
        QString pickupCode = codeEdit->text().trimmed();
        
        if (pickupCode.length() != 6) {
            resultLabel->setText("❌ 取件码必须为6位数字");
            resultLabel->setStyleSheet(
                "color: #e74c3c; background-color: #3c2929; border: 1px solid #e74c3c; "
                "margin: 10px 0; padding: 10px; border-radius: 4px;"
            );
            resultLabel->setVisible(true);
            return;
        }
        
        // 禁用按钮防止重复点击
        pickupButton->setEnabled(false);
        pickupButton->setText("取件中...");
        QApplication::processEvents();
        
        // 调用服务层执行取件
        QString trackingNo;
        QString result = m_packageService->quickPickupByCode(pickupCode, m_currentUser, trackingNo);
        
        if (result.isEmpty()) {
            // 取件成功
            resultLabel->setText(QString("✅ 取件成功！\n快件单号：%1").arg(trackingNo));
            resultLabel->setStyleSheet(
                "color: #27ae60; background-color: #2d3e2d; border: 1px solid #27ae60; "
                "margin: 10px 0; padding: 10px; border-radius: 4px; font-weight: bold;"
            );
            resultLabel->setVisible(true);
            
            // 刷新快件列表
            refreshPackageList();
            
            // 2秒后自动关闭对话框
            QTimer::singleShot(2000, &dialog, &QDialog::accept);
            
            pickupButton->setText("取件完成");
            pickupButton->setStyleSheet(
                "QPushButton {"
                "    background-color: #27ae60; color: white; border: none; "
                "    border-radius: 6px; padding: 12px 24px; font-weight: bold; "
                "    font-size: 14px; min-width: 100px;"
                "}"
            );
        } else {
            // 取件失败
            resultLabel->setText(QString("❌ %1").arg(result));
            resultLabel->setStyleSheet(
                "color: #e74c3c; background-color: #3c2929; border: 1px solid #e74c3c; "
                "margin: 10px 0; padding: 10px; border-radius: 4px;"
            );
            resultLabel->setVisible(true);
            
            // 恢复按钮状态
            pickupButton->setText("重新取件");
            pickupButton->setEnabled(true);
        }
    });
    
    // 取消按钮
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    
    // 回车键快速取件
    connect(codeEdit, &QLineEdit::returnPressed, [=]() {
        if (pickupButton->isEnabled()) {
            pickupButton->click();
        }
    });
    
    // 自动聚焦到输入框
    codeEdit->setFocus();
    
    // 显示对话框
    dialog.exec();
}

void PackageWidget::goToFirstPage() {
    // 分页功能已移除
}

void PackageWidget::goToPrevPage() {
    // 分页功能已移除
}

void PackageWidget::goToNextPage() {
    // 分页功能已移除
}

void PackageWidget::goToLastPage() {
    // 分页功能已移除
}

void PackageWidget::showPackageDetails() {
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasPackagePickupPermission()) {
        showOperationResult(false, "您没有权限查看快件详情");
        return;
    }
    
    QList<Package> selectedPackages = getSelectedPackages();
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "请先选择要查看详情的快件");
        return;
    }
    
    const Package& package = selectedPackages.first();
    
    // 创建详情对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowTitle("快件详情");
    dialog->setModal(true);
    dialog->resize(500, 400);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QPushButton {"
        "    background-color: #0078d4;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 10px 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
    );
    
    QVBoxLayout* mainLayout = new QVBoxLayout(dialog);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    
    // 获取收件人和发件人信息
    QString receiverInfo = "未知用户";
    QString senderInfo = "未知用户";
    
    if (m_authService) {
        auto receiver = m_authService->findById(package.receiver());
        if (receiver) {
            receiverInfo = QString("%1 (ID: %2, 电话: %3)")
                           .arg(receiver->username())
                           .arg(receiver->userId())
                           .arg(receiver->phone());
        }
        
        auto sender = m_authService->findById(package.sender());
        if (sender) {
            senderInfo = QString("%1 (ID: %2, 电话: %3)")
                         .arg(sender->username())
                         .arg(sender->userId())
                         .arg(sender->phone());
        }
    }
    
    // 详情内容
    QLabel* detailsLabel = new QLabel(QString(
        "<h2 style='color: #0078d4; text-align: center;'>快件详情</h2>"
        "<hr style='border: 1px solid #555555;'>"
        "<p><b>快件单号：</b>%1</p>"
        "<p><b>取件码：</b><span style='color: #0078d4; font-weight: bold;'>%2</span></p>"
        "<p><b>快件类型：</b>%3</p>"
        "<p><b>重量：</b>%4 kg</p>"
        "<p><b>状态：</b><span style='color: %5;'>%6</span></p>"
        "<p><b>货架位置：</b>%7</p>"
        "<p><b>收件人：</b>%8</p>"
        "<p><b>发件人：</b>%9</p>"
        "<p><b>创建时间：</b>%10</p>"
    ).arg(package.trackingNo())
     .arg(package.pickupCode())
     .arg(package.type())
     .arg(package.weight(), 0, 'f', 1)
     .arg(package.status() == Package::ReadyForPick ? "#ff9800" : 
          package.status() == Package::Collected ? "#4caf50" : "#f44336")
     .arg(getStatusText(package.status()))
     .arg(package.locationCode().isEmpty() ? "无位置" : package.locationCode())
     .arg(receiverInfo)
     .arg(senderInfo)
     .arg(package.createdAt().toString("yyyy-MM-dd hh:mm:ss")));
    
    detailsLabel->setWordWrap(true);
    detailsLabel->setAlignment(Qt::AlignLeft);
    mainLayout->addWidget(detailsLabel);
    
    // 关闭按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* closeButton = new QPushButton("关闭");
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);
    mainLayout->addLayout(buttonLayout);
    
    connect(closeButton, &QPushButton::clicked, dialog, &QDialog::accept);
    
    dialog->exec();
}

void PackageWidget::updatePackageStatus() {
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasPackageManagePermission()) {
        showOperationResult(false, "您没有权限更新快件状态");
        return;
    }
    
    QList<Package> selectedPackages = getSelectedPackages();
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "请先选择一个或多个快件");
        return;
    }
    
    // 如果选中多个包裹，显示批量更新对话框
    if (selectedPackages.size() > 1) {
        createBatchUpdateDialog(selectedPackages);
        return;
    }
    
    // 单个包裹更新逻辑
    const Package& package = selectedPackages.first();
    
    // 检查状态转换限制：已取件的包裹不能更新为其他状态
    if (package.status() == Package::Collected) {
        QMessageBox warningBox(this);
        warningBox.setWindowTitle("状态更新限制");
        warningBox.setIcon(QMessageBox::Warning);
        warningBox.setText("已取件的快件状态不可修改");
        warningBox.setDetailedText(QString(
            "快件 %1 当前状态为已取件。\n"
            "已取件的快件状态不能修改为其他状态。\n"
            "如需处理特殊情况，请联系管理员。"
        ).arg(package.trackingNo()));
        
        warningBox.setStyleSheet(
            "QMessageBox {"
            "    background-color: #2b2b2b; color: #ffffff;"
            "}"
            "QMessageBox QPushButton {"
            "    background-color: #0078d4; color: white; border: none; "
            "    border-radius: 4px; padding: 8px 16px; min-width: 80px;"
            "}"
            "QMessageBox QPushButton:hover { background-color: #106ebe; }"
        );
        
        warningBox.exec();
        return;
    }
    
    // 创建状态选择对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowTitle("更新快件状态");
    dialog->setModal(true);
    dialog->resize(350, 300);
    dialog->setAttribute(Qt::WA_DeleteOnClose); // 自动删除
    dialog->setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QComboBox {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "    min-height: 30px;"
        "}"
        "QComboBox:focus {"
        "    border-color: #0078d4;"
        "}"
        "QPushButton {"
        "    background-color: #0078d4;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 10px 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
        "QPushButton:pressed { background-color: #005a9e; }"
    );
    
    QVBoxLayout* mainLayout = new QVBoxLayout(dialog);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    
    // 标题
    QLabel* titleLabel = new QLabel(QString("更新快件状态: %1").arg(package.trackingNo()));
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ffffff;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // 当前状态显示
    QLabel* currentStatusLabel = new QLabel(QString("当前状态: %1").arg(getStatusText(package.status())));
    currentStatusLabel->setStyleSheet("color: #cccccc; font-size: 13px;");
    currentStatusLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(currentStatusLabel);
    
    // 状态选择
    QLabel* selectLabel = new QLabel("选择新状态:");
    mainLayout->addWidget(selectLabel);
    
    QComboBox* statusCombo = new QComboBox();
    
    // 添加状态选项
    statusCombo->addItem("待取件", static_cast<int>(Package::ReadyForPick));
    statusCombo->addItem("已取件", static_cast<int>(Package::Collected));
    statusCombo->addItem("异常件", static_cast<int>(Package::Anomaly));
    
    // 默认选中当前状态
    for (int i = 0; i < statusCombo->count(); ++i) {
        if (statusCombo->itemData(i).toInt() == static_cast<int>(package.status())) {
            statusCombo->setCurrentIndex(i);
            break;
        }
    }
    
    mainLayout->addWidget(statusCombo);
    
    // 添加警告信息（针对已取件状态）
    QLabel* warningLabel = new QLabel();
    warningLabel->setStyleSheet("color: #e74c3c; font-size: 12px; font-weight: bold;");
    warningLabel->setWordWrap(true);
    warningLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(warningLabel);
    
    // 状态变化时的警告提示
    auto updateWarning = [=]() {
        Package::Status newStatus = static_cast<Package::Status>(statusCombo->currentData().toInt());
        if (newStatus == Package::Collected) {
            warningLabel->setText("⚠️ 警告：更新为已取件后，这些快件将无法再次修改状态！");
            warningLabel->setVisible(true);
        } else {
            warningLabel->setVisible(false);
        }
    };
    
    connect(statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), updateWarning);
    updateWarning(); // 初始化警告
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* confirmButton = new QPushButton("确认更新");
    QPushButton* cancelButton = new QPushButton("取消");
    cancelButton->setObjectName("cancelButton");
    
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(confirmButton);
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号
    connect(confirmButton, &QPushButton::clicked, [this, dialog, statusCombo, package]() {
        Package::Status newStatus = static_cast<Package::Status>(statusCombo->currentData().toInt());
        
        if (newStatus == package.status()) {
            showOperationResult(false, "状态未发生变化");
            dialog->accept();
            return;
        }
        
        // 如果要更新为已取件，显示额外确认对话框
        if (newStatus == Package::Collected) {
            QMessageBox confirmBox(dialog);
            confirmBox.setWindowTitle("确认更新为已取件");
            confirmBox.setIcon(QMessageBox::Question);
            confirmBox.setText("您确定要将此快件标记为已取件吗？");
            confirmBox.setDetailedText(QString(
                "快件：%1\n"
                "当前状态：%2\n\n"
                "⚠️ 重要提醒：\n"
                "• 更新为已取件后，该快件将无法再次修改状态\n"
                "• 如果快件占用货架位置，将自动释放\n"
                "• 此操作不可撤销，请确认快件确实已被取走"
            ).arg(package.trackingNo()).arg(getStatusText(package.status())));
            
            confirmBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
            confirmBox.setDefaultButton(QMessageBox::No);
            confirmBox.button(QMessageBox::Yes)->setText("确认已取件");
            confirmBox.button(QMessageBox::No)->setText("取消");
            
            confirmBox.setStyleSheet(
                "QMessageBox {"
                "    background-color: #2b2b2b; color: #ffffff;"
                "}"
                "QMessageBox QPushButton {"
                "    background-color: #0078d4; color: white; border: none; "
                "    border-radius: 4px; padding: 8px 16px; min-width: 80px;"
                "}"
                "QMessageBox QPushButton:hover { background-color: #106ebe; }"
                "QMessageBox QPushButton[text='确认已取件'] {"
                "    background-color: #27ae60;"
                "}"
                "QMessageBox QPushButton[text='确认已取件']:hover {"
                "    background-color: #229954;"
                "}"
            );
            
            if (confirmBox.exec() != QMessageBox::Yes) {
                return;
            }
        }
        
        // 根据新状态执行相应的更新逻辑
        bool success = false;
        
        if (newStatus == Package::Anomaly) {
            // 更新为异常状态时，需要填写异常原因
            QString reason = showAnomalyReasonDialog(QStringList() << package.trackingNo());
            if (reason.isEmpty()) {
                return; // 用户取消或原因无效
            }
            
            // 防误触警告
            QMessageBox::StandardButton reply = QMessageBox::question(
                this, "确认标记异常", 
                QString("确定要将快件 %1 标记为异常吗？\n异常原因：%2\n\n此操作将释放该快件的货架位置。")
                .arg(package.trackingNo()).arg(reason),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);
            
            if (reply != QMessageBox::Yes) {
                return; // 用户取消
            }
            
            success = updatePackageToAnomaly(package.trackingNo(), reason);
        } else {
            // 其他状态正常更新（包括已取件状态）
            success = m_packageService->updateStatus(package.trackingNo(), newStatus);
        }
        
        if (success) {
            // 发射状态变化信号
            emit packageStatusChanged(package.trackingNo(), package.status(), newStatus);
            showOperationResult(true, QString("快件 %1 状态更新成功").arg(package.trackingNo()));
            refreshPackageList();
            dialog->accept();
        } else {
            showOperationResult(false, "状态更新失败，请重试");
        }
    });
    
    connect(cancelButton, &QPushButton::clicked, dialog, &QDialog::reject);
    
    dialog->show();
}

void PackageWidget::deletePackage() {
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasPackageManagePermission()) {
        showOperationResult(false, "您没有权限删除快件");
        return;
    }
    
    // 获取选中的快件
    QList<Package> selectedPackages = getSelectedPackages();
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "请先选择要删除的快件");
        return;
    }
    
    // 如果选中多个快件，进行批量删除
    if (selectedPackages.size() > 1) {
        performBatchDelete(selectedPackages);
        return;
    }
    
    // 单个快件删除
    const Package& package = selectedPackages.first();
    
    // 创建确认删除对话框
    QMessageBox confirmBox(this);
    confirmBox.setWindowTitle("确认删除快件");
    confirmBox.setIcon(QMessageBox::Warning);
    confirmBox.setText("您确定要删除这个快件吗？");
    
    // 获取收件人信息
    QString receiverInfo = "未知用户";
    if (m_authService) {
        auto receiver = m_authService->findById(package.receiver());
        if (receiver) {
            receiverInfo = QString("%1 (ID: %2)").arg(receiver->username()).arg(receiver->userId());
        }
    }
    
    QString detailText = QString(
        "快件详情：\n"
        "快件单号：%1\n"
        "收件人：%2\n"
        "状态：%3\n"
        "位置：%4\n"
        "创建时间：%5\n\n"
        "⚠️ 警告：删除操作不可撤销！\n"
        "如果快件未取件，将自动释放货架位置。"
    ).arg(package.trackingNo())
     .arg(receiverInfo)
     .arg(getStatusText(package.status()))
     .arg(package.locationCode().isEmpty() ? "无位置" : package.locationCode())
     .arg(package.createdAt().toString("yyyy-MM-dd hh:mm:ss"));
    
    confirmBox.setDetailedText(detailText);
    confirmBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    confirmBox.setDefaultButton(QMessageBox::No);
    
    // 设置按钮文本
    confirmBox.button(QMessageBox::Yes)->setText("确认删除");
    confirmBox.button(QMessageBox::No)->setText("取消");
    
    // 设置样式
    confirmBox.setStyleSheet(
        "QMessageBox {"
        "    background-color: #2b2b2b; color: #ffffff;"
        "}"
        "QMessageBox QPushButton {"
        "    background-color: #0078d4; color: white; border: none; "
        "    border-radius: 4px; padding: 8px 16px; min-width: 80px;"
        "}"
        "QMessageBox QPushButton:hover { background-color: #106ebe; }"
        "QMessageBox QPushButton[text='确认删除'] {"
        "    background-color: #e74c3c;"
        "}"
        "QMessageBox QPushButton[text='确认删除']:hover {"
        "    background-color: #c0392b;"
        "}"
    );
    
    // 显示确认对话框
    int result = confirmBox.exec();
    
    if (result == QMessageBox::Yes) {
        // 显示删除进度
        ui->progressBar->setVisible(true);
        ui->statusLabel->setText("正在删除快件...");
        QApplication::processEvents();
        
        // 调用服务层删除快件
        bool success = m_packageService->deletePackage(package.trackingNo());
        
        ui->progressBar->setVisible(false);
        
        if (success) {
            showOperationResult(true, QString("快件 %1 删除成功").arg(package.trackingNo()));
            refreshPackageList();
        } else {
            showOperationResult(false, "删除失败，请重试");
        }
    }
}

void PackageWidget::showOperationResult(bool success, const QString& message) {
    // 更新状态标签
    if (ui->statusLabel) {
        ui->statusLabel->setText(message);
        
        // 根据成功/失败设置不同的样式（可选）
        if (success) {
            ui->statusLabel->setStyleSheet("color: #27ae60;"); // 绿色表示成功
        } else {
            ui->statusLabel->setStyleSheet("color: #e74c3c;"); // 红色表示失败
        }
        
        // 5秒后恢复默认状态
        QTimer::singleShot(5000, [this]() {
            if (ui->statusLabel && m_currentUser) {
                ui->statusLabel->setText("就绪");
                ui->statusLabel->setStyleSheet("color: #ffffff;"); // 恢复默认颜色
            }
        });
    }
    
    // 调试输出
    qDebug() << "操作结果:" << (success ? "成功" : "失败") << message;
}

void PackageWidget::printPackageLabel() {
    showOperationResult(false, "打印标签功能正在开发中");
}

void PackageWidget::createBatchUpdateDialog(const QList<Package>& selectedPackages) {
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "没有选中的快件");
        return;
    }
    
    // 过滤掉已取件的包裹
    QList<Package> validPackages;
    QList<Package> collectedPackages;
    
    for (const Package& pkg : selectedPackages) {
        if (pkg.status() == Package::Collected) {
            collectedPackages.append(pkg);
        } else {
            validPackages.append(pkg);
        }
    }
    
    if (validPackages.isEmpty()) {
        QMessageBox::information(this, "无法批量更新", "所有选中的快件都是已取件状态，无法修改");
        return;
    }
    
    // 创建批量更新对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowTitle("批量更新快件状态");
    dialog->setModal(true);
    dialog->resize(500, 600);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QComboBox {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "    min-height: 30px;"
        "}"
        "QTextEdit {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 12px;"
        "}"
        "QPushButton {"
        "    background-color: #0078d4;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 10px 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
    );
    
    QVBoxLayout* mainLayout = new QVBoxLayout(dialog);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    
    // 标题
    QLabel* titleLabel = new QLabel(QString("批量更新 %1 个快件的状态").arg(validPackages.size()));
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #ffffff;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // 如果有被排除的包裹，显示提示
    if (!collectedPackages.isEmpty()) {
        QLabel* excludeLabel = new QLabel(QString("已排除 %1 个已取件的快件").arg(collectedPackages.size()));
        excludeLabel->setStyleSheet("color: #e74c3c; font-size: 12px; font-style: italic;");
        excludeLabel->setAlignment(Qt::AlignCenter);
        mainLayout->addWidget(excludeLabel);
    }
    
    // 选中快件列表
    QLabel* listLabel = new QLabel("将要更新的快件:");
    listLabel->setStyleSheet("font-weight: bold; color: #0078d4;");
    mainLayout->addWidget(listLabel);
    
    QTextEdit* packageListText = new QTextEdit();
    packageListText->setMaximumHeight(120);
    packageListText->setReadOnly(true);
    
    QStringList packageInfo;
    for (const Package& pkg : validPackages) {
        packageInfo << QString("%1 - %2").arg(pkg.trackingNo()).arg(getStatusText(pkg.status()));
    }
    packageListText->setPlainText(packageInfo.join("\n"));
    mainLayout->addWidget(packageListText);
    
    // 新状态选择
    QLabel* newStatusLabel = new QLabel("选择新状态:");
    newStatusLabel->setStyleSheet("font-weight: bold; color: #0078d4; margin-top: 10px;");
    mainLayout->addWidget(newStatusLabel);
    
    QComboBox* newStatusCombo = new QComboBox();
    newStatusCombo->addItem("待取件", static_cast<int>(Package::ReadyForPick));
    newStatusCombo->addItem("已取件", static_cast<int>(Package::Collected));
    newStatusCombo->addItem("异常件", static_cast<int>(Package::Anomaly));
    mainLayout->addWidget(newStatusCombo);
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* confirmButton = new QPushButton("确认更新");
    QPushButton* cancelButton = new QPushButton("取消");
    
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(confirmButton);
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号
    connect(confirmButton, &QPushButton::clicked, [this, dialog, validPackages, newStatusCombo]() {
        Package::Status newStatus = static_cast<Package::Status>(newStatusCombo->currentData().toInt());
        performSelectedPackagesBatchUpdate(validPackages, newStatus);
        dialog->accept();
    });
    
    connect(cancelButton, &QPushButton::clicked, dialog, &QDialog::reject);
    
    dialog->show();
}

void PackageWidget::performSelectedPackagesBatchUpdate(const QList<Package>& selectedPackages, Package::Status newStatus) {
    QStringList failedList;
    int successCount = 0;
    int skipCount = 0;
    
    // 如果是批量更新为异常状态，需要先获取异常原因
    QString anomalyReason;
    if (newStatus == Package::Anomaly) {
        QStringList trackingNos;
        for (const Package& pkg : selectedPackages) {
            if (pkg.status() != newStatus) {
                trackingNos.append(pkg.trackingNo());
            }
        }
        
        if (trackingNos.isEmpty()) {
            showOperationResult(false, "所有选中的快件已经是异常状态");
            return;
        }
        
        anomalyReason = showAnomalyReasonDialog(trackingNos);
        if (anomalyReason.isEmpty()) {
            return; // 用户取消或原因无效
        }
    }
    
    // 显示进度
    ui->progressBar->setVisible(true);
    ui->statusLabel->setText("正在批量更新状态...");
    QApplication::processEvents();
    
    for (const Package& pkg : selectedPackages) {
        // 跳过状态相同的快件
        if (pkg.status() == newStatus) {
            skipCount++;
            continue;
        }
        
        // 调用服务层更新状态
        bool success = false;
        if (newStatus == Package::Anomaly) {
            success = updatePackageToAnomaly(pkg.trackingNo(), anomalyReason);
        } else {
            success = m_packageService->updateStatus(pkg.trackingNo(), newStatus);
        }
        
        if (success) {
            successCount++;
            // 发射状态变化信号
            emit packageStatusChanged(pkg.trackingNo(), pkg.status(), newStatus);
        } else {
            failedList << QString("失败: %1 - %2").arg(pkg.trackingNo()).arg(getStatusText(pkg.status()));
        }
        
        // 更新进度显示
        QApplication::processEvents();
    }
    
    ui->progressBar->setVisible(false);
    
    // 刷新列表和统计
    refreshPackageList();
    
    // 显示结果
    QString resultMsg = QString("批量更新完成\n"
                               "✅ 成功更新: %1 个\n"
                               "❌ 更新失败: %2 个\n"
                               "⏭️ 跳过(状态相同): %3 个")
                           .arg(successCount)
                           .arg(failedList.size())
                           .arg(skipCount);
    
    if (successCount > 0) {
        showOperationResult(true, QString("成功更新 %1 个快件").arg(successCount));
    } else {
        showOperationResult(false, "批量更新失败");
    }
}

void PackageWidget::performBatchDelete(const QList<Package>& selectedPackages) {
    if (selectedPackages.isEmpty()) {
        showOperationResult(false, "没有选中的快件");
        return;
    }
    
    // 创建确认删除对话框
    QMessageBox confirmBox(this);
    confirmBox.setWindowTitle("确认批量删除");
    confirmBox.setIcon(QMessageBox::Warning);
    confirmBox.setText(QString("您确定要删除这 %1 个快件吗？").arg(selectedPackages.size()));
    
    QStringList packageList;
    for (const Package& pkg : selectedPackages) {
        packageList << QString("%1 - %2").arg(pkg.trackingNo()).arg(getStatusText(pkg.status()));
    }
    
    QString detailText = QString(
        "将要删除的快件:\n%1\n\n"
        "⚠️ 警告：删除操作不可撤销！\n"
        "所有快件的货架位置将自动释放。"
    ).arg(packageList.join("\n"));
    
    confirmBox.setDetailedText(detailText);
    confirmBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    confirmBox.setDefaultButton(QMessageBox::No);
    
    // 设置按钮文本
    confirmBox.button(QMessageBox::Yes)->setText("确认批量删除");
    confirmBox.button(QMessageBox::No)->setText("取消");
    
    // 设置样式
    confirmBox.setStyleSheet(
        "QMessageBox {"
        "    background-color: #2b2b2b; color: #ffffff;"
        "}"
        "QMessageBox QPushButton {"
        "    background-color: #0078d4; color: white; border: none; "
        "    border-radius: 4px; padding: 8px 16px; min-width: 80px;"
        "}"
        "QMessageBox QPushButton:hover { background-color: #106ebe; }"
        "QMessageBox QPushButton[text='确认批量删除'] {"
        "    background-color: #e74c3c;"
        "}"
        "QMessageBox QPushButton[text='确认批量删除']:hover {"
        "    background-color: #c0392b;"
        "}"
    );
    
    // 显示确认对话框
    int result = confirmBox.exec();
    
    if (result == QMessageBox::Yes) {
        // 执行批量删除
        QStringList failedList;
        int successCount = 0;
        
        // 显示进度
        ui->progressBar->setVisible(true);
        ui->statusLabel->setText("正在批量删除快件...");
        QApplication::processEvents();
        
        for (const Package& pkg : selectedPackages) {
            // 调用服务层删除快件
            bool success = m_packageService->deletePackage(pkg.trackingNo());
            if (success) {
                successCount++;
            } else {
                failedList << QString("%1 - %2").arg(pkg.trackingNo()).arg(getStatusText(pkg.status()));
            }
            
            // 更新进度显示
            QApplication::processEvents();
        }
        
        ui->progressBar->setVisible(false);
        
        // 刷新列表和统计
        if (successCount > 0) {
            showOperationResult(true, QString("成功删除 %1 个快件").arg(successCount));
            refreshPackageList();
        } else {
            showOperationResult(false, "批量删除失败");
        }
        
        // 如果有失败的，显示详细结果
        if (!failedList.isEmpty()) {
            QString resultMsg = QString("批量删除完成\n"
                                       "✅ 成功删除: %1 个\n"
                                       "❌ 删除失败: %2 个")
                                   .arg(successCount)
                                   .arg(failedList.size());
            
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("批量删除结果");
            msgBox.setIcon(successCount > 0 ? QMessageBox::Information : QMessageBox::Warning);
            msgBox.setText(resultMsg);
            
            if (!failedList.isEmpty()) {
                msgBox.setDetailedText(QString("删除失败的快件:\n%1").arg(failedList.join("\n")));
            }
            
            msgBox.setStyleSheet(
                "QMessageBox {"
                "    background-color: #2b2b2b; color: #ffffff;"
                "}"
                "QMessageBox QPushButton {"
                "    background-color: #0078d4; color: white; border: none; "
                "    border-radius: 4px; padding: 8px 16px; min-width: 80px;"
                "}"
                "QMessageBox QPushButton:hover { background-color: #106ebe; }"
            );
            msgBox.exec();
        }
    }
}

QString PackageWidget::showAnomalyReasonDialog(const QStringList& trackingNos) {
    // 创建异常类型选择和备注输入对话框
    QDialog dialog(this);
    dialog.setWindowTitle("标记异常件");
    dialog.setModal(true);
    dialog.resize(450, 400);
    dialog.setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QComboBox {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "    min-height: 30px;"
        "}"
        "QTextEdit {"
        "    background-color: #404040;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-size: 14px;"
        "}"
        "QPushButton {"
        "    background-color: #0078d4;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    padding: 10px 20px;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    min-width: 80px;"
        "}"
        "QPushButton:hover { background-color: #106ebe; }"
    );
    
    QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    
    // 标题
    QLabel* titleLabel = new QLabel(QString("标记 %1 个快件为异常").arg(trackingNos.size()));
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ffffff;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // 快件列表
    QLabel* listLabel = new QLabel("快件单号:");
    mainLayout->addWidget(listLabel);
    
    QTextEdit* packageListText = new QTextEdit();
    packageListText->setMaximumHeight(80);
    packageListText->setReadOnly(true);
    packageListText->setPlainText(trackingNos.join(", "));
    mainLayout->addWidget(packageListText);
    
    // 异常类型选择
    QLabel* typeLabel = new QLabel("异常类型:");
    typeLabel->setStyleSheet("font-weight: bold; color: #0078d4; margin-top: 10px;");
    mainLayout->addWidget(typeLabel);
    
    QComboBox* typeCombo = new QComboBox();
    // 使用Anomaly领域模型中的getAllTypes方法
    QList<Anomaly::Type> availableTypes = Anomaly::getAllTypes();
    for (Anomaly::Type type : availableTypes) {
        typeCombo->addItem(Anomaly::getTypeText(type), static_cast<int>(type));
    }
    mainLayout->addWidget(typeCombo);
    
    // 备注输入（可选）
    QLabel* remarkLabel = new QLabel("备注（可选）:");
    remarkLabel->setStyleSheet("font-weight: bold; color: #0078d4; margin-top: 10px;");
    mainLayout->addWidget(remarkLabel);
    
    QTextEdit* remarkText = new QTextEdit();
    remarkText->setPlaceholderText("可选：请输入详细的异常情况说明...");
    remarkText->setMaximumHeight(100);
    mainLayout->addWidget(remarkText);
    
    // 说明文字
    QLabel* noteLabel = new QLabel("注意：异常类型为必选项，备注内容为可选项");
    noteLabel->setStyleSheet("color: #888888; font-size: 12px; font-style: italic;");
    noteLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(noteLabel);
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* confirmButton = new QPushButton("确认标记");
    QPushButton* cancelButton = new QPushButton("取消");
    
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(confirmButton);
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号
    connect(confirmButton, &QPushButton::clicked, [&dialog, typeCombo, remarkText]() {
        // 验证异常类型选择
        if (typeCombo->currentIndex() < 0) {
            QMessageBox::warning(&dialog, "输入错误", "请选择异常类型");
            return;
        }
        dialog.accept();
    });
    
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    
    // 显示对话框
    if (dialog.exec() == QDialog::Accepted) {
        // 使用Anomaly领域模型的方法创建格式化的reason字符串
        Anomaly::Type selectedType = static_cast<Anomaly::Type>(typeCombo->currentData().toInt());
        QString remark = remarkText->toPlainText().trimmed();
        return Anomaly::createReasonWithTypeAndRemark(selectedType, remark);
    }
    
    return QString(); // 用户取消
}

bool PackageWidget::updatePackageToAnomaly(const QString& trackingNo, const QString& reason) {
    // 使用AnomalyService来同时更新状态和创建异常记录
    bool success = AnomalyService::markPackageAsAnomaly(trackingNo, reason);
    if (success) {
        // 发射异常标记信号
        emit anomalyMarked(trackingNo, reason);
        qDebug() << "快件标记为异常成功:" << trackingNo << "原因:" << reason;
    } else {
        qWarning() << "快件标记为异常失败:" << trackingNo;
    }
    return success;
}

int PackageWidget::batchUpdatePackagesToAnomaly(const QStringList& trackingNos, const QString& reason) {
    // 使用AnomalyService批量标记异常，一次性处理所有操作
    int successCount = AnomalyService::batchMarkPackagesAsAnomaly(trackingNos, reason);
    
    // 为成功标记的快件发射信号
    QStringList successTrackingNos = trackingNos.mid(0, successCount);
    for (const QString& trackingNo : successTrackingNos) {
        emit anomalyMarked(trackingNo, reason);
        qDebug() << "快件标记为异常成功:" << trackingNo << "原因:" << reason;
    }
    
    return successCount;
}

QList<Package> PackageWidget::getSelectedPackages() const {
    QList<Package> selectedPackages;
    
    // 获取选中的行
    QSet<int> selectedRows;
    QList<QTableWidgetItem*> selectedItems = ui->packageTable->selectedItems();
    
    for (QTableWidgetItem* item : selectedItems) {
        selectedRows.insert(item->row());
    }
    
    // 根据选中的行获取对应的包裹
    for (int row : selectedRows) {
        if (row >= 0 && row < m_currentPackages.size()) {
            selectedPackages.append(m_currentPackages[row]);
        }
    }
    
    return selectedPackages;
}

bool PackageWidget::validatePackageForm() const {
    // 暂时返回false，实际实现时应该验证表单有效性
    return false;
}

void PackageWidget::clearPackageForm() {
    showOperationResult(false, "清空包裹表单功能正在开发中");
}
