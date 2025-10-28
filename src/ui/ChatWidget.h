#ifndef CHATWIDGET_H
#define CHATWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QDateTime>

struct ChatMessage {
    QString userId;
    QString userName;
    QString message;
    QDateTime timestamp;
    bool isFile;
    QString filePath;
};

class ChatWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChatWidget(QWidget *parent = nullptr);
    ~ChatWidget();

    void addMessage(const ChatMessage &message);
    void addSystemMessage(const QString &message);
    void clearMessages();
    void setCurrentUserInfo(const QString &userId, const QString &userName);

signals:
    void messageSent(const QString &message);
    void fileSent(const QString &filePath);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onSendButtonClicked();
    void onMessageInputReturnPressed();
    void onFileButtonClicked();

private:
    void setupUI();
    void addMessageWidget(const ChatMessage &message);
    void addSystemMessageWidget(const QString &message);
    void scrollToBottom();
    void applyTheme();

    // UI Components
    QVBoxLayout *m_mainLayout;
    QLabel *m_titleLabel;
    QScrollArea *m_chatArea;
    QWidget *m_chatContent;
    QVBoxLayout *m_chatLayout;
    QWidget *m_inputArea;
    QHBoxLayout *m_inputLayout;
    QLineEdit *m_messageInput;
    QPushButton *m_fileButton;
    QPushButton *m_sendButton;

    // State
    QList<ChatMessage> m_messages;
    QString m_currentUserId;
    QString m_currentUserName;
};

#endif // CHATWIDGET_H