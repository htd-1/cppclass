/**
 * @file anomalytypedialog.cpp
 * @brief 异常类型选择对话框实现文件
 * @details 实现快件异常类型选择和备注输入的用户界面
 * @author
 * @date
 * @version
 * 
 * 实现特性：
 * - Qt Designer UI界面集成
 * - 深色主题样式加载
 * - 表格组件只读配置
 * - 输入验证逻辑
 * - 信号槽机制
 * 
 * 依赖组件：
 * - PackageService：获取快件状态信息
 * - Anomaly：异常类型定义和文本转换
 * - QMessageBox：错误提示对话框
 * 
 * UI文件：anomalytypedialog.ui
 */

#include "anomalytypedialog.h"
#include "ui_anomalytypedialog.h"
#include "../../service/packageservice.h"
#include <QMessageBox>
#include <QLabel>
#include <QApplication>
#include <QFile>
#include <QTableWidgetItem>
#include <QAbstractItemView>

/**
 * @brief 构造函数实现
 * @param trackingNos 快件单号列表
 * @param parent 父窗口指针
 * @details 完整的对话框初始化流程
 * 
 * 初始化步骤：
 * 1. 设置UI界面
 * 2. 加载深色主题样式
 * 3. 初始化数据（异常类型）
 * 4. 加载快件列表
 * 5. 连接信号槽
 * 6. 设置默认选择
 */
AnomalyTypeDialog::AnomalyTypeDialog(const QStringList& trackingNos, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AnomalyTypeDialog)
    , m_trackingNos(trackingNos)
{
    ui->setupUi(this);
    
    // 加载资源文件中的样式表
    QFile styleFile(":/styles/dark_theme.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        QString style = QString::fromUtf8(styleFile.readAll());
        this->setStyleSheet(style);
    }
    
    setupData();
    loadPackageList();
    
    // 连接信号
    connect(ui->okButton, &QPushButton::clicked, this, &AnomalyTypeDialog::onAccepted);
    connect(ui->cancelButton, &QPushButton::clicked, this, &AnomalyTypeDialog::onRejected);
    connect(ui->typeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &AnomalyTypeDialog::onTypeSelectionChanged);
    
    // 设置默认选择
    ui->typeComboBox->setCurrentIndex(0);
    onTypeSelectionChanged();
}

/**
 * @brief 析构函数实现
 * @details 清理UI资源，避免内存泄漏
 */
AnomalyTypeDialog::~AnomalyTypeDialog()
{
    delete ui;
}

/**
 * @brief 初始化异常类型数据
 * @details 从Anomaly类获取所有可用的异常类型，填充到下拉框
 * 
 * 操作流程：
 * 1. 清空下拉框现有选项
 * 2. 获取所有异常类型枚举值
 * 3. 逐个添加到下拉框，显示文本为中文描述，数据为枚举值
 */
void AnomalyTypeDialog::setupData()
{
    // 填充异常类型下拉框
    ui->typeComboBox->clear();
    QList<Anomaly::Type> types = Anomaly::getAllTypes();
    for (Anomaly::Type type : types) {
        ui->typeComboBox->addItem(Anomaly::getTypeText(type), static_cast<int>(type));
    }
}

/**
 * @brief 加载快件列表到表格UI
 * @details 配置表格为完全只读模式，显示快件单号和状态信息
 * 
 * 表格配置特性：
 * - 禁用所有编辑触发器
 * - 禁用选择功能
 * - 禁用焦点
 * - 设置合适的列宽
 * - 最后一列自动拉伸
 * 
 * 数据填充流程：
 * 1. 创建只读表格项
 * 2. 从PackageService获取实际状态
 * 3. 填充单号和状态列
 * 4. 更新提示信息
 */
void AnomalyTypeDialog::loadPackageList()
{
    // 设置表格属性，确保完全不可编辑
    ui->packageTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->packageTable->setSelectionMode(QAbstractItemView::NoSelection);
    ui->packageTable->setFocusPolicy(Qt::NoFocus);
    
    // 设置列宽
    ui->packageTable->setColumnWidth(0, 200); // 快件单号
    ui->packageTable->setColumnWidth(1, 100); // 状态
    ui->packageTable->horizontalHeader()->setStretchLastSection(true);
    
    // 创建完全只读的表格项函数
    auto createReadOnlyItem = [](const QString& text) {
        auto* item = new QTableWidgetItem(text);
        // 只设置ItemIsEnabled，移除ItemIsSelectable和ItemIsEditable
        item->setFlags(Qt::ItemIsEnabled);
        return item;
    };
    
    // 获取状态文本的函数
    auto getStatusText = [](Package::Status status) -> QString {
        switch (status) {
            case Package::ReadyForPick: return "待取件";
            case Package::Collected: return "已取件";
            case Package::Anomaly: return "异常件";
            default: return "未知";
        }
    };
    
    // 设置行数
    ui->packageTable->setRowCount(m_trackingNos.size());
    
    // 填充表格数据
    PackageService packageService;
    for (int i = 0; i < m_trackingNos.size(); ++i) {
        const QString& trackingNo = m_trackingNos[i];
        
        // 快件单号
        ui->packageTable->setItem(i, 0, createReadOnlyItem(trackingNo));
        
        // 快件状态（从PackageService获取实际状态）
        auto packagePtr = packageService.findByTrackingNo(trackingNo);
        QString statusText = "未知";
        if (packagePtr) {
            statusText = getStatusText(packagePtr->status());
        }
        ui->packageTable->setItem(i, 1, createReadOnlyItem(statusText));
    }
    
    // 更新显示的快件数量提示
    ui->infoLabel->setText(QString("请为以下 %1 个快件选择异常类型并添加备注：").arg(m_trackingNos.size()));
}

/**
 * @brief 获取当前选择的异常类型
 * @return 异常类型枚举值
 * @details 从下拉框获取用户选择的异常类型
 * 
 * 获取逻辑：
 * 1. 获取下拉框当前索引
 * 2. 从异常类型列表中取对应项
 * 3. 索引无效时返回Unknown类型
 */
Anomaly::Type AnomalyTypeDialog::getSelectedType() const {
    int index = ui->typeComboBox->currentIndex();
    QList<Anomaly::Type> types = Anomaly::getAllTypes();
    
    if (index >= 0 && index < types.size()) {
        return types[index];
    }
    
    return Anomaly::Unknown;
}

/**
 * @brief 获取用户输入的备注内容
 * @return 去除首尾空格的备注字符串
 * @details 从文本输入框获取备注内容并进行格式化
 */
QString AnomalyTypeDialog::getRemark() const {
    return ui->remarkEdit->toPlainText().trimmed();
}

/**
 * @brief 获取格式化的异常原因字符串
 * @return 完整的异常原因描述
 * @details 组合异常类型和备注信息，生成标准化的原因描述
 */
QString AnomalyTypeDialog::getFormattedReason() const {
    return Anomaly::createReasonWithTypeAndRemark(getSelectedType(), getRemark());
}

/**
 * @brief 静态便捷方法：显示对话框并获取结果
 * @param trackingNos 快件单号列表
 * @param parent 父窗口指针
 * @param type 输出参数：用户选择的异常类型
 * @param remark 输出参数：用户输入的备注
 * @return true 用户确认，false 用户取消
 * @details 提供一站式接口，创建对话框、显示、获取结果
 * 
 * 使用方式：
 * ```cpp
 * Anomaly::Type type;
 * QString remark;
 * if (AnomalyTypeDialog::getAnomalyTypeAndRemark(trackingNos, this, type, remark)) {
 *     // 用户确认，处理type和remark
 * }
 * ```
 */
bool AnomalyTypeDialog::getAnomalyTypeAndRemark(const QStringList& trackingNos, QWidget* parent, 
                                               Anomaly::Type& type, QString& remark) {
    AnomalyTypeDialog dialog(trackingNos, parent);
    
    if (dialog.exec() == QDialog::Accepted) {
        type = dialog.getSelectedType();
        remark = dialog.getRemark();
        return true;
    }
    
    return false;
}

/**
 * @brief 确认按钮点击事件处理
 * @details 验证用户输入，通过验证后接受对话框
 * 
 * 处理流程：
 * 1. 调用输入验证函数
 * 2. 验证通过：调用accept()关闭对话框
 * 3. 验证失败：显示错误提示，不关闭对话框
 */
void AnomalyTypeDialog::onAccepted() {
    if (validateInput()) {
        accept();
    }
}

/**
 * @brief 取消按钮点击事件处理
 * @details 直接拒绝对话框，不保存任何更改
 */
void AnomalyTypeDialog::onRejected() {
    reject();
}

/**
 * @brief 异常类型选择变化处理
 * @details 响应下拉框选择变化，可用于提供类型相关的动态提示
 * 
 * 扩展功能：
 * - 可根据选择的类型调整界面布局
 * - 可显示类型相关的帮助信息
 * - 可动态调整备注输入要求
 */
void AnomalyTypeDialog::onTypeSelectionChanged() {
    // 可以根据选择的类型给出提示或调整界面
    Anomaly::Type selectedType = getSelectedType();
    QString typeDescription = Anomaly::getTypeText(selectedType);
    
    // 可以在这里添加类型相关的提示信息
}

/**
 * @brief 输入验证函数
 * @return true 输入有效，false 输入无效
 * @details 验证用户输入的完整性和合规性
 * 
 * 验证规则：
 * 1. 异常类型必须选择（不能为Unknown）
 * 2. 备注内容可选，但不能超过300字符
 * 
 * 错误处理：
 * - 验证失败时显示具体的错误提示对话框
 * - 对话框保持打开状态，允许用户修正输入
 */
bool AnomalyTypeDialog::validateInput() {
    // 验证异常类型选择
    if (getSelectedType() == Anomaly::Unknown) {
        QMessageBox::warning(this, "输入错误", "请选择异常类型");
        return false;
    }
    
    // 备注是可选的，但如果输入了需要验证长度
    QString remark = getRemark();
    if (!remark.isEmpty() && remark.length() > 300) {
        QMessageBox::warning(this, "输入错误", "备注内容不能超过300个字符");
        return false;
    }
    
    return true;
} 
