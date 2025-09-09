/**
 * @file anomalywidget.cpp
 * @brief 异常件处理界面组件实现文件
 * @details 实现异常快件的查看、处理和管理功能
 * @author
 * @date
 * @version
 * 
 * 核心功能：
 * - 异常件数据展示和查询
 * - 快件异常标记和处理
 * - 异常原因记录和追踪
 * - 异常状态管理
 * - 快件恢复正常处理
 * - 批量异常处理操作
 * 
 * 异常处理流程：
 * 1. 正常快件 → 标记异常 → 填写异常原因 → 异常状态
 * 2. 异常快件 → 处理异常 → 标记已处理 → 记录处理员
 * 3. 异常快件 → 恢复正常 → 正常状态 → 移除异常记录
 * 
 * 业务特性：
 * - 异常类型分类管理（缺损、超时、地址错误等）
 * - 异常原因详细记录
 * - 处理状态跟踪（未处理/已处理）
 * - 操作员信息记录
 * - 异常件搜索和筛选
 * - 权限验证和控制
 * 
 * 界面组件：
 * - 异常件列表表格（支持排序）
 * - 异常详情显示面板
 * - 搜索和筛选工具栏
 * - 批量操作按钮组
 * - 实时数据刷新控件
 * 
 * 技术实现：
 * - AnomalyService业务逻辑集成
 * - AuthService权限验证
 * - AnomalyTypeDialog对话框集成
 * - QPair<Package, Anomaly>数据结构
 * - 实时UI状态更新
 * - 权限相关的按钮控制
 * 
 * 数据管理：
 * - 异常件数据加载和缓存
 * - 异常状态颜色标识
 * - 操作员信息关联查询
 * - 处理时间记录
 * - 异常原因格式化显示
 * 
 * 用户体验：
 * - 清晰的异常状态显示
 * - 便捷的批量操作功能
 * - 详细的异常信息展示
 * - 及时的操作结果反馈
 */

#include "anomalywidget.h"
#include "ui_anomalywidget.h"
#include "../../service/anomalyservice.h"
#include "../dialogs/anomalytypedialog.h"
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QInputDialog>
#include <QHeaderView>
#include <QDateTime>
#include <QDebug>

AnomalyWidget::AnomalyWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AnomalyWidget)
    , m_authService(nullptr)
    , m_currentUser(nullptr)
{
    ui->setupUi(this);
    setupUI();
    setupTable();
    loadAnomalyData();
}

AnomalyWidget::AnomalyWidget(AuthService* authService, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AnomalyWidget)
    , m_authService(authService)
    , m_currentUser(nullptr)
{
    ui->setupUi(this);
    setupUI();
    setupTable();
    loadAnomalyData();
}

AnomalyWidget::~AnomalyWidget()
{
    delete ui;
}

void AnomalyWidget::setCurrentUser(std::shared_ptr<User> user)
{
    m_currentUser = user;
    // 根据用户权限更新UI状态 - 使用新的基于数据库的权限检查
    if (user && m_authService) {
        bool canManageAnomaly = m_authService->hasAnomalyManagePermission();
        ui->markAnomalyButton->setEnabled(canManageAnomaly);
        ui->batchMarkAnomalyButton->setEnabled(canManageAnomaly);
        ui->restoreNormalButton->setEnabled(canManageAnomaly);
        ui->markHandledButton->setEnabled(canManageAnomaly);
    } else {
        // 未登录或无权限时禁用所有操作按钮
        ui->markAnomalyButton->setEnabled(false);
        ui->batchMarkAnomalyButton->setEnabled(false);
        ui->restoreNormalButton->setEnabled(false);
        ui->markHandledButton->setEnabled(false);
    }
}

void AnomalyWidget::clearData()
{
    m_currentUser.reset();
    m_anomalyData.clear();
    ui->anomalyTable->setRowCount(0);
    
    // 清空详细信息
    ui->detailTrackingValue->setText("-");
    ui->detailPickupValue->setText("-");
    ui->detailWeightValue->setText("-");
    ui->detailTypeValue->setText("-");
    ui->detailLocationValue->setText("无位置");
    ui->detailStatusValue->setText("异常");
    ui->detailCreatedValue->setText("-");
    ui->detailHandledValue->setText("未处理");
    ui->detailOperatorValue->setText("-");
    ui->detailReasonText->clear();
}

