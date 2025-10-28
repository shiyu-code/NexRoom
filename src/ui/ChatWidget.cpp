#include "ChatWidget.h"
#include "../utils/ThemeManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QScrollBar>
#include <QFileDialog>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QUrl>
#include <QFileInfo>
#include <QMessageBox>

ChatWidget::ChatWidget(QWidget *parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_chatArea(nullptr)
    , m_chatContent(nullptr)
    , m_chatLayout(nullptr)
    , m_inputArea(nullptr)
    , m_inputLayout(nullptr)
    , m_messageInput(nullptr)
    , m_fileButton(nullptr)
    , m_sendButton(nullptr)
    , m_currentUserId("user_001")
    , m_currentUserName("我")
{
    setObjectName("chatWidget");
    setAcceptDrops(true);
    setupUI();
    applyTheme();
}

ChatWidget::~ChatWidget()
{
}

void ChatWidget::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // Title
    m_titleLabel = new QLabel(tr("聊天"));
    m_titleLabel->setObjectName("chatTitle");
    m_titleLabel->setAlignment(Qt::AlignCenter);

    // Chat area
    m_chatArea = new QScrollArea();
    m_chatArea->setObjectName("chatArea");
    m_chatArea->setWidgetResizable(true);
    m_chatArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_chatArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_chatContent = new QWidget();
    m_chatContent->setObjectName("chatContent");
    m_chatLayout = new QVBoxLayout(m_chatContent);
    m_chatLayout->setContentsMargins(8, 8, 8, 8);
    m_chatLayout->setSpacing(8);
    m_chatLayout->addStretch();

    m_chatArea->setWidget(m_chatContent);

    // Input area
    m_inputArea = new QWidget();
    m_inputArea->setFixedHeight(60);

    m_inputLayout = new QHBoxLayout(m_inputArea);
    m_inputLayout->setContentsMargins(8, 8, 8, 8);
    m_inputLayout->setSpacing(8);

    m_messageInput = new QLineEdit();
    m_messageInput->setObjectName("messageInput");
    m_messageInput->setPlaceholderText(tr("输入消息..."));

    m_fileButton = new QPushButton("📎");
    m_fileButton->setObjectName("fileButton");
    m_fileButton->setFixedSize(32, 32);
    m_fileButton->setToolTip(tr("发送文件"));

    m_sendButton = new QPushButton(tr("发送"));
    m_sendButton->setObjectName("sendButton");
    m_sendButton->setFixedWidth(60);

    m_inputLayout->addWidget(m_fileButton);
    m_inputLayout->addWidget(m_messageInput);
    m_inputLayout->addWidget(m_sendButton);

    // Add to main layout
    m_mainLayout->addWidget(m_titleLabel);
    m_mainLayout->addWidget(m_chatArea, 1);
    m_mainLayout->addWidget(m_inputArea);

    // Connect signals
    connect(m_sendButton, &QPushButton::clicked, this, &ChatWidget::onSendButtonClicked);
    connect(m_messageInput, &QLineEdit::returnPressed, this, &ChatWidget::onMessageInputReturnPressed);
    connect(m_fileButton, &QPushButton::clicked, this, &ChatWidget::onFileButtonClicked);

    // Add welcome message
    addSystemMessage(tr("欢迎加入会议聊天"));
}

void ChatWidget::addMessage(const ChatMessage &message)
{
    m_messages.append(message);
    addMessageWidget(message);
    scrollToBottom();
}

void ChatWidget::addSystemMessage(const QString &message)
{
    addSystemMessageWidget(message);
    scrollToBottom();
}

