#include "SettingsDialog.h"
#include <QTabWidget>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QApplication>
#include <QPainter>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , ui(nullptr)
    , m_mainLayout(nullptr)
    , m_tabWidget(nullptr)
    , m_backgroundGroup(nullptr)
    , m_previewLabel(nullptr)
    , m_presetCombo(nullptr)
    , m_selectImageButton(nullptr)
    , m_blurSlider(nullptr)
    , m_opacitySlider(nullptr)
    , m_blurValueLabel(nullptr)
    , m_opacityValueLabel(nullptr)
    , m_enableBackgroundCheckBox(nullptr)
    , m_okButton(nullptr)
    , m_cancelButton(nullptr)
    , m_applyButton(nullptr)
    , m_resetButton(nullptr)
    , m_currentImagePath(":/background/cg(4).jpg")
    , m_currentBlurRadius(15)
    , m_currentOpacity(0.6)
    , m_backgroundEnabled(true)
{
    setWindowTitle("系统设置");
    setFixedSize(800, 600);
    setModal(true);
    
    initializeUI();
    setupStyles();
    connectSignals();
    loadSettings();
    updatePreview();
}

SettingsDialog::~SettingsDialog()
{
}

void SettingsDialog::initializeUI()
{
    // 主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(15);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
    
    // 标题
    QLabel* titleLabel = new QLabel("系统设置");
    titleLabel->setObjectName("titleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(titleLabel);
    
    // 标签页
    m_tabWidget = new QTabWidget();
    m_tabWidget->addTab(createBackgroundPage(), "背景设置");
    m_tabWidget->addTab(createAppearancePage(), "外观设置");
    m_mainLayout->addWidget(m_tabWidget);
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_resetButton = new QPushButton("恢复默认");
    m_applyButton = new QPushButton("应用");
    m_cancelButton = new QPushButton("取消");
    m_okButton = new QPushButton("确定");
    
    buttonLayout->addWidget(m_resetButton);
    buttonLayout->addWidget(m_applyButton);
    buttonLayout->addWidget(m_cancelButton);
    buttonLayout->addWidget(m_okButton);
    
    m_mainLayout->addLayout(buttonLayout);
}

QWidget* SettingsDialog::createBackgroundPage()
{
    QWidget* page = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setSpacing(15);
    layout->setContentsMargins(20, 20, 20, 20);
    
    // 背景图片组
    m_backgroundGroup = new QGroupBox("背景图片设置");
    QVBoxLayout* bgLayout = new QVBoxLayout(m_backgroundGroup);
    
    // 启用背景复选框
    m_enableBackgroundCheckBox = new QCheckBox("启用背景图片");
    m_enableBackgroundCheckBox->setChecked(m_backgroundEnabled);
    bgLayout->addWidget(m_enableBackgroundCheckBox);
    
    // 预览区域
    QHBoxLayout* previewLayout = new QHBoxLayout();
    
    // 左侧预览
    QVBoxLayout* previewLeftLayout = new QVBoxLayout();
    QLabel* previewTitle = new QLabel("预览效果:");
    previewTitle->setObjectName("sectionTitle");
    previewLeftLayout->addWidget(previewTitle);
    
    m_previewLabel = new QLabel();
    m_previewLabel->setFixedSize(200, 150);
    m_previewLabel->setScaledContents(true);
    m_previewLabel->setStyleSheet("border: 2px solid #666666; border-radius: 8px;");
    previewLeftLayout->addWidget(m_previewLabel);
    previewLeftLayout->addStretch();
    
    // 右侧控制
    QVBoxLayout* controlLayout = new QVBoxLayout();
    
    // 预设图片选择
    QLabel* presetLabel = new QLabel("预设背景:");
    presetLabel->setObjectName("sectionTitle");
    controlLayout->addWidget(presetLabel);
    
    m_presetCombo = new QComboBox();
    m_presetCombo->addItem("霞露零", ":/background/cg(4).jpg");
    m_presetCombo->addItem("小死神", ":/background/cg(17).jpg");
    m_presetCombo->addItem("小死神+", ":/background/cg(22).jpg");
    m_presetCombo->addItem("小死神++", ":/background/cg(23).jpg");
    m_presetCombo->addItem("小叶子", ":/background/cg(28).jpg");
    m_presetCombo->addItem("霞露零+", ":/background/cg(30).jpg");
    m_presetCombo->addItem("霞露零++", ":/background/cg(31).jpg");
    m_presetCombo->addItem("霞露零+++", ":/background/cg(32).jpg");
    m_presetCombo->addItem("霞露零++++", ":/background/cg(33).jpg");
    m_presetCombo->addItem("自定义图片", "custom");
    controlLayout->addWidget(m_presetCombo);
    
    // 自定义图片选择
    m_selectImageButton = new QPushButton("选择自定义图片...");
    m_selectImageButton->setEnabled(false);
    controlLayout->addWidget(m_selectImageButton);
    
    controlLayout->addSpacing(20);
    
    // 虚化设置
    QLabel* blurLabel = new QLabel("虚化程度:");
    blurLabel->setObjectName("sectionTitle");
    controlLayout->addWidget(blurLabel);
    
    QHBoxLayout* blurLayout = new QHBoxLayout();
    m_blurSlider = new QSlider(Qt::Horizontal);
    m_blurSlider->setRange(0, 50);
    m_blurSlider->setValue(m_currentBlurRadius);
    m_blurValueLabel = new QLabel(QString("%1px").arg(m_currentBlurRadius));
    m_blurValueLabel->setMinimumWidth(50);
    blurLayout->addWidget(m_blurSlider);
    blurLayout->addWidget(m_blurValueLabel);
    controlLayout->addLayout(blurLayout);
    
    // 透明度设置
    QLabel* opacityLabel = new QLabel("背景透明度:");
    opacityLabel->setObjectName("sectionTitle");
    controlLayout->addWidget(opacityLabel);
    
    QHBoxLayout* opacityLayout = new QHBoxLayout();
    m_opacitySlider = new QSlider(Qt::Horizontal);
    m_opacitySlider->setRange(20, 90);
    m_opacitySlider->setValue(static_cast<int>(m_currentOpacity * 100));
    m_opacityValueLabel = new QLabel(QString("%1%").arg(static_cast<int>(m_currentOpacity * 100)));
    m_opacityValueLabel->setMinimumWidth(50);
    opacityLayout->addWidget(m_opacitySlider);
    opacityLayout->addWidget(m_opacityValueLabel);
    controlLayout->addLayout(opacityLayout);
    
    controlLayout->addSpacing(10);
    
    // 说明文字
    QLabel* opacityNote = new QLabel("提示: 数值越高背景越明显，但可能影响内容可读性");
    opacityNote->setObjectName("noteLabel");
    opacityNote->setWordWrap(true);
    controlLayout->addWidget(opacityNote);
    
    controlLayout->addStretch();
    
    previewLayout->addLayout(previewLeftLayout);
    previewLayout->addLayout(controlLayout);
    bgLayout->addLayout(previewLayout);
    
    layout->addWidget(m_backgroundGroup);
    
    // 说明文字
    QLabel* noteLabel = new QLabel("提示: 背景图片将以虚化效果显示，不会影响界面按钮的正常使用。");
    noteLabel->setObjectName("noteLabel");
    noteLabel->setWordWrap(true);
    layout->addWidget(noteLabel);
    
    layout->addStretch();
    
    return page;
}

QWidget* SettingsDialog::createAppearancePage()
{
    QWidget* page = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setSpacing(15);
    layout->setContentsMargins(20, 20, 20, 20);
    
    // 主题设置组
    QGroupBox* themeGroup = new QGroupBox("主题设置");
    QVBoxLayout* themeLayout = new QVBoxLayout(themeGroup);
    
    QLabel* themeLabel = new QLabel("当前主题: 深色主题");
    themeLabel->setObjectName("sectionTitle");
    themeLayout->addWidget(themeLabel);
    
    QLabel* themeNote = new QLabel("暂时只支持深色主题，后续版本也不会支持更多主题。");
    themeNote->setObjectName("noteLabel");
    themeLayout->addWidget(themeNote);
    
    layout->addWidget(themeGroup);
    
    // 界面设置组
    /*QGroupBox* uiGroup = new QGroupBox("界面设置");
    QVBoxLayout* uiLayout = new QVBoxLayout(uiGroup);
    
    QCheckBox* animationCheckBox = new QCheckBox("启用界面动画效果");
    animationCheckBox->setChecked(true);
    animationCheckBox->setEnabled(false);
    uiLayout->addWidget(animationCheckBox);
    
    QCheckBox* trayCheckBox = new QCheckBox("最小化到系统托盘");
    trayCheckBox->setChecked(true);
    trayCheckBox->setEnabled(false);
    uiLayout->addWidget(trayCheckBox);
    
    QLabel* uiNote = new QLabel("都是卫星，还没落地");
    uiNote->setObjectName("noteLabel");
    uiLayout->addWidget(uiNote);
    
    layout->addWidget(uiGroup);
    
    layout->addStretch();
    */
    return page;
}

void SettingsDialog::setupStyles()
{
    setStyleSheet(R"(
        SettingsDialog {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        
        #titleLabel {
            font-size: 24px;
            font-weight: bold;
            color: #ffffff;
            margin-bottom: 10px;
        }
        
        #sectionTitle {
            font-size: 14px;
            font-weight: bold;
            color: #ffffff;
            margin-top: 5px;
            margin-bottom: 5px;
        }
        
        #noteLabel {
            font-size: 12px;
            color: #cccccc;
            font-style: italic;
        }
        
        QTabWidget::pane {
            border: 1px solid #555555;
            background-color: #3c3c3c;
            border-radius: 8px;
        }
        
        QTabBar::tab {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            padding: 8px 16px;
            margin-right: 2px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
        }
        
        QTabBar::tab:selected {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        
        QTabBar::tab:hover:!selected {
            background-color: #555555;
        }
        
        QGroupBox {
            font-weight: bold;
            border: 2px solid #555555;
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 20px;
            background-color: #3c3c3c;
            color: #ffffff;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 10px;
            padding: 0 8px 0 8px;
            color: #ffffff;
            background-color: #3c3c3c;
            font-size: 14px;
        }
        
        QPushButton {
            background-color: #0078d4;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: bold;
            font-size: 13px;
            min-height: 20px;
            min-width: 80px;
        }
        
        QPushButton:hover {
            background-color: #106ebe;
        }
        
        QPushButton:pressed {
            background-color: #005a9e;
        }
        
        QPushButton:disabled {
            background-color: #505050;
            color: #808080;
        }
        
        QComboBox {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            border-radius: 4px;
            padding: 6px 12px;
            min-height: 24px;
        }
        
        QComboBox:hover {
            border-color: #0078d4;
        }
        
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 20px;
            border-left: 1px solid #666666;
            background-color: #404040;
        }
        
        QComboBox::down-arrow {
            image: none;
            border: 2px solid #ffffff;
            border-top: none;
            border-right: none;
            width: 6px;
            height: 6px;
            margin: 4px;
        }
        
        QComboBox QAbstractItemView {
            background-color: #404040;
            color: #ffffff;
            border: 1px solid #666666;
            selection-background-color: #0078d4;
        }
        
        QSlider::groove:horizontal {
            border: 1px solid #666666;
            height: 8px;
            background: #404040;
            border-radius: 4px;
        }
        
        QSlider::handle:horizontal {
            background: #0078d4;
            border: 1px solid #106ebe;
            width: 18px;
            margin: -5px 0;
            border-radius: 9px;
        }
        
        QSlider::handle:horizontal:hover {
            background: #106ebe;
        }
        
        QCheckBox {
            color: #ffffff;
            background-color: transparent;
        }
        
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            background-color: #404040;
            border: 1px solid #666666;
            border-radius: 3px;
        }
        
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        
        QCheckBox::indicator:disabled {
            background-color: #555555;
            border-color: #666666;
        }
        
        QLabel {
            color: #ffffff;
            background-color: transparent;
        }
    )");
}

void SettingsDialog::connectSignals()
{
    // 按钮信号
    connect(m_okButton, &QPushButton::clicked, this, &SettingsDialog::accept);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_applyButton, &QPushButton::clicked, this, &SettingsDialog::applySettings);
    connect(m_resetButton, &QPushButton::clicked, this, &SettingsDialog::resetToDefault);
    
    // 背景设置信号
    connect(m_enableBackgroundCheckBox, &QCheckBox::toggled, this, [this](bool enabled) {
        m_backgroundEnabled = enabled;
        m_backgroundGroup->setEnabled(enabled);
        updatePreview();
    });
    
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &SettingsDialog::onPresetImageSelected);
    connect(m_selectImageButton, &QPushButton::clicked, this, &SettingsDialog::selectBackgroundImage);
    connect(m_blurSlider, &QSlider::valueChanged, this, &SettingsDialog::onBlurValueChanged);
    connect(m_opacitySlider, &QSlider::valueChanged, this, &SettingsDialog::onOpacityValueChanged);
}

void SettingsDialog::selectBackgroundImage()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "选择背景图片",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "图像文件 (*.png *.jpg *.jpeg *.bmp *.gif)"
    );
    
    if (!fileName.isEmpty()) {
        m_currentImagePath = fileName;
        updatePreview();
    }
}

