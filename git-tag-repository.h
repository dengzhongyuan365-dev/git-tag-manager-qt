#ifndef GITTAGREPOSITORY_H
#define GITTAGREPOSITORY_H

#include <QString>
#include <QStringList>

class GitRepository
{
public:
    GitRepository(const QString &path);
    
    QString name() const { return m_name; }
    QString path() const { return m_path; }
    QString currentVersion() const { return m_currentVersion; }
    QString nextVersion() const;
    bool hasChangelog() const { return m_hasChangelog; }
    bool hasLinglong() const { return m_hasLinglong; }
    QStringList linglongFiles() const { return m_linglongFiles; }
    QStringList commits() const { return m_commits; }
    int commitCount() const { return m_commits.size(); }
    
    bool upgrade(bool force = false);
    bool pushToRemote();
    
private:
    QString parseCurrentVersion();
    QString parseLinglongVersion(const QString &filePath);
    QString calculateLinglongVersion(const QString &oldLinglongVersion, const QString &newChangelogVersion);
    QStringList getCommitsSinceLastChangelog();
    void findLinglongFiles();
    bool updateChangelog(const QString &newVersion, const QStringList &commits);
    bool updateLinglongFiles(const QString &newVersion);
    bool createGitTag(const QString &version);
    
    QString m_path;
    QString m_name;
    QString m_changelogPath;
    bool m_hasChangelog;
    bool m_hasLinglong;
    QStringList m_linglongFiles;  // 所有 linglong.yaml 文件路径
    QString m_currentVersion;
    QStringList m_commits;
};

#endif // GITTAGREPOSITORY_H