void AnomalyWidget::setupUI()
{
    // 连接信号和槽
    connect(ui->refreshButton, &QPushButton::clicked, this, &AnomalyWidget::refreshAnomalyList);
    connect(ui->searchButton, &QPushButton::clicked, this, &AnomalyWidget::onSearchClicked);
    connect(ui->markAnomalyButton, &QPushButton::clicked, this, &AnomalyWidget::onMarkAnomalyClicked);
    connect(ui->batchMarkAnomalyButton, &QPushButton::clicked, this, &AnomalyWidget::onBatchMarkAnomalyClicked);
    connect(ui->restoreNormalButton, &QPushButton::clicked, this, &AnomalyWidget::onRestoreNormalClicked);
    connect(ui->markHandledButton, &QPushButton::clicked, this, &AnomalyWidget::onMarkHandledClicked);
    
    connect(ui->anomalyTable, &QTableWidget::itemSelectionChanged, this, &AnomalyWidget::onTableSelectionChanged);
    connect(ui->anomalyTable, &QTableWidget::itemDoubleClicked, this, &AnomalyWidget::onTableItemDoubleClicked);
    
    // 搜索相关连接
    connect(ui->searchLineEdit, &QLineEdit::returnPressed, this, &AnomalyWidget::onSearchClicked);
    connect(ui->searchLineEdit, &QLineEdit::textChanged, this, &AnomalyWidget::onSearchClicked);
    
    // 初始状态下禁用按钮
    ui->restoreNormalButton->setEnabled(false);
    ui->markHandledButton->setEnabled(false);
}

void AnomalyWidget::setupTable()
{
    QTableWidget* table = ui->anomalyTable;
    
    // 设置表格属性
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setSortingEnabled(true);
    
    // 设置列宽
    table->horizontalHeader()->setStretchLastSection(true);
    table->setColumnWidth(0, 120); // 快件单号
    table->setColumnWidth(1, 80);  // 取件码
    table->setColumnWidth(2, 80);  // 重量
    table->setColumnWidth(3, 80);  // 类型
    table->setColumnWidth(4, 200); // 异常原因
    table->setColumnWidth(5, 100); // 异常类型
    table->setColumnWidth(6, 80);  // 处理状态
    table->setColumnWidth(7, 150); // 创建时间
}

void AnomalyWidget::loadAnomalyData()
{
    qDebug() << "开始加载异常件数据";
    
    // 获取所有异常件数据（包括已处理的）
    m_anomalyData = AnomalyService::getAllAnomalies();
    
    QTableWidget* table = ui->anomalyTable;
    table->setRowCount(m_anomalyData.size());
    
    for (int i = 0; i < m_anomalyData.size(); ++i) {
        const Package& package = m_anomalyData[i].first;
        const Anomaly& anomaly = m_anomalyData[i].second;
        
        // 快件单号
        table->setItem(i, 0, new QTableWidgetItem(package.trackingNo()));
        
        // 取件码
        table->setItem(i, 1, new QTableWidgetItem(package.pickupCode()));
        
        // 重量
        table->setItem(i, 2, new QTableWidgetItem(QString::number(package.weight(), 'f', 2)));
        
        // 类型
        table->setItem(i, 3, new QTableWidgetItem(package.type()));
        
        // 异常原因
        table->setItem(i, 4, new QTableWidgetItem(anomaly.reason()));
        
        // 异常类型
        table->setItem(i, 5, new QTableWidgetItem(anomaly.getTypeDescription()));
        
        // 处理状态和操作员
        QString handledStatus;
        QString operatorInfo = "-";
        
        if (anomaly.handled()) {
            handledStatus = "已处理";
            // 获取操作员信息
            if (anomaly.handledBy() > 0 && m_authService) {
                auto operatorUser = m_authService->findById(anomaly.handledBy());
                if (operatorUser) {
                    operatorInfo = operatorUser->username();
                }
            }
        } else {
            handledStatus = "未处理";
        }
        
        QTableWidgetItem* statusItem = new QTableWidgetItem(handledStatus);
        if (!anomaly.handled()) {
            statusItem->setBackground(QColor(255, 235, 235)); // 浅红色背景
        } else {
            statusItem->setBackground(QColor(235, 255, 235)); // 浅绿色背景
        }
        table->setItem(i, 6, statusItem);
        
        // 操作员
        table->setItem(i, 7, new QTableWidgetItem(operatorInfo));
        
        // 创建时间
        table->setItem(i, 8, new QTableWidgetItem(package.createdAt().toString("yyyy-MM-dd hh:mm:ss")));
        
        // 存储包裹ID用于后续操作
        table->item(i, 0)->setData(Qt::UserRole, package.packageId());
    }
    
    qDebug() << "异常件数据加载完成，共" << m_anomalyData.size() << "条记录";
}

