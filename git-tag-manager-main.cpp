#include "git-tag-manager-window.h"
#include "git-tag-repository.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QTextStream>
#include <QCommandLineParser>
#include <QCommandLineOption>

void printUsage()
{
    QTextStream out(stdout);
    out.setCodec("UTF-8");
    out << "Git Tag Manager - Version Upgrade Tool\n\n";
    out << "Usage:\n";
    out << "  git-tag-manager                    Start GUI in current directory\n";
    out << "  git-tag-manager -g, --gui [dir]    Start GUI mode\n";
    out << "  git-tag-manager -u, --upgrade      Upgrade current repository\n";
    out << "  git-tag-manager -f, --force        Force upgrade (even without new commits)\n";
    out << "  git-tag-manager -p, --push         Push to remote after upgrade\n";
    out << "  git-tag-manager -h, --help         Show this help\n";
    out << "\n";
    out << "Examples:\n";
    out << "  cd /path/to/repo && git-tag-manager -u\n";
    out << "  cd /path/to/repo && git-tag-manager -u -p\n";
    out << "  cd /path/to/repo && git-tag-manager -f -p\n";
    out << "  git-tag-manager -g ~/proj\n";
}

int runCliMode(const QString &repoPath, bool force, bool push)
{
    QTextStream out(stdout);
    QTextStream err(stderr);
    out.setCodec("UTF-8");
    err.setCodec("UTF-8");
    
    // Check if it's a git repository
    QDir dir(repoPath);
    if (!dir.exists(".git")) {
        err << "Error: " << repoPath << " is not a git repository\n";
        return 1;
    }
    
    GitRepository repo(repoPath);
    
    if (!repo.hasChangelog()) {
        err << "Error: debian/changelog not found\n";
        return 1;
    }
    
    out << "Repository: " << repo.name() << "\n";
    out << "Current version: " << repo.currentVersion() << "\n";
    out << "Next version: " << repo.nextVersion() << "\n";
    out << "New commits: " << repo.commitCount() << "\n";
    
    if (repo.hasLinglong()) {
        out << "Linglong files: " << repo.linglongFiles().size() << "\n";
        for (const QString &file : repo.linglongFiles()) {
            out << "  - " << file << "\n";
        }
    }
    
    if (!force && repo.commitCount() == 0) {
        out << "\nNo new commits. Use --force to upgrade anyway.\n";
        return 0;
    }
    
    out << "\nUpgrading...\n";
    
    if (repo.upgrade(force)) {
        out << "[OK] Upgraded to version " << repo.currentVersion() << "\n";
        
        if (push) {
            out << "Pushing to remote...\n";
            if (repo.pushToRemote()) {
                out << "[OK] Pushed to remote\n";
            } else {
                err << "[FAIL] Push failed\n";
                return 1;
            }
        }
        
        return 0;
    } else {
        err << "[FAIL] Upgrade failed\n";
        return 1;
    }
}

int main(int argc, char *argv[])
{
    // 先检查是否有命令行参数（不需要 GUI）
    bool hasCliOption = false;
    bool showHelp = false;
    bool upgrade = false;
    bool force = false;
    bool push = false;
    bool gui = false;
    QString guiDir;
    
    for (int i = 1; i < argc; ++i) {
        QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == "--help" || arg == "-h") {
            showHelp = true;
            hasCliOption = true;
        } else if (arg == "--upgrade" || arg == "-u") {
            upgrade = true;
            hasCliOption = true;
        } else if (arg == "--force" || arg == "-f") {
            force = true;
            hasCliOption = true;
        } else if (arg == "--push" || arg == "-p") {
            push = true;
            hasCliOption = true;
        } else if (arg == "--gui" || arg == "-g") {
            gui = true;
        } else if (!arg.startsWith("-")) {
            guiDir = arg;
        }
    }
    
    // 显示帮助
    if (showHelp) {
        printUsage();
        return 0;
    }
    
    // CLI 模式：升级当前仓库
    if (upgrade || force) {
        QCoreApplication app(argc, argv);
        QString currentDir = QDir::currentPath();
        return runCliMode(currentDir, force, push);
    }
    
    // GUI 模式
    QApplication app(argc, argv);
    
    QString defaultDir = guiDir.isEmpty() ? QString() : guiDir;
    
    GitTagManagerWindow window(defaultDir);
    window.show();
    
    return app.exec();
}
