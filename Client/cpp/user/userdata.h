#ifndef USERDATA_H
#define USERDATA_H

#include <QString>

struct UserInfo {
    UserInfo(int uid, QString username, QString token);

    int _uid;
    QString _username;
    QString _token;
};

#endif // USERDATA_H