void AnomalyWidget::refreshAnomalyList()
{
    refreshAnomalyListSilently();
    QMessageBox::information(this, "刷新完成", "异常件列表已刷新");
}

void AnomalyWidget::refreshAnomalyListSilently()
{
    loadAnomalyData();
    
    // 清空详细信息
    ui->detailTrackingValue->setText("-");
    ui->detailPickupValue->setText("-");
    ui->detailWeightValue->setText("-");
    ui->detailTypeValue->setText("-");
    ui->detailLocationValue->setText("无位置");
    ui->detailStatusValue->setText("异常");
    ui->detailCreatedValue->setText("-");
    ui->detailHandledValue->setText("未处理");
    ui->detailOperatorValue->setText("-");
    ui->detailReasonText->clear();
}

void AnomalyWidget::markSingleAsAnomaly(const QString& trackingNo)
{
    QString inputTrackingNo = trackingNo;
    
    if (inputTrackingNo.isEmpty()) {
        bool ok;
        inputTrackingNo = QInputDialog::getText(this, "标记异常件", 
                                              "请输入要标记为异常的快件单号:", 
                                              QLineEdit::Normal, "", &ok);
        if (!ok || inputTrackingNo.isEmpty()) {
            return;
        }
    }
    
    // 显示异常原因输入对话框
    QString reason = showMarkAnomalyDialog(QStringList() << inputTrackingNo);
    if (reason.isEmpty()) {
        return;
    }
    
    // 防误触警告
    if (!showConfirmDialog("确认标记异常", 
                          QString("确定要将快件 %1 标记为异常吗？\n异常原因：%2\n\n此操作将释放该快件的货架位置。")
                          .arg(inputTrackingNo).arg(reason))) {
        return;
    }
    
    // 执行标记操作
    bool success = AnomalyService::markPackageAsAnomaly(inputTrackingNo, reason);
    
    if (success) {
        // 发射异常标记信号，不显示消息框
        emit anomalyMarked(inputTrackingNo, reason);
        refreshAnomalyListSilently();
    } else {
        QMessageBox::critical(this, "操作失败", "标记异常件失败，请检查快件状态或稍后重试");
    }
}

void AnomalyWidget::batchMarkAsAnomaly(const QStringList& trackingNos)
{
    QStringList inputTrackingNos = trackingNos;
    
    if (inputTrackingNos.isEmpty()) {
        bool ok;
        QString input = QInputDialog::getMultiLineText(this, "批量标记异常件", 
                                                      "请输入要标记为异常的快件单号(每行一个):", 
                                                      "", &ok);
        if (!ok || input.isEmpty()) {
            return;
        }
        
        inputTrackingNos = input.split('\n', Qt::SkipEmptyParts);
        if (inputTrackingNos.isEmpty()) {
            QMessageBox::warning(this, "输入错误", "请输入有效的快件单号");
            return;
        }
    }
    
    // 显示异常原因输入对话框
    QString reason = showMarkAnomalyDialog(inputTrackingNos);
    if (reason.isEmpty()) {
        return;
    }
    
    // 防误触警告
    if (!showConfirmDialog("确认批量标记异常", 
                          QString("确定要将 %1 个快件标记为异常吗？\n异常原因：%2\n\n此操作将释放这些快件的货架位置。")
                          .arg(inputTrackingNos.size()).arg(reason))) {
        return;
    }
    
    // 执行批量标记操作
    int successCount = AnomalyService::batchMarkPackagesAsAnomaly(inputTrackingNos, reason);
    
    if (successCount > 0) {
        // 为每个成功标记的快件发射信号
        for (const QString& trackingNo : inputTrackingNos.mid(0, successCount)) {
            emit anomalyMarked(trackingNo, reason);
        }
        refreshAnomalyListSilently();
    } else {
        QMessageBox::critical(this, "操作失败", "批量标记异常件失败，请检查快件状态或稍后重试");
    }
}

void AnomalyWidget::onMarkAnomalyClicked()
{
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasAnomalyManagePermission()) {
        QMessageBox::warning(this, "权限不足", "您没有权限标记异常件");
        return;
    }
    
    markSingleAsAnomaly();
}