void ChatWidget::clearMessages()
{
    m_messages.clear();
    
    // Clear chat layout
    while (QLayoutItem *item = m_chatLayout->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    
    m_chatLayout->addStretch();
}

void ChatWidget::setCurrentUserInfo(const QString &userId, const QString &userName)
{
    m_currentUserId = userId;
    m_currentUserName = userName;
}

void ChatWidget::addMessageWidget(const ChatMessage &message)
{
    // Remove stretch before adding new message
    QLayoutItem *stretch = m_chatLayout->takeAt(m_chatLayout->count() - 1);
    delete stretch;

    QFrame *messageFrame = new QFrame();
    messageFrame->setObjectName("messageFrame");
    messageFrame->setMaximumWidth(width() - 32);

    QVBoxLayout *messageLayout = new QVBoxLayout(messageFrame);
    messageLayout->setContentsMargins(8, 8, 8, 8);
    messageLayout->setSpacing(4);

    // Sender name and time
    QHBoxLayout *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *senderLabel = new QLabel(message.userName);
    senderLabel->setObjectName("senderName");

    QLabel *timeLabel = new QLabel(message.timestamp.toString("hh:mm"));
    timeLabel->setObjectName("messageTime");

    headerLayout->addWidget(senderLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(timeLabel);

    // Message content
    QLabel *messageLabel = new QLabel();
    messageLabel->setObjectName("messageText");
    messageLabel->setWordWrap(true);

    if (message.isFile) {
        QFileInfo fileInfo(message.filePath);
        messageLabel->setText(QString("📎 %1").arg(fileInfo.fileName()));
        messageLabel->setToolTip(message.filePath);
    } else {
        messageLabel->setText(message.message);
    }

    messageLayout->addLayout(headerLayout);
    messageLayout->addWidget(messageLabel);

    // Align message based on sender
    QHBoxLayout *alignLayout = new QHBoxLayout();
    alignLayout->setContentsMargins(0, 0, 0, 0);

    if (message.userId == m_currentUserId) {
        // Own message - align right
        alignLayout->addStretch();
        alignLayout->addWidget(messageFrame);
        messageFrame->setStyleSheet(messageFrame->styleSheet() + 
                                   "QFrame#messageFrame { background-color: #e6f7ff; }");
    } else {
        // Other's message - align left
        alignLayout->addWidget(messageFrame);
        alignLayout->addStretch();
    }

    m_chatLayout->addLayout(alignLayout);
    m_chatLayout->addStretch();
}

void ChatWidget::addSystemMessageWidget(const QString &message)
{
    // Remove stretch before adding new message
    QLayoutItem *stretch = m_chatLayout->takeAt(m_chatLayout->count() - 1);
    delete stretch;

    QLabel *systemLabel = new QLabel(message);
    systemLabel->setAlignment(Qt::AlignCenter);
    systemLabel->setStyleSheet("color: #8c8c8c; font-style: italic; padding: 4px;");
    systemLabel->setWordWrap(true);

    m_chatLayout->addWidget(systemLabel);
    m_chatLayout->addStretch();
}

void ChatWidget::scrollToBottom()
{
    QScrollBar *scrollBar = m_chatArea->verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
}

void ChatWidget::applyTheme()
{
    setStyleSheet(ThemeManager::instance().getChatWidgetStyleSheet());
}

void ChatWidget::onSendButtonClicked()
{
    QString messageText = m_messageInput->text().trimmed();
    if (messageText.isEmpty()) {
        return;
    }

    // Create message
    ChatMessage message;
    message.userId = m_currentUserId;
    message.userName = m_currentUserName;
    message.message = messageText;
    message.timestamp = QDateTime::currentDateTime();
    message.isFile = false;

    // Add to chat
    addMessage(message);

    // Clear input
    m_messageInput->clear();

    // Emit signal
    emit messageSent(messageText);
}

void ChatWidget::onMessageInputReturnPressed()
{
    onSendButtonClicked();
}

void ChatWidget::onFileButtonClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("选择文件"),
        QString(),
        tr("所有文件 (*.*)")
    );

    if (!filePath.isEmpty()) {
        // Create file message
        ChatMessage message;
        message.userId = m_currentUserId;
        message.userName = m_currentUserName;
        message.filePath = filePath;
        message.timestamp = QDateTime::currentDateTime();
        message.isFile = true;

        // Add to chat
        addMessage(message);

        // Emit signal
        emit fileSent(filePath);
    }
}

void ChatWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void ChatWidget::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void ChatWidget::dropEvent(QDropEvent *event)
{
    const QMimeData *mimeData = event->mimeData();
    
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        
        for (const QUrl &url : urls) {
            if (url.isLocalFile()) {
                QString filePath = url.toLocalFile();
                QFileInfo fileInfo(filePath);
                
                if (fileInfo.exists() && fileInfo.isFile()) {
                    // Check file size (limit to 100MB)
                    if (fileInfo.size() > 100 * 1024 * 1024) {
                        QMessageBox::warning(this, tr("文件过大"), 
                                           tr("文件大小不能超过 100MB"));
                        continue;
                    }
                    
                    // Create file message
                    ChatMessage message;
                    message.userId = m_currentUserId;
                    message.userName = m_currentUserName;
                    message.filePath = filePath;
                    message.timestamp = QDateTime::currentDateTime();
                    message.isFile = true;

                    // Add to chat
                    addMessage(message);

                    // Emit signal
                    emit fileSent(filePath);
                }
            }
        }
        
        event->acceptProposedAction();
    }
}