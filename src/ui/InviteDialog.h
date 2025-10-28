#ifndef INVITEDIALOG_H
#define INVITEDIALOG_H

#include <QDialog>
#include <QString>
#include <QDateTime>

class QLabel;
class QPushButton;
class QTextBrowser;

class InviteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit InviteDialog(QWidget *parent = nullptr);
    void setInviteDetails(const QString &inviter,
                          const QString &topic,
                          const QDateTime &time,
                          const QString &meetingId,
                          const QString &joinLink);

private slots:
    void onCopyAllClicked();
    void onCopyIdAndLinkClicked();

private:
    void setupUI();
    QString buildFullInviteText() const;

private:
    // Data
    QString m_inviter;
    QString m_topic;
    QDateTime m_time;
    QString m_meetingId;
    QString m_joinLink;

    // UI
    QLabel *m_inviterLabel;
    QLabel *m_topicLabel;
    QLabel *m_timeLabel;
    QLabel *m_linkLabel;
    QLabel *m_idLabel;
    QTextBrowser *m_instructions;
    QPushButton *m_copyAllBtn;
    QPushButton *m_copyIdLinkBtn;
};

#endif // INVITEDIALOG_H