void AnomalyWidget::onBatchMarkAnomalyClicked()
{
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasAnomalyManagePermission()) {
        QMessageBox::warning(this, "权限不足", "您没有权限批量标记异常件");
        return;
    }
    
    batchMarkAsAnomaly(QStringList());
}

void AnomalyWidget::onRestoreNormalClicked()
{
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasAnomalyManagePermission()) {
        QMessageBox::warning(this, "权限不足", "您没有权限恢复异常件");
        return;
    }
    
    QStringList selectedTrackingNos = getSelectedTrackingNos();
    if (selectedTrackingNos.isEmpty()) {
        QMessageBox::warning(this, "选择错误", "请先选择要恢复的异常件");
        return;
    }
    
    if (!showConfirmDialog("确认恢复正常", 
                          QString("确定要将选中的 %1 个异常件恢复为正常状态吗？\n\n此操作将为这些快件重新分配货架位置。")
                          .arg(selectedTrackingNos.size()))) {
        return;
    }
    
    int successCount = 0;
    for (const QString& trackingNo : selectedTrackingNos) {
        if (AnomalyService::restorePackageFromAnomaly(trackingNo)) {
            successCount++;
            // 发射异常恢复信号，不显示消息框
            emit anomalyRestored(trackingNo);
        }
    }
    
    // 刷新异常列表
    refreshAnomalyListSilently();
    
    if (successCount == 0) {
        QMessageBox::critical(this, "操作失败", "恢复正常状态失败，请稍后重试");
    }
}

void AnomalyWidget::onMarkHandledClicked()
{
    // 权限检查 - 使用新的基于数据库的权限检查
    if (!m_authService || !m_authService->hasAnomalyManagePermission()) {
        QMessageBox::warning(this, "权限不足", "您没有权限标记异常件为已处理");
        return;
    }
    
    QStringList selectedTrackingNos = getSelectedTrackingNos();
    if (selectedTrackingNos.isEmpty()) {
        QMessageBox::warning(this, "选择错误", "请先选择要标记为已处理的异常件");
        return;
    }
    
    // 检查当前用户
    if (!m_currentUser) {
        QMessageBox::warning(this, "权限错误", "请先登录");
        return;
    }
    
    if (!showConfirmDialog("确认标记已处理", 
                          QString("确定要将选中的 %1 个异常件标记为已处理吗？")
                          .arg(selectedTrackingNos.size()))) {
        return;
    }
    
    int successCount = 0;
    for (const QString& trackingNo : selectedTrackingNos) {
        // 使用当前登录用户的ID
        if (AnomalyService::markAnomalyAsHandled(trackingNo, m_currentUser->userId())) {
            successCount++;
            // 发射异常状态变化信号，不显示消息框
            emit anomalyStatusChanged(trackingNo, true);
        }
    }
    
    // 刷新异常列表
    refreshAnomalyListSilently();
    
    if (successCount == 0) {
        QMessageBox::critical(this, "操作失败", "标记已处理失败，请稍后重试");
    }
}

void AnomalyWidget::onTableSelectionChanged()
{
    QList<QTableWidgetItem*> selectedItems = ui->anomalyTable->selectedItems();
    bool hasSelection = !selectedItems.isEmpty();
    bool hasAnomalyPermission = m_authService && m_authService->hasAnomalyManagePermission();
    
    if (hasSelection) {
        int row = selectedItems.first()->row();
        showAnomalyDetails(row);
        
        // 根据权限启用/禁用按钮
        ui->restoreNormalButton->setEnabled(hasAnomalyPermission);
        ui->markHandledButton->setEnabled(hasAnomalyPermission);
    } else {
        // 没有选择时禁用按钮
        ui->restoreNormalButton->setEnabled(false);
        ui->markHandledButton->setEnabled(false);
    }
}

void AnomalyWidget::onTableItemDoubleClicked(QTableWidgetItem* item)
{
    if (item) {
        int row = item->row();
        showAnomalyDetails(row);
    }
}

