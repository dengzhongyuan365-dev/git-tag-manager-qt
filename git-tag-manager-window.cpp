#include "git-tag-manager-window.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFileDialog>
#include <QDir>
#include <QHeaderView>
#include <QCheckBox>
#include <QMessageBox>
#include <QDateTime>

GitTagManagerWindow::GitTagManagerWindow(const QString &defaultDir, QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    
    if (!defaultDir.isEmpty()) {
        m_directoryInput->setText(defaultDir);
    }
    
    setWindowTitle("Git Tag Manager");
    resize(1200, 800);
}

GitTagManagerWindow::~GitTagManagerWindow()
{
    qDeleteAll(m_repositories);
}

void GitTagManagerWindow::setupUi()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    // 工具栏
    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    toolbarLayout->setSpacing(8);
    
    QLabel *dirLabel = new QLabel("目录:");
    toolbarLayout->addWidget(dirLabel);
    
    m_directoryInput = new QLineEdit();
    m_directoryInput->setPlaceholderText("选择包含 Git 仓库的目录");
    toolbarLayout->addWidget(m_directoryInput);
    
    m_browseButton = new QPushButton("浏览...");
    connect(m_browseButton, &QPushButton::clicked, this, &GitTagManagerWindow::onBrowseClicked);
    toolbarLayout->addWidget(m_browseButton);
    
    m_scanButton = new QPushButton("扫描");
    connect(m_scanButton, &QPushButton::clicked, this, &GitTagManagerWindow::onScanClicked);
    toolbarLayout->addWidget(m_scanButton);
    
    mainLayout->addLayout(toolbarLayout);
    
    // 按钮栏
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);
    
    m_selectAllButton = new QPushButton("全选");
    connect(m_selectAllButton, &QPushButton::clicked, this, &GitTagManagerWindow::onSelectAllClicked);
    buttonLayout->addWidget(m_selectAllButton);
    
    m_deselectAllButton = new QPushButton("取消全选");
    connect(m_deselectAllButton, &QPushButton::clicked, this, &GitTagManagerWindow::onDeselectAllClicked);
    buttonLayout->addWidget(m_deselectAllButton);
    
    m_upgradeSelectedButton = new QPushButton("批量升级");
    m_upgradeSelectedButton->setEnabled(false);
    connect(m_upgradeSelectedButton, &QPushButton::clicked, this, &GitTagManagerWindow::onUpgradeSelectedClicked);
    buttonLayout->addWidget(m_upgradeSelectedButton);
    
    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);
    
    // 仓库表格
    m_repoTable = new QTableWidget();
    m_repoTable->setColumnCount(7);
    m_repoTable->setHorizontalHeaderLabels({"", "仓库", "当前版本", "下一版本", "提交", "状态", "操作"});
    m_repoTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_repoTable->setColumnWidth(0, 40);
    m_repoTable->setColumnWidth(2, 100);
    m_repoTable->setColumnWidth(3, 100);
    m_repoTable->setColumnWidth(4, 60);
    m_repoTable->setColumnWidth(5, 80);
    m_repoTable->setColumnWidth(6, 240);
    m_repoTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_repoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_repoTable->setAlternatingRowColors(true);
    m_repoTable->verticalHeader()->setVisible(false);
    mainLayout->addWidget(m_repoTable, 1);
    
    // 日志区域
    QLabel *logLabel = new QLabel("日志:");
    mainLayout->addWidget(logLabel);
    
    m_logText = new QTextEdit();
    m_logText->setReadOnly(true);
    m_logText->setMaximumHeight(150);
    m_logText->setStyleSheet("QTextEdit { background-color: #2b2b2b; color: #cccccc; font-family: Consolas, Monaco, monospace; }");
    mainLayout->addWidget(m_logText);
    
    log("就绪");
}

void GitTagManagerWindow::onBrowseClicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "选择目录", m_directoryInput->text());
    if (!dir.isEmpty()) {
        m_directoryInput->setText(dir);
        log("已选择目录: " + dir);
    }
}

