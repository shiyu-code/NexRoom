#ifndef MEETINGWINDOW_H
#define MEETINGWINDOW_H

#include <QWidget>
class MeetingWidget;
class ChatWidget;

class MeetingWindow : public QWidget {
    Q_OBJECT
public:
    explicit MeetingWindow(QWidget *parent = nullptr);
    ~MeetingWindow();

    void setMeetingWidgets(MeetingWidget *meetingWidget, ChatWidget *chatWidget);
    void setMeetingTitle(const QString &meetingId);

signals:
    void meetingWindowClosed();

protected:
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    MeetingWidget *m_meetingWidget{nullptr};
    ChatWidget *m_chatWidget{nullptr};
};

#endif // MEETINGWINDOW_H