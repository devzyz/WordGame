#ifndef CONFIGMGR_H
#define CONFIGMGR_H

#include <QString>

#include "singleton.h"

// 配置文件管理类
class ConfigMgr : public Singleton<ConfigMgr>
{
    friend class Singleton<ConfigMgr>;
public:
    ~ConfigMgr() = default;

    // 获取服务器完整前缀
    QString GetServerPath() const;

private:
    ConfigMgr();

    void LoadConfig();
    QString FindConfigPath() const;

    // 保存server的地址
    QString _server_path;
};

#endif // CONFIGMGR_H