void GitTagManagerWindow::onScanClicked()
{
    QString dir = m_directoryInput->text().trimmed();
    if (dir.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入目录路径");
        return;
    }
    
    scanDirectory(dir);
}

void GitTagManagerWindow::scanDirectory(const QString &dir)
{
    log("开始扫描目录: " + dir);
    
    // 清空现有数据
    qDeleteAll(m_repositories);
    m_repositories.clear();
    m_repoTable->setRowCount(0);
    
    QDir directory(dir);
    if (!directory.exists()) {
        log("目录不存在: " + dir, "error");
        return;
    }
    
    // 扫描子目录
    QStringList entries = directory.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    
    for (const QString &entry : entries) {
        QString repoPath = directory.absoluteFilePath(entry);
        QDir repoDir(repoPath);
        
        if (repoDir.exists(".git")) {
            GitRepository *repo = new GitRepository(repoPath);
            m_repositories.append(repo);
            
            int row = m_repoTable->rowCount();
            m_repoTable->insertRow(row);
            
            // 复选框
            QCheckBox *checkbox = new QCheckBox();
            checkbox->setEnabled(repo->hasChangelog() && repo->commitCount() > 0);
            m_repoTable->setCellWidget(row, 0, checkbox);
            
            // 仓库名称
            m_repoTable->setItem(row, 1, new QTableWidgetItem(repo->name()));
            
            // 当前版本
            m_repoTable->setItem(row, 2, new QTableWidgetItem(repo->currentVersion()));
            
            // 新版本
            m_repoTable->setItem(row, 3, new QTableWidgetItem(repo->nextVersion()));
            
            // 新提交数
            m_repoTable->setItem(row, 4, new QTableWidgetItem(QString::number(repo->commitCount())));
            
            // 状态
            QString status = (repo->hasChangelog() && repo->commitCount() > 0) ? "可升级" : "无法升级";
            m_repoTable->setItem(row, 5, new QTableWidgetItem(status));
            
            // 操作按钮
            QWidget *actionWidget = new QWidget();
            QHBoxLayout *actionLayout = new QHBoxLayout(actionWidget);
            actionLayout->setContentsMargins(4, 2, 4, 2);
            actionLayout->setSpacing(4);
            
            QPushButton *upgradeBtn = new QPushButton("升级");
            upgradeBtn->setEnabled(repo->hasChangelog() && repo->commitCount() > 0);
            upgradeBtn->setProperty("row", row);
            connect(upgradeBtn, &QPushButton::clicked, this, &GitTagManagerWindow::onUpgradeClicked);
            actionLayout->addWidget(upgradeBtn);
            
            QPushButton *forceBtn = new QPushButton("强制");
            forceBtn->setEnabled(repo->hasChangelog());
            forceBtn->setProperty("row", row);
            connect(forceBtn, &QPushButton::clicked, this, &GitTagManagerWindow::onForceUpgradeClicked);
            actionLayout->addWidget(forceBtn);
            
            QPushButton *pushBtn = new QPushButton("推送");
            pushBtn->setEnabled(false);
            pushBtn->setProperty("row", row);
            connect(pushBtn, &QPushButton::clicked, this, &GitTagManagerWindow::onPushClicked);
            actionLayout->addWidget(pushBtn);
            
            m_repoTable->setCellWidget(row, 6, actionWidget);
            
            QString linglongInfo = repo->hasLinglong() ? 
                QString(", linglong: %1个").arg(repo->linglongFiles().size()) : "";
            log(QString("发现仓库: %1 (版本: %2, 新提交: %3%4)")
                .arg(repo->name())
                .arg(repo->currentVersion())
                .arg(repo->commitCount())
                .arg(linglongInfo));
        }
    }
    
    log(QString("扫描完成，共发现 %1 个 Git 仓库").arg(m_repositories.size()));
    updateStats();
}

void GitTagManagerWindow::onSelectAllClicked()
{
    for (int row = 0; row < m_repoTable->rowCount(); ++row) {
        QCheckBox *checkbox = qobject_cast<QCheckBox*>(m_repoTable->cellWidget(row, 0));
        if (checkbox && checkbox->isEnabled()) {
            checkbox->setChecked(true);
        }
    }
    updateStats();
}

