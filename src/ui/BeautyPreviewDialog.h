#ifndef BEAUTYPREVIEWDIALOG_H
#define BEAUTYPREVIEWDIALOG_H

#include <QDialog>

class QLabel;
class QPushButton;
class QVBoxLayout;

// 仅用于“美颜预览与设置”专用面板的占位实现，避免与主设置页混用
class BeautyPreviewDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BeautyPreviewDialog(QWidget *parent = nullptr);
    ~BeautyPreviewDialog();

private:
    void setupUI();

private:
    QVBoxLayout *m_mainLayout;
    QLabel *m_titleLabel;
    QLabel *m_descLabel;
    QPushButton *m_closeButton;
};

#endif // BEAUTYPREVIEWDIALOG_H