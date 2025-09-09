/**
 * @file SettingsDialog.h
 * @brief 系统设置对话框头文件
 * @details 提供系统个性化设置功能的用户界面
 * @author
 * @date
 * @version
 * 
 * 功能模块：
 * - 背景图片设置：支持预设图片和自定义图片选择
 * - 虚化效果控制：可调节背景虚化程度（0-50px）
 * - 透明度调节：控制背景透明度（20%-90%）
 * - 实时预览：所见即所得的效果预览
 * - 设置持久化：自动保存和加载用户设置
 * 
 * 界面组件：
 * - 标签页导航：背景设置、外观设置
 * - 预设图片选择：9个内置精美背景
 * - 自定义图片上传：支持常见图片格式
 * - 滑块控件：直观的数值调节
 * - 实时预览窗口：200x150像素预览区域
 * 
 * 技术特性：
 * - 深色主题UI设计
 * - QSettings配置持久化
 * - 信号槽通信机制
 * - 模态对话框设计
 */

#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QCheckBox>
#include <QListWidget>
#include <QScrollArea>
#include <QFrame>
#include <QFileDialog>
#include <QStandardPaths>
#include <QPixmap>
#include <QGraphicsBlurEffect>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QSettings>

QT_BEGIN_NAMESPACE
namespace Ui {
class SettingsDialog;
}
QT_END_NAMESPACE

/**
 * @brief 系统设置对话框
 * @details 提供系统个性化设置功能的模态对话框
 * 
 * 主要功能：
 * - 背景图片选择和虚化效果设置
 * - 透明度调节和实时预览
 * - 设置的保存、加载和重置
 * - 主题和外观配置
 * 
 * 对话框特性：
 * - 固定尺寸：800x600像素
 * - 模态显示：阻塞其他窗口操作
 * - 深色主题：符合系统整体设计风格
 * - 标签页布局：功能分类清晰
 * 
 * 设置项说明：
 * - 背景启用/禁用：控制是否显示背景图片
 * - 预设图片：9张精选二次元背景图片
 * - 自定义图片：支持用户上传本地图片
 * - 虚化程度：0-50px高斯模糊效果
 * - 透明度：20%-90%背景透明度
 * 
 * 使用场景：
 * - 用户个性化定制
 * - 界面美化和优化
 * - 可访问性调整
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父窗口指针，默认为nullptr
     * @details 初始化设置对话框的完整流程
     * 
     * 初始化步骤：
     * 1. 设置窗口属性（标题、尺寸、模态）
     * 2. 创建UI组件和布局
     * 3. 应用深色主题样式
     * 4. 连接信号槽
     * 5. 加载已保存的设置
     * 6. 更新预览效果
     */
    explicit SettingsDialog(QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     * @details 清理资源，UI组件由Qt自动管理
     */
    ~SettingsDialog();

private slots:
    /**
     * @brief 选择自定义背景图片
     * @details 打开文件选择对话框，支持常见图片格式
     * 
     * 支持格式：
     * - PNG：推荐格式，支持透明度
     * - JPG/JPEG：常用格式，文件较小
     * - BMP：无损格式
     * - GIF：动图支持（作为静态图处理）
     * 
     * 文件选择：
     * - 默认目录：用户图片文件夹
     * - 文件过滤：仅显示支持的图片格式
     * - 选择确认后：更新当前图片路径并刷新预览
     */
    void selectBackgroundImage();
    
    /**
     * @brief 背景虚化程度改变处理
     * @param value 虚化值(0-50像素)
     * @details 响应虚化滑块值变化，实时更新效果
     * 
     * 处理流程：
     * 1. 更新内部虚化半径变量
     * 2. 刷新数值显示标签
     * 3. 调用预览更新函数
     * 
     * 效果说明：
     * - 0px：无虚化，图片清晰显示
     * - 15px：默认值，轻微虚化
     * - 50px：最大虚化，图片完全模糊
     */
    void onBlurValueChanged(int value);
    
    /**
     * @brief 背景透明度改变处理
     * @param value 透明度值(20-90)
     * @details 响应透明度滑块值变化，实时更新效果
     * 
     * 处理流程：
     * 1. 转换为小数格式(0.2-0.9)
     * 2. 更新透明度标签显示
     * 3. 调用预览更新函数
     * 
     * 透明度说明：
     * - 20%：背景很淡，内容清晰
     * - 60%：默认值，平衡美观和可读性
     * - 90%：背景明显，可能影响阅读
     */
    void onOpacityValueChanged(int value);
    
    /**
     * @brief 预设背景图片选择处理
     * @param index 图片索引(0-9)
     * @details 响应预设图片下拉框选择变化
     * 
     * 预设图片索引对应：
     * - 0-8：内置预设图片资源
     * - 9：自定义图片选项
     * 
     * 处理逻辑：
     * - 预设图片：直接更新路径，禁用自定义按钮
     * - 自定义选项：启用自定义按钮，等待用户选择
     */
    void onPresetImageSelected(int index);
    
    /**
     * @brief 应用当前设置
     * @details 保存设置到配置文件并发送变更信号
     * 
     * 操作流程：
     * 1. 调用saveSettings()持久化配置
     * 2. 发送backgroundSettingsChanged信号
     * 3. 显示成功提示对话框
     * 
     * 信号通知：
     * - 主窗口接收信号更新背景
     * - 其他相关组件同步设置
     */
    void applySettings();
    
    /**
     * @brief 重置为默认设置
     * @details 恢复所有设置为系统默认值
     * 
     * 默认设置：
     * - 背景图片：霞露零 (cg(4).jpg)
     * - 虚化程度：15px
     * - 透明度：60%
     * - 背景启用：true
     * 
     * 重置流程：
     * 1. 重置内部变量为默认值
     * 2. 更新所有UI控件状态
     * 3. 刷新预览效果
     * 4. 显示重置确认提示
     */
    void resetToDefault();
    
    /**
     * @brief 确定按钮点击处理（重写基类方法）
     * @details 应用设置并关闭对话框
     * 
     * 处理流程：
     * 1. 调用applySettings()保存设置
     * 2. 调用基类accept()关闭对话框
     * 3. 返回QDialog::Accepted结果
     */
    void accept() override;

signals:
    /**
     * @brief 背景设置变更信号
     * @param imagePath 图片文件路径
     * @param blurRadius 虚化半径(像素)
     * @param opacity 透明度(0.0-1.0)
     * @details 当设置应用时发出，通知主窗口更新背景
     * 
     * 信号用途：
     * - 主窗口实时更新背景显示
     * - 其他组件同步背景设置
     * - 系统主题变更通知
     * 
     * 连接示例：
     * ```cpp
     * connect(settingsDialog, &SettingsDialog::backgroundSettingsChanged,
     *         mainWindow, &MainWindow::updateBackground);
     * ```
     */
    void backgroundSettingsChanged(const QString& imagePath, int blurRadius, double opacity);

private:
    Ui::SettingsDialog *ui;                     ///< UI界面指针（未使用，采用手动创建）
    
    // UI布局组件
    QVBoxLayout* m_mainLayout;                  ///< 主垂直布局
    QTabWidget* m_tabWidget;                    ///< 标签页控件
    
    // 背景设置组件
    QGroupBox* m_backgroundGroup;               ///< 背景设置分组框
    QLabel* m_previewLabel;                     ///< 预览图片标签（200x150）
    QComboBox* m_presetCombo;                   ///< 预设图片下拉选择框
    QPushButton* m_selectImageButton;           ///< 自定义图片选择按钮
    QSlider* m_blurSlider;                      ///< 虚化程度滑块（0-50）
    QSlider* m_opacitySlider;                   ///< 透明度滑块（20-90）
    QLabel* m_blurValueLabel;                   ///< 虚化数值显示标签
    QLabel* m_opacityValueLabel;                ///< 透明度数值显示标签
    QCheckBox* m_enableBackgroundCheckBox;     ///< 启用背景复选框
    
    // 按钮组件
    QPushButton* m_okButton;                    ///< 确定按钮
    QPushButton* m_cancelButton;                ///< 取消按钮
    QPushButton* m_applyButton;                 ///< 应用按钮
    QPushButton* m_resetButton;                 ///< 重置按钮
    
    // 设置数据
    QString m_currentImagePath;                 ///< 当前背景图片路径
    int m_currentBlurRadius;                    ///< 当前虚化半径（像素）
    double m_currentOpacity;                    ///< 当前透明度（0.0-1.0）
    bool m_backgroundEnabled;                   ///< 背景是否启用
    
    /**
     * @brief 初始化用户界面
     * @details 创建所有UI组件并设置布局
     * 
     * 创建内容：
     * 1. 主布局和标题标签
     * 2. 标签页容器
     * 3. 背景设置页面
     * 4. 外观设置页面
     * 5. 底部按钮区域
     * 
     * 布局结构：
     * ```
     * 主布局(VBox)
     * ├── 标题标签
     * ├── 标签页控件
     * │   ├── 背景设置页
     * │   └── 外观设置页
     * └── 按钮布局(HBox)
     *     ├── 重置按钮
     *     ├── 应用按钮
     *     ├── 取消按钮
     *     └── 确定按钮
     * ```
     */
    void initializeUI();
    
    /**
     * @brief 设置深色主题样式
     * @details 应用完整的深色主题CSS样式表
     * 
     * 样式特性：
     * - 深色背景：#2b2b2b主背景色
     * - 白色文字：#ffffff主文字色
     * - 蓝色强调：#0078d4按钮和选中色
     * - 圆角设计：8px按钮和边框圆角
     * - 渐变效果：hover和pressed状态
     * 
     * 组件样式：
     * - 按钮：蓝色背景，白色文字，圆角
     * - 滑块：自定义滑块和滑轨样式
     * - 下拉框：深色背景，自定义下拉箭头
     * - 标签页：选中高亮，圆角边框
     * - 分组框：边框和标题样式
     * - 复选框：自定义勾选框样式
     */
    void setupStyles();
    
    /**
     * @brief 连接信号槽
     * @details 建立所有UI组件的信号槽连接
     * 
     * 按钮信号：
     * - 确定按钮 → accept()
     * - 取消按钮 → reject()
     * - 应用按钮 → applySettings()
     * - 重置按钮 → resetToDefault()
     * 
     * 设置控件信号：
     * - 启用复选框 → 背景启用状态切换
     * - 预设下拉框 → onPresetImageSelected()
     * - 自定义按钮 → selectBackgroundImage()
     * - 虚化滑块 → onBlurValueChanged()
     * - 透明度滑块 → onOpacityValueChanged()
     * 
     * Lambda表达式：
     * - 复选框使用lambda处理启用状态变化
     * - 实时更新组件启用状态和预览
     */
    void connectSignals();
    
    /**
     * @brief 加载保存的设置
     * @details 从QSettings读取用户配置并更新UI
     * 
     * 配置键值：
     * - "background/imagePath"：背景图片路径
     * - "background/blurRadius"：虚化半径
     * - "background/opacity"：透明度
     * - "background/enabled"：启用状态
     * 
     * 默认值：
     * - 图片路径：":/background/cg(4).jpg"
     * - 虚化半径：15
     * - 透明度：0.6
     * - 启用状态：true
     * 
     * UI同步：
     * 1. 更新复选框和分组框状态
     * 2. 根据图片路径设置预设选择
     * 3. 更新滑块位置和数值显示
     * 4. 启用/禁用自定义按钮
     */
    void loadSettings();
    
    /**
     * @brief 保存当前设置
     * @details 将当前设置写入QSettings配置文件
     * 
     * 保存内容：
     * - 当前图片路径
     * - 虚化半径数值
     * - 透明度数值
     * - 背景启用状态
     * 
     * 存储位置：
     * - Windows：注册表
     * - Linux：~/.config/{organization}/{application}.conf
     * - macOS：~/Library/Preferences/{organization}.{application}.plist
     */
    void saveSettings();
    
    /**
     * @brief 更新预览效果
     * @details 在预览标签中显示当前设置的效果
     * 
     * 预览处理：
     * 1. 检查背景启用状态
     * 2. 加载图片文件
     * 3. 缩放到预览尺寸（保持比例）
     * 4. 应用透明度效果
     * 5. 设置边框样式（启用时蓝色高亮）
     * 
     * 错误处理：
     * - 背景禁用：显示"背景已禁用"文字
     * - 图片加载失败：显示"图片加载失败"提示
     * - 文件不存在：回退到默认图片
     * 
     * 性能优化：
     * - 图片缩放使用SmoothTransformation
     * - 仅在设置变化时更新预览
     * - 预览尺寸固定为200x150避免重复计算
     */
    void updatePreview();
    
    /**
     * @brief 获取预设图片列表
     * @return 预设图片路径列表
     * @details 返回内置预设图片的资源路径
     * 
     * 预设图片说明：
     * - 共9张精选二次元背景图片
     * - 存储在资源文件中，打包到可执行文件
     * - 图片命名：cg(4).jpg, cg(17).jpg等
     * - 图片主题：不同角色和风格
     * 
     * 图片特色：
     * - 霞露零系列：清新可爱风格
     * - 小死神系列：酷炫神秘风格
     * - 小叶子：自然清新风格
     * - 高分辨率：适合各种屏幕尺寸
     */
    QStringList getPresetImages();
    
    /**
     * @brief 创建背景设置页面
     * @return 背景设置页面组件指针
     * @details 创建包含所有背景设置控件的页面
     * 
     * 页面内容：
     * 1. 启用背景复选框
     * 2. 预览区域（左侧）
     *    - 预览标题
     *    - 200x150预览图片
     * 3. 控制区域（右侧）
     *    - 预设图片选择
     *    - 自定义图片按钮
     *    - 虚化程度滑块
     *    - 透明度滑块
     *    - 说明文字
     * 4. 底部提示信息
     * 
     * 布局结构：
     * - 主垂直布局
     * - 背景设置分组框
     * - 水平预览和控制布局
     * - 各种设置控件和标签
     */
    QWidget* createBackgroundPage();
    
    /**
     * @brief 创建外观设置页面
     * @return 外观设置页面组件指针
     * @details 创建外观和主题相关设置的页面
     * 
     * 页面内容：
     * 1. 主题设置分组
     *    - 当前主题显示
     *    - 主题说明文字
     * 2. 预留扩展空间
     *    - 动画效果设置（未实现）
     *    - 系统托盘设置（未实现）
     *    - 其他界面设置
     * 
     * 设计理念：
     * - 简洁明了的设置选项
     * - 为未来功能预留空间
     * - 一致的视觉设计风格
     */
    QWidget* createAppearancePage();
};

#endif // SETTINGSDIALOG_H 
