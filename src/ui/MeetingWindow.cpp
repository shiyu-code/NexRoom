#include "MeetingWindow.h"
#include "MeetingWidget.h"
#include "ChatWidget.h"

#include <QHBoxLayout>
#include <QCloseEvent>
#include <QTimer>

MeetingWindow::MeetingWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(windowFlags() | Qt::Window);
    setAttribute(Qt::WA_DeleteOnClose, true);
    setMinimumSize(960, 600);
}

MeetingWindow::~MeetingWindow() {}

void MeetingWindow::setMeetingWidgets(MeetingWidget *meetingWidget, ChatWidget *chatWidget)
{
    m_meetingWidget = meetingWidget;
    m_chatWidget = chatWidget;

    if (!m_meetingWidget) return;

    // 重新设置父子关系并布局
    m_meetingWidget->setParent(this);
    if (m_chatWidget) m_chatWidget->setParent(this);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_meetingWidget, 1);
    if (m_chatWidget) layout->addWidget(m_chatWidget);

    m_meetingWidget->show();
    if (m_chatWidget) m_chatWidget->hide();
}

void MeetingWindow::setMeetingTitle(const QString &meetingId)
{
    setWindowTitle(QString("NexRoom - 会议中 (%1)").arg(meetingId));
}

void MeetingWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // 仅在显示后请求前置与激活，避免反复切换窗口标志导致的闪烁
    QTimer::singleShot(0, this, [this]() {
        raise();
        activateWindow();
    });
}

void MeetingWindow::closeEvent(QCloseEvent *event)
{
    emit meetingWindowClosed();
    QWidget::closeEvent(event);
}