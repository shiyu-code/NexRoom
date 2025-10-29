#include "BeautyPreviewDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

BeautyPreviewDialog::BeautyPreviewDialog(QWidget *parent)
    : QDialog(parent)
    , m_mainLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_descLabel(nullptr)
    , m_closeButton(nullptr)
{
    setWindowTitle(tr("美颜预览与设置"));
    setModal(true);
    setMinimumSize(360, 240);
    setupUI();
}

BeautyPreviewDialog::~BeautyPreviewDialog() {}

void BeautyPreviewDialog::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(16, 16, 16, 16);
    m_mainLayout->setSpacing(12);

    m_titleLabel = new QLabel(tr("仅美颜相关的预览与设置"), this);
    QFont f = m_titleLabel->font();
    f.setBold(true);
    m_titleLabel->setFont(f);
    m_mainLayout->addWidget(m_titleLabel);

    // 简介与占位说明，避免与主设置页混淆
    m_descLabel = new QLabel(this);
    m_descLabel->setWordWrap(true);
    m_descLabel->setText(tr("此面板仅用于查看美颜效果与设置相关参数。\n"
                            "当前功能为占位实现，后续将补充实时预览、强度滑块等。\n"
                            "注意：这里不包含应用的通用设置（主题、语言、网络等）。"));
    m_mainLayout->addWidget(m_descLabel);

    // 占位预览区域
    QFrame *previewPlaceholder = new QFrame(this);
    previewPlaceholder->setFrameShape(QFrame::StyledPanel);
    previewPlaceholder->setMinimumHeight(120);
    previewPlaceholder->setStyleSheet("QFrame { background:#F5F7FA; border:1px solid #D9D9D9; border-radius:6px; } ");
    QLabel *previewLabel = new QLabel(tr("美颜视频预览占位"), previewPlaceholder);
    previewLabel->setAlignment(Qt::AlignCenter);
    QVBoxLayout *previewLayout = new QVBoxLayout(previewPlaceholder);
    previewLayout->addStretch();
    previewLayout->addWidget(previewLabel);
    previewLayout->addStretch();
    m_mainLayout->addWidget(previewPlaceholder);

    // 底部关闭按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    m_closeButton = new QPushButton(tr("关闭"), this);
    btnLayout->addWidget(m_closeButton);
    m_mainLayout->addLayout(btnLayout);

    connect(m_closeButton, &QPushButton::clicked, this, &BeautyPreviewDialog::accept);
}