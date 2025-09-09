/**
 * @file anomalytypedialog.h
 * @brief 异常类型选择对话框头文件
 * @details 提供用户界面用于选择快件异常类型并添加备注信息
 * @author
 * @date
 * @version
 * 
 * 功能特性：
 * - 支持多个快件批量异常处理
 * - 提供异常类型下拉选择框
 * - 支持自定义备注输入
 * - 输入验证和错误提示
 * - 静态便捷接口
 * 
 * 使用场景：
 * - 快件入库异常处理
 * - 批量快件状态变更
 * - 异常原因记录和追踪
 */

#ifndef ANOMALYTYPEDIALOG_H
#define ANOMALYTYPEDIALOG_H

#include <QDialog>
#include "../../domain/anomaly.h"

QT_BEGIN_NAMESPACE
class QLabel;
namespace Ui { class AnomalyTypeDialog; }
QT_END_NAMESPACE

/**
 * @brief 异常类型选择对话框
 * @details 模态对话框，用于处理快件异常类型选择和备注输入
 * 
 * 对话框组件：
 * - 快件列表显示（只读表格）
 * - 异常类型下拉选择框
 * - 备注文本输入框
 * - 确认/取消按钮
 * 
 * 特性：
 * - 输入验证：确保异常类型已选择
 * - 备注长度限制：最多300字符
 * - 快件状态实时显示
 * - 深色主题样式支持
 */
class AnomalyTypeDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param trackingNos 需要处理异常的快件单号列表
     * @param parent 父窗口指针，默认为nullptr
     * @details 初始化对话框界面，加载快件信息和异常类型选项
     */
    explicit AnomalyTypeDialog(const QStringList& trackingNos, QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     * @details 清理UI资源和内存
     */
    ~AnomalyTypeDialog();

    /**
     * @brief 获取选择的异常类型
     * @return 异常类型枚举值
     * @details 从下拉框获取用户选择的异常类型
     */
    Anomaly::Type getSelectedType() const;

    /**
     * @brief 获取输入的备注内容
     * @return 备注内容字符串（已去除首尾空格）
     * @details 从文本框获取用户输入的备注信息
     */
    QString getRemark() const;

    /**
     * @brief 获取格式化的异常原因字符串
     * @return 格式化后的异常原因描述
     * @details 将异常类型和备注组合成完整的原因描述
     */
    QString getFormattedReason() const;

    /**
     * @brief 显示对话框并获取结果（静态便捷方法）
     * @param trackingNos 快件单号列表
     * @param parent 父窗口指针
     * @param type 输出参数：用户选择的异常类型
     * @param remark 输出参数：用户输入的备注
     * @return true 用户点击确认，false 用户取消
     * @details 提供便捷的静态接口，一次调用完成对话框显示和结果获取
     */
    static bool getAnomalyTypeAndRemark(const QStringList& trackingNos, QWidget* parent, 
                                      Anomaly::Type& type, QString& remark);

private slots:
    /**
     * @brief 处理确认按钮点击事件
     * @details 验证输入后接受对话框，验证失败时显示错误提示
     */
    void onAccepted();

    /**
     * @brief 处理取消按钮点击事件
     * @details 直接拒绝对话框，不保存任何更改
     */
    void onRejected();

    /**
     * @brief 异常类型选择变化处理
     * @details 响应下拉框选择变化，可用于动态调整界面或提示
     */
    void onTypeSelectionChanged();

private:
    /**
     * @brief 初始化UI数据
     * @details 填充异常类型下拉框选项，加载所有可用的异常类型
     */
    void setupData();

    /**
     * @brief 验证用户输入
     * @return true 输入有效，false 输入无效
     * @details 检查异常类型是否已选择，备注长度是否合规
     * 
     * 验证规则：
     * - 异常类型不能为Unknown
     * - 备注内容不超过300字符（可为空）
     */
    bool validateInput();

    /**
     * @brief 加载快件列表到UI表格
     * @details 从服务层获取快件信息，显示单号和当前状态
     * 
     * 表格配置：
     * - 完全只读，不可编辑
     * - 不可选择和聚焦
     * - 显示快件单号和状态
     * - 自适应列宽
     */
    void loadPackageList();

private:
    Ui::AnomalyTypeDialog *ui;          ///< UI界面指针
    QStringList m_trackingNos;          ///< 待处理的快件单号列表
};

#endif // ANOMALYTYPEDIALOG_H 