void AnomalyWidget::onSearchClicked()
{
    QString searchText = ui->searchLineEdit->text().trimmed();
    QTableWidget* table = ui->anomalyTable;
    
    if (searchText.isEmpty()) {
        // 当搜索内容为空时，显示所有异常件（取消隐藏所有行）
        for (int i = 0; i < table->rowCount(); ++i) {
            table->setRowHidden(i, false);
        }
        return;
    }
    
    // 过滤表格数据
    for (int i = 0; i < table->rowCount(); ++i) {
        bool match = false;
        
        // 检查快件单号和取件码
        if (table->item(i, 0) && table->item(i, 0)->text().contains(searchText, Qt::CaseInsensitive)) {
            match = true;
        }
        if (table->item(i, 1) && table->item(i, 1)->text().contains(searchText, Qt::CaseInsensitive)) {
            match = true;
        }
        
        table->setRowHidden(i, !match);
    }
}

void AnomalyWidget::showAnomalyDetails(int row)
{
    if (row < 0 || row >= m_anomalyData.size()) {
        return;
    }
    
    const Package& package = m_anomalyData[row].first;
    const Anomaly& anomaly = m_anomalyData[row].second;
    
    // 更新详细信息显示
    ui->detailTrackingValue->setText(package.trackingNo());
    ui->detailPickupValue->setText(package.pickupCode());
    ui->detailWeightValue->setText(QString::number(package.weight(), 'f', 2) + " kg");
    ui->detailTypeValue->setText(package.type());
    ui->detailLocationValue->setText("无位置"); // 异常件总是显示无位置
    ui->detailStatusValue->setText("异常");
    ui->detailCreatedValue->setText(package.createdAt().toString("yyyy-MM-dd hh:mm:ss"));
    
    // 处理状态和操作员信息
    if (anomaly.handled()) {
        ui->detailHandledValue->setText("已处理");
        ui->detailHandledValue->setStyleSheet("color: #27ae60; font-weight: bold;");
        
        // 获取操作员信息
        QString operatorInfo = "-";
        if (anomaly.handledBy() > 0 && m_authService) {
            auto operatorUser = m_authService->findById(anomaly.handledBy());
            if (operatorUser) {
                operatorInfo = operatorUser->username();
            }
        }
        ui->detailOperatorValue->setText(operatorInfo);
    } else {
        ui->detailHandledValue->setText("未处理");
        ui->detailHandledValue->setStyleSheet("color: #e74c3c; font-weight: bold;");
        ui->detailOperatorValue->setText("-");
    }
    
    // 解析并显示格式化的异常信息
    QString reasonText;
    QString typeText = anomaly.getTypeDescription();
    QString remarkText = Anomaly::parseRemarkFromReason(anomaly.reason());
    
    // 按照用户需求的格式显示：异常类型名称 换行 备注:备注内容（如果有备注的话）
    if (!remarkText.isEmpty()) {
        reasonText = QString("%1\n备注:%2").arg(typeText, remarkText);
    } else {
        reasonText = typeText;
    }
    
    ui->detailReasonText->setPlainText(reasonText);
}

QStringList AnomalyWidget::getSelectedTrackingNos()
{
    QStringList trackingNos;
    QList<QTableWidgetItem*> selectedItems = ui->anomalyTable->selectedItems();
    
    QSet<int> selectedRows;
    for (QTableWidgetItem* item : selectedItems) {
        selectedRows.insert(item->row());
    }
    
    for (int row : selectedRows) {
        QTableWidgetItem* item = ui->anomalyTable->item(row, 0);
        if (item) {
            trackingNos.append(item->text());
        }
    }
    
    return trackingNos;
}

QString AnomalyWidget::showMarkAnomalyDialog(const QStringList& trackingNos)
{
    // 使用新的异常类型对话框
    Anomaly::Type selectedType;
    QString remark;
    
    bool result = AnomalyTypeDialog::getAnomalyTypeAndRemark(trackingNos, this, selectedType, remark);
    
    if (!result) {
        return QString(); // 用户取消
    }
    
    // 创建格式化的原因字符串
    QString formattedReason = Anomaly::createReasonWithTypeAndRemark(selectedType, remark);
    
    if (!Anomaly::isValidReason(formattedReason)) {
        QMessageBox::warning(this, "输入错误", "异常信息无效，请重试");
        return QString(); // 原因无效
    }
    
    return formattedReason;
}

bool AnomalyWidget::showConfirmDialog(const QString& title, const QString& message)
{
    QMessageBox::StandardButton reply = QMessageBox::question(this, title, message,
                                                            QMessageBox::Yes | QMessageBox::No,
                                                            QMessageBox::No);
    return reply == QMessageBox::Yes;
} 
