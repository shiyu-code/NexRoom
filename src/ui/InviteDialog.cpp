#include "InviteDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QClipboard>
#include <QApplication>
#include <QDateTime>

InviteDialog::InviteDialog(QWidget *parent)
    : QDialog(parent)
    , m_inviterLabel(nullptr)
    , m_topicLabel(nullptr)
    , m_timeLabel(nullptr)
    , m_linkLabel(nullptr)
    , m_idLabel(nullptr)
    , m_instructions(nullptr)
    , m_copyAllBtn(nullptr)
    , m_copyIdLinkBtn(nullptr)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowTitle(tr("邀请参会"));
    setModal(true);
    setMinimumSize(520, 420);
    setupUI();
}

void InviteDialog::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    auto *title = new QLabel(tr("会议邀请信息"));
    title->setStyleSheet("font-size: 18px; font-weight: 600;");
    mainLayout->addWidget(title);

    m_inviterLabel = new QLabel();
    m_topicLabel = new QLabel();
    m_timeLabel = new QLabel();
    m_linkLabel = new QLabel();
    m_idLabel = new QLabel();

    m_linkLabel->setTextFormat(Qt::RichText);
    m_linkLabel->setOpenExternalLinks(true);

    mainLayout->addWidget(m_inviterLabel);
    mainLayout->addWidget(m_topicLabel);
    mainLayout->addWidget(m_timeLabel);
    mainLayout->addWidget(m_linkLabel);
    mainLayout->addWidget(m_idLabel);

    auto *sep = new QLabel();
    sep->setFixedHeight(1);
    sep->setStyleSheet("background-color: #404040;");
    mainLayout->addWidget(sep);

    auto *instructionsTitle = new QLabel(tr("使用说明"));
    instructionsTitle->setStyleSheet("font-weight: 600;");
    mainLayout->addWidget(instructionsTitle);

    m_instructions = new QTextBrowser();
    m_instructions->setOpenExternalLinks(true);
    m_instructions->setText(tr(
        "• 已安装客户端：直接点击上方加入链接即可进入会议。\n"
        "• 未安装客户端：复制会议号，在客户端或网页端输入加入。\n"
        "• 若会议设置了密码，请联系邀请人获取密码。"));
    m_instructions->setFixedHeight(120);
    mainLayout->addWidget(m_instructions);

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    btnLayout->addStretch();
    m_copyAllBtn = new QPushButton(tr("复制全部信息"));
    m_copyIdLinkBtn = new QPushButton(tr("复制会议号与链接"));
    btnLayout->addWidget(m_copyAllBtn);
    btnLayout->addWidget(m_copyIdLinkBtn);
    mainLayout->addLayout(btnLayout);

    connect(m_copyAllBtn, &QPushButton::clicked, this, &InviteDialog::onCopyAllClicked);
    connect(m_copyIdLinkBtn, &QPushButton::clicked, this, &InviteDialog::onCopyIdAndLinkClicked);
}

void InviteDialog::setInviteDetails(const QString &inviter,
                                    const QString &topic,
                                    const QDateTime &time,
                                    const QString &meetingId,
                                    const QString &joinLink)
{
    m_inviter = inviter;
    m_topic = topic;
    m_time = time;
    m_meetingId = meetingId;
    m_joinLink = joinLink;

    m_inviterLabel->setText(tr("邀请人：%1").arg(m_inviter));
    m_topicLabel->setText(tr("会议主题：%1").arg(m_topic));
    m_timeLabel->setText(tr("会议时间：%1").arg(m_time.toString("yyyy-MM-dd hh:mm")));
    m_linkLabel->setText(tr("会议链接：<a href=\"%1\">%1</a>").arg(m_joinLink));
    m_idLabel->setText(tr("会议号：%1").arg(m_meetingId));
}

QString InviteDialog::buildFullInviteText() const
{
    QString text;
    text += tr("会议邀请\n");
    text += tr("邀请人：%1\n").arg(m_inviter);
    text += tr("会议主题：%1\n").arg(m_topic);
    text += tr("会议时间：%1\n").arg(m_time.toString("yyyy-MM-dd hh:mm"));
    text += tr("会议链接：%1\n").arg(m_joinLink);
    text += tr("会议号：%1\n\n").arg(m_meetingId);
    text += tr("使用说明：\n");
    text += tr("• 已安装客户端：直接点击加入链接即可进入会议。\n");
    text += tr("• 未安装客户端：复制会议号，在客户端或网页端输入加入。\n");
    text += tr("• 若会议设置了密码，请联系邀请人获取密码。\n");
    return text;
}

void InviteDialog::onCopyAllClicked()
{
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(buildFullInviteText());
}

void InviteDialog::onCopyIdAndLinkClicked()
{
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(tr("会议号：%1\n会议链接：%2").arg(m_meetingId, m_joinLink));
}