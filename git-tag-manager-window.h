#ifndef GITTAGMANAGERWINDOW_H
#define GITTAGMANAGERWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QList>
#include "git-tag-repository.h"

class GitTagManagerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit GitTagManagerWindow(const QString &defaultDir = QString(), QWidget *parent = nullptr);
    ~GitTagManagerWindow();

private slots:
    void onBrowseClicked();
    void onScanClicked();
    void onSelectAllClicked();
    void onDeselectAllClicked();
    void onUpgradeSelectedClicked();
    void onUpgradeClicked();
    void onForceUpgradeClicked();
    void onPushClicked();

private:
    void setupUi();
    void scanDirectory(const QString &dir);
    void log(const QString &message, const QString &type = "info");
    void updateStats();
    
    QLineEdit *m_directoryInput;
    QPushButton *m_browseButton;
    QPushButton *m_scanButton;
    QPushButton *m_selectAllButton;
    QPushButton *m_deselectAllButton;
    QPushButton *m_upgradeSelectedButton;
    
    QTableWidget *m_repoTable;
    QTextEdit *m_logText;
    
    QList<GitRepository*> m_repositories;
};

#endif // GITTAGMANAGERWINDOW_H
