#include "git-tag-repository.h"
#include <QFile>
#include <QTextStream>
#include <QProcess>
#include <QDir>
#include <QDateTime>
#include <QRegularExpression>
#include <QDebug>
#include <QLocale>

GitRepository::GitRepository(const QString &path)
    : m_path(path)
    , m_hasChangelog(false)
    , m_hasLinglong(false)
{
    QDir dir(path);
    m_name = dir.dirName();
    m_changelogPath = path + "/debian/changelog";
    m_hasChangelog = QFile::exists(m_changelogPath);
    
    // 查找 linglong.yaml 文件
    findLinglongFiles();
    
    if (m_hasChangelog) {
        m_currentVersion = parseCurrentVersion();
        m_commits = getCommitsSinceLastChangelog();
    }
}

QString GitRepository::parseCurrentVersion()
{
    QFile file(m_changelogPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    
    QTextStream in(&file);
    QString firstLine = in.readLine();
    
    // 格式: package-name (version) ...
    QRegularExpression re(R"(^(\S+)\s+\(([^)]+)\))");
    QRegularExpressionMatch match = re.match(firstLine);
    
    if (match.hasMatch()) {
        return match.captured(2);
    }
    
    return QString();
}

void GitRepository::findLinglongFiles()
{
    m_linglongFiles.clear();
    m_hasLinglong = false;
    
    // 检查根目录的 linglong.yaml
    if (QFile::exists(m_path + "/linglong.yaml")) {
        m_linglongFiles.append(m_path + "/linglong.yaml");
    }
    
    // 只检查特定的架构目录
    static const QStringList archDirs = {"arm64", "loong64", "mips64", "sw64"};
    for (const QString &archDir : archDirs) {
        QString linglongPath = m_path + "/" + archDir + "/linglong.yaml";
        if (QFile::exists(linglongPath)) {
            m_linglongFiles.append(linglongPath);
        }
    }
    
    m_hasLinglong = !m_linglongFiles.isEmpty();
    
    if (m_hasLinglong) {
        qDebug() << "Found linglong.yaml files:" << m_linglongFiles;
    }
}

QString GitRepository::parseLinglongVersion(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    
    QTextStream in(&file);
    QRegularExpression re(R"(^\s*version:\s*(\S+))");
    
    while (!in.atEnd()) {
        QString line = in.readLine();
        QRegularExpressionMatch match = re.match(line);
        if (match.hasMatch()) {
            return match.captured(1);
        }
    }
    
    return QString();
}

// 根据原版本格式，计算 linglong 的新版本
QString GitRepository::calculateLinglongVersion(const QString &oldLinglongVersion, const QString &newChangelogVersion)
{
    // 解析 changelog 新版本的前三位
    QRegularExpression changelogRe(R"(^(\d+)\.(\d+)\.(\d+))");
    QRegularExpressionMatch changelogMatch = changelogRe.match(newChangelogVersion);
    
    if (!changelogMatch.hasMatch()) {
        return newChangelogVersion;  
    }
    
    QString changelogBase = QString("%1.%2.%3")
        .arg(changelogMatch.captured(1))
        .arg(changelogMatch.captured(2))
        .arg(changelogMatch.captured(3));
    
    // 检查 linglong 原版本是否是四位格式 x.y.z.w
    QRegularExpression fourPartRe(R"(^(\d+)\.(\d+)\.(\d+)\.(\d+))");
    QRegularExpressionMatch fourPartMatch = fourPartRe.match(oldLinglongVersion);
    
    if (fourPartMatch.hasMatch()) {
        // 四位版本号：保留第四位
        return changelogBase + "." + fourPartMatch.captured(4);
    }
    
    // 三位或其他格式，直接使用 changelog 版本
    return changelogBase;
}

bool GitRepository::updateLinglongFiles(const QString &newVersion)
{
    if (m_linglongFiles.isEmpty()) {
        return true;  // 没有 linglong 文件，不需要更新
    }
    
    bool allSuccess = true;
    QRegularExpression versionRe(R"(^(\s*version:\s*)(\S+)(\s*)$)");
    
    for (const QString &filePath : m_linglongFiles) {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qDebug() << "Failed to open linglong file for reading:" << filePath;
            allSuccess = false;
            continue;
        }
        
        QString content = QString::fromUtf8(file.readAll());
        file.close();
        
        // 查找并替换 package 块下的 version 行
        QStringList lines = content.split('\n');
        bool inPackageBlock = false;
        bool versionUpdated = false;
        
        for (int i = 0; i < lines.size(); ++i) {
            QString &line = lines[i];
            
            // 检测进入 package: 块
            if (line.trimmed() == "package:") {
                inPackageBlock = true;
                continue;
            }
            
            // 检测离开 package 块（遇到非缩进的新块）
            if (inPackageBlock && !line.isEmpty() && !line.startsWith(' ') && !line.startsWith('\t') && !line.trimmed().isEmpty()) {
                if (!line.trimmed().startsWith('#')) {
                    inPackageBlock = false;
                }
            }
            
            // 在 package 块内查找 version 行
            if (inPackageBlock) {
                QRegularExpressionMatch match = versionRe.match(line);
                if (match.hasMatch()) {
                    QString oldLinglongVersion = match.captured(2);
                    QString newLinglongVersion = calculateLinglongVersion(oldLinglongVersion, newVersion);
                    line = match.captured(1) + newLinglongVersion + match.captured(3);
                    versionUpdated = true;
                    qDebug() << "Updated version in" << filePath << "from" << oldLinglongVersion << "to" << newLinglongVersion;
                    break;
                }
            }
        }
        
        if (!versionUpdated) {
            qDebug() << "Version line not found in package block:" << filePath;
            allSuccess = false;
            continue;
        }
        
        // 写回文件
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qDebug() << "Failed to open linglong file for writing:" << filePath;
            allSuccess = false;
            continue;
        }
        
        QTextStream out(&file);
        out << lines.join('\n');
        file.close();
    }
    
    return allSuccess;
}

QStringList GitRepository::getCommitsSinceLastChangelog()
{
    QStringList commits;
    
    // 获取最后一次修改 debian/changelog 的 commit
    QProcess process;
    process.setWorkingDirectory(m_path);
    process.start("git", QStringList() << "log" << "-1" << "--pretty=format:%H" << "debian/changelog");
    process.waitForFinished();
    
    QString lastCommit = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    
    if (lastCommit.isEmpty()) {
        return commits;
    }
    
    // 检查 lastCommit 是否就是 HEAD
    process.start("git", QStringList() << "rev-parse" << "HEAD");
    process.waitForFinished();
    QString headCommit = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    
    if (lastCommit == headCommit) {
        // 最后一次 changelog 修改就是 HEAD，没有新提交
        return commits;
    }
    
    // 获取该 commit 之后的所有 commit
    process.start("git", QStringList() << "log" << QString("%1..HEAD").arg(lastCommit) << "--pretty=format:%s");
    process.waitForFinished();
    
    QString output = QString::fromUtf8(process.readAllStandardOutput());
    commits = output.split('\n', Qt::SkipEmptyParts);
    
    return commits;
}

QString GitRepository::nextVersion() const
{
    if (m_currentVersion.isEmpty()) {
        return "1.0.0";
    }
    
    // 解析版本号 x.y.z.w (四位版本号，如 7.0.52.1)
    QRegularExpression re(R"(^(\d+)\.(\d+)\.(\d+)\.(\d+))");
    QRegularExpressionMatch match = re.match(m_currentVersion);
    
    if (match.hasMatch()) {
        int major = match.captured(1).toInt();
        int minor = match.captured(2).toInt();
        int patch = match.captured(3).toInt();
        int build = match.captured(4).toInt();
        return QString("%1.%2.%3.%4").arg(major).arg(minor).arg(patch + 1).arg(build);
    }
    
    // 尝试 x.y.z 格式 (三位版本号)
    re.setPattern(R"(^(\d+)\.(\d+)\.(\d+))");
    match = re.match(m_currentVersion);
    
    if (match.hasMatch()) {
        int major = match.captured(1).toInt();
        int minor = match.captured(2).toInt();
        int patch = match.captured(3).toInt();
        return QString("%1.%2.%3").arg(major).arg(minor).arg(patch + 1);
    }
    
    // 尝试 x.y 格式 (两位版本号)
    re.setPattern(R"(^(\d+)\.(\d+))");
    match = re.match(m_currentVersion);
    
    if (match.hasMatch()) {
        int major = match.captured(1).toInt();
        int minor = match.captured(2).toInt();
        return QString("%1.%2").arg(major).arg(minor + 1);
    }
    
    return m_currentVersion + ".1";
}

bool GitRepository::updateChangelog(const QString &newVersion, const QStringList &commits)
{
    // 读取现有内容
    QFile file(m_changelogPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    
    QString oldContent = QString::fromUtf8(file.readAll());
    file.close();
    
    // 使用固定的用户信息
    QString userName = "dengzhongyuan";
    QString userEmail = "dengzhongyuan@uniontech.com";
    
    // 生成新条目 - 使用英文 locale 确保日期是英文格式
    QLocale englishLocale(QLocale::English);
    QString dateStr = englishLocale.toString(QDateTime::currentDateTime(), "ddd, dd MMM yyyy HH:mm:ss") + " +0800";
    
    QString newEntry = QString("%1 (%2) unstable; urgency=medium\n\n").arg(m_name, newVersion);
    
    for (const QString &commit : commits) {
        newEntry += QString("  * %1\n").arg(commit);
    }
    
    newEntry += QString("\n -- %1 <%2>  %3\n\n").arg(userName, userEmail, dateStr);
    
    // 写入新内容
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    
    QTextStream out(&file);
    out << newEntry << oldContent;
    file.close();
    
    return true;
}

bool GitRepository::createGitTag(const QString &version)
{
    QProcess process;
    process.setWorkingDirectory(m_path);
    
    // git add debian/changelog
    process.start("git", QStringList() << "add" << "debian/changelog");
    if (!process.waitForFinished() || process.exitCode() != 0) {
        qDebug() << "git add debian/changelog failed:" << process.readAllStandardError();
        return false;
    }
    
    // git add linglong.yaml 文件
    for (const QString &linglongFile : m_linglongFiles) {
        // 获取相对路径
        QString relativePath = linglongFile;
        if (relativePath.startsWith(m_path + "/")) {
            relativePath = relativePath.mid(m_path.length() + 1);
        }
        
        process.start("git", QStringList() << "add" << relativePath);
        if (!process.waitForFinished() || process.exitCode() != 0) {
            qDebug() << "git add" << relativePath << "failed:" << process.readAllStandardError();
            // 继续处理其他文件
        }
    }
    
    // git commit - 使用多行格式
    QString commitMsg = QString("chore: Update version to %1\n\n- update version to %1\n\nlog: update version to %1").arg(version);
    process.start("git", QStringList() << "commit" << "-m" << commitMsg);
    if (!process.waitForFinished() || process.exitCode() != 0) {
        QString errorMsg = QString::fromUtf8(process.readAllStandardError());
        qDebug() << "git commit failed:" << errorMsg;
        return false;
    }
    
    return true;
}

bool GitRepository::upgrade(bool force)
{
    if (!m_hasChangelog) {
        qDebug() << "No changelog found";
        return false;
    }
    
    if (!force && m_commits.isEmpty()) {
        qDebug() << "No new commits, use force to upgrade anyway";
        return false;
    }
    
    QString newVersion = nextVersion();
    QStringList commitsToAdd = m_commits.isEmpty() ? QStringList{"升级"} : m_commits;
    
    qDebug() << "Updating changelog for" << m_name << "to version" << newVersion;
    if (!updateChangelog(newVersion, commitsToAdd)) {
        qDebug() << "Failed to update changelog";
        return false;
    }
    
    // 更新 linglong.yaml 文件
    if (m_hasLinglong) {
        qDebug() << "Updating linglong.yaml files to version" << newVersion;
        if (!updateLinglongFiles(newVersion)) {
            qDebug() << "Warning: Failed to update some linglong.yaml files";
            // 继续执行，不中断
        }
    }
    
    qDebug() << "Creating git commit" << newVersion;
    if (!createGitTag(newVersion)) {
        qDebug() << "Failed to create git commit";
        return false;
    }
    
    // 更新当前版本
    m_currentVersion = newVersion;
    m_commits.clear();
    
    qDebug() << "Upgrade successful";
    return true;
}

bool GitRepository::pushToRemote()
{
    QProcess process;
    process.setWorkingDirectory(m_path);
    
    // 获取当前分支
    process.start("git", QStringList() << "branch" << "--show-current");
    if (!process.waitForFinished()) {
        return false;
    }
    QString branch = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    if (branch.isEmpty()) branch = "main";
    
    // 推送分支
    process.start("git", QStringList() << "push" << "origin" << branch);
    if (!process.waitForFinished() || process.exitCode() != 0) {
        qDebug() << "git push failed:" << process.readAllStandardError();
        return false;
    }
    
    // 推送 tags
    process.start("git", QStringList() << "push" << "origin" << "--tags");
    if (!process.waitForFinished() || process.exitCode() != 0) {
        qDebug() << "git push tags failed:" << process.readAllStandardError();
        return false;
    }
    
    return true;
}