void SettingsDialog::onBlurValueChanged(int value)
{
    m_currentBlurRadius = value;
    m_blurValueLabel->setText(QString("%1px").arg(value));
    updatePreview();
}

void SettingsDialog::onOpacityValueChanged(int value)
{
    m_currentOpacity = value / 100.0;
    m_opacityValueLabel->setText(QString("%1%").arg(value));
    updatePreview();
}

void SettingsDialog::onPresetImageSelected(int index)
{
    if (index < 9) {
        // 预设图片
        QString imagePath = m_presetCombo->itemData(index).toString();
        m_currentImagePath = imagePath;
        m_selectImageButton->setEnabled(false);
        updatePreview();
    } else {
        // 自定义图片
        m_selectImageButton->setEnabled(true);
    }
}

void SettingsDialog::applySettings()
{
    saveSettings();
    emit backgroundSettingsChanged(m_currentImagePath, m_currentBlurRadius, m_currentOpacity);
    
    QMessageBox::information(this, "设置", "设置已保存并应用！");
}

void SettingsDialog::resetToDefault()
{
    m_currentImagePath = ":/background/cg(4).jpg";
    m_currentBlurRadius = 15;
    m_currentOpacity = 0.6;
    m_backgroundEnabled = true;
    
    // 更新UI
    m_enableBackgroundCheckBox->setChecked(m_backgroundEnabled);
    m_presetCombo->setCurrentIndex(0);
    m_blurSlider->setValue(m_currentBlurRadius);
    m_opacitySlider->setValue(static_cast<int>(m_currentOpacity * 100));
    
    updatePreview();
    
    QMessageBox::information(this, "设置", "已恢复为默认设置！");
}

void SettingsDialog::accept()
{
    applySettings();
    QDialog::accept();
}

void SettingsDialog::loadSettings()
{
    QSettings settings;
    
    m_currentImagePath = settings.value("background/imagePath", ":/background/cg(4).jpg").toString();
    m_currentBlurRadius = settings.value("background/blurRadius", 15).toInt();
    m_currentOpacity = settings.value("background/opacity", 0.6).toDouble();
    m_backgroundEnabled = settings.value("background/enabled", true).toBool();
    
    // 更新UI
    m_enableBackgroundCheckBox->setChecked(m_backgroundEnabled);
    m_backgroundGroup->setEnabled(m_backgroundEnabled);
    
    // 设置预设选择
    if (m_currentImagePath == ":/background/cg(4).jpg") {
        m_presetCombo->setCurrentIndex(0);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(17).jpg") {
        m_presetCombo->setCurrentIndex(1);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(22).jpg") {
        m_presetCombo->setCurrentIndex(2);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(23).jpg") {
        m_presetCombo->setCurrentIndex(3);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(28).jpg") {
        m_presetCombo->setCurrentIndex(4);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(30).jpg") {
        m_presetCombo->setCurrentIndex(5);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(31).jpg") {
        m_presetCombo->setCurrentIndex(6);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(32).jpg") {
        m_presetCombo->setCurrentIndex(7);
        m_selectImageButton->setEnabled(false);
    } else if (m_currentImagePath == ":/background/cg(33).jpg") {
        m_presetCombo->setCurrentIndex(8);
        m_selectImageButton->setEnabled(false);
    } else {
        m_presetCombo->setCurrentIndex(9); // 自定义图片
        m_selectImageButton->setEnabled(true);
    }
    
    m_blurSlider->setValue(m_currentBlurRadius);
    m_opacitySlider->setValue(static_cast<int>(m_currentOpacity * 100));
}

void SettingsDialog::saveSettings()
{
    QSettings settings;
    
    settings.setValue("background/imagePath", m_currentImagePath);
    settings.setValue("background/blurRadius", m_currentBlurRadius);
    settings.setValue("background/opacity", m_currentOpacity);
    settings.setValue("background/enabled", m_backgroundEnabled);
}

void SettingsDialog::updatePreview()
{
    if (!m_backgroundEnabled) {
        m_previewLabel->setText("背景已禁用");
        m_previewLabel->setStyleSheet("border: 2px solid #666666; border-radius: 8px; color: #cccccc; text-align: center;");
        return;
    }
    
    QPixmap pixmap(m_currentImagePath);
    if (pixmap.isNull()) {
        m_previewLabel->setText("图片加载失败");
        m_previewLabel->setStyleSheet("border: 2px solid #666666; border-radius: 8px; color: #cccccc; text-align: center;");
        return;
    }
    
    // 缩放图片
    QPixmap scaledPixmap = pixmap.scaled(m_previewLabel->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    
    // 应用透明度效果（虚化效果在预览中简化显示）
    QPainter painter(&scaledPixmap);
    painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
    painter.setOpacity(m_currentOpacity);
    painter.fillRect(scaledPixmap.rect(), Qt::white);
    painter.end();
    
    m_previewLabel->setPixmap(scaledPixmap);
    m_previewLabel->setStyleSheet("border: 2px solid #0078d4; border-radius: 8px;");
}

QStringList SettingsDialog::getPresetImages()
{
    return {
        ":/background/cg(17).jpg",
        ":/background/cg(28).jpg"
    };
} 