void GitTagManagerWindow::onDeselectAllClicked()
{
    for (int row = 0; row < m_repoTable->rowCount(); ++row) {
        QCheckBox *checkbox = qobject_cast<QCheckBox*>(m_repoTable->cellWidget(row, 0));
        if (checkbox) {
            checkbox->setChecked(false);
        }
    }
    updateStats();
}

void GitTagManagerWindow::onUpgradeSelectedClicked()
{
    QList<int> selectedRows;
    for (int row = 0; row < m_repoTable->rowCount(); ++row) {
        QCheckBox *checkbox = qobject_cast<QCheckBox*>(m_repoTable->cellWidget(row, 0));
        if (checkbox && checkbox->isChecked()) {
            selectedRows.append(row);
        }
    }
    
    if (selectedRows.isEmpty()) {
        QMessageBox::warning(this, "警告", "请至少选择一个仓库");
        return;
    }
    
    if (QMessageBox::question(this, "确认", QString("确定要升级 %1 个仓库吗？").arg(selectedRows.size())) 
        != QMessageBox::Yes) {
        return;
    }
    
    log(QString("开始升级 %1 个仓库...").arg(selectedRows.size()));
    
    int successCount = 0;
    int failCount = 0;
    
    for (int row : selectedRows) {
        if (row >= m_repositories.size()) continue;
        
        GitRepository *repo = m_repositories[row];
        log(QString("处理: %1").arg(repo->name()));
        
        // 检查是否有新提交
        if (repo->commitCount() == 0) {
            log(QString("⊘ %1: 无新提交，跳过").arg(repo->name()), "warning");
            failCount++;
            continue;
        }
        
        if (repo->upgrade(false)) {
            log(QString("✓ %1: 成功升级到版本 %2").arg(repo->name(), repo->currentVersion()), "success");
            successCount++;
            
            // 更新表格
            m_repoTable->item(row, 2)->setText(repo->currentVersion());
            m_repoTable->item(row, 4)->setText("0");
            m_repoTable->item(row, 5)->setText("已升级");
            
            // 启用推送按钮
            QWidget *actionWidget = m_repoTable->cellWidget(row, 6);
            if (actionWidget) {
                QList<QPushButton*> buttons = actionWidget->findChildren<QPushButton*>();
                for (QPushButton *btn : buttons) {
                    if (btn->text() == "推送") {
                        btn->setEnabled(true);
                        break;
                    }
                }
            }
            
        } else {
            log(QString("✗ %1: 升级失败").arg(repo->name()), "error");
            failCount++;
        }
    }
    
    log(QString("升级完成！成功: %1, 失败: %2").arg(successCount).arg(failCount), "success");
}

void GitTagManagerWindow::onUpgradeClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;
    
    int row = btn->property("row").toInt();
    if (row >= m_repositories.size()) return;
    
    GitRepository *repo = m_repositories[row];
    
    // 检查是否有新提交
    if (repo->commitCount() == 0) {
        log(QString("✗ %1: 无新提交，无需升级").arg(repo->name()), "error");
        QMessageBox::information(this, "提示", 
            QString("%1 没有新的提交，无需升级。\n\n如需强制升级，请使用\"强制\"按钮。")
            .arg(repo->name()));
        return;
    }
    
    if (QMessageBox::question(this, "确认", 
        QString("确定要升级 %1 吗？\n\n将从 %2 升级到 %3")
        .arg(repo->name(), repo->currentVersion(), repo->nextVersion())) 
        != QMessageBox::Yes) {
        return;
    }
    
    log(QString("开始升级: %1").arg(repo->name()));
    
    if (repo->upgrade(false)) {
        log(QString("✓ %1: 成功升级到版本 %2").arg(repo->name(), repo->currentVersion()), "success");
        
        // 更新表格
        m_repoTable->item(row, 2)->setText(repo->currentVersion());
        m_repoTable->item(row, 4)->setText("0");
        m_repoTable->item(row, 5)->setText("已升级");
        
        // 启用推送按钮
        QWidget *actionWidget = m_repoTable->cellWidget(row, 6);
        if (actionWidget) {
            QList<QPushButton*> buttons = actionWidget->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn->text() == "推送") {
                    btn->setEnabled(true);
                    break;
                }
            }
        }
        
    } else {
        log(QString("✗ %1: 升级失败").arg(repo->name()), "error");
    }
}

void GitTagManagerWindow::onForceUpgradeClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;
    
    int row = btn->property("row").toInt();
    if (row >= m_repositories.size()) return;
    
    GitRepository *repo = m_repositories[row];
    
    if (QMessageBox::question(this, "确认", 
        QString("确定要强制升级 %1 吗？\n\n将从 %2 升级到 %3\n\n⚠️ 强制升级会在 changelog 中添加\"升级\"条目")
        .arg(repo->name(), repo->currentVersion(), repo->nextVersion())) 
        != QMessageBox::Yes) {
        return;
    }
    
    log(QString("开始强制升级: %1").arg(repo->name()));
    
    if (repo->upgrade(true)) {
        log(QString("✓ %1: 成功强制升级到版本 %2").arg(repo->name(), repo->currentVersion()), "success");
        
        // 更新表格
        m_repoTable->item(row, 2)->setText(repo->currentVersion());
        m_repoTable->item(row, 4)->setText("0");
        m_repoTable->item(row, 5)->setText("已升级");
        
        // 启用推送按钮
        QWidget *actionWidget = m_repoTable->cellWidget(row, 6);
        if (actionWidget) {
            QList<QPushButton*> buttons = actionWidget->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn->text() == "推送") {
                    btn->setEnabled(true);
                    break;
                }
            }
        }
        
    } else {
        log(QString("✗ %1: 强制升级失败").arg(repo->name()), "error");
    }
}

void GitTagManagerWindow::onPushClicked()
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;
    
    int row = btn->property("row").toInt();
    if (row >= m_repositories.size()) return;
    
    GitRepository *repo = m_repositories[row];
    
    if (QMessageBox::question(this, "确认", 
        QString("确定要推送 %1 到远程仓库吗？\n\n将推送当前分支和所有 tags")
        .arg(repo->name())) 
        != QMessageBox::Yes) {
        return;
    }
    
    log(QString("开始推送: %1").arg(repo->name()));
    
    if (repo->pushToRemote()) {
        log(QString("✓ %1: 成功推送到远程仓库").arg(repo->name()), "success");
        btn->setText("已推送");
        btn->setEnabled(false);
    } else {
        log(QString("✗ %1: 推送失败").arg(repo->name()), "error");
    }
}

void GitTagManagerWindow::log(const QString &message, const QString &type)
{
    QString timestamp = QDateTime::currentDateTime().toString("[HH:mm:ss]");
    QString coloredMessage;
    
    if (type == "success") {
        coloredMessage = QString("<span style='color: #4caf50;'>%1 %2</span>").arg(timestamp, message);
    } else if (type == "error") {
        coloredMessage = QString("<span style='color: #f44336;'>%1 %2</span>").arg(timestamp, message);
    } else if (type == "warning") {
        coloredMessage = QString("<span style='color: #ff9800;'>%1 %2</span>").arg(timestamp, message);
    } else {
        coloredMessage = QString("<span style='color: #2196f3;'>%1 %2</span>").arg(timestamp, message);
    }
    
    m_logText->append(coloredMessage);
}

void GitTagManagerWindow::updateStats()
{
    int selectedCount = 0;
    for (int row = 0; row < m_repoTable->rowCount(); ++row) {
        QCheckBox *checkbox = qobject_cast<QCheckBox*>(m_repoTable->cellWidget(row, 0));
        if (checkbox && checkbox->isChecked()) {
            selectedCount++;
        }
    }
    
    m_upgradeSelectedButton->setEnabled(selectedCount > 0);
}
