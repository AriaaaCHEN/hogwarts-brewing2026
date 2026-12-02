#ifndef ARKCLIENT_H
#define ARKCLIENT_H

#include <QObject>
#include <QUrl>
#include <QByteArray>
#include <QString>
#include <functional>

/*
 * 方舟接口专用 HTTPS POST 客户端。
 *
 * 每次 post() 都创建独立的请求对象，分别管理自己的网络会话、timer、
 * 响应缓冲区和回调，允许不同角色同时请求而不会互相覆盖状态。
 *
 * Windows 下使用系统自带的 WinHTTP 完成 HTTPS（与 curl 相同的 TLS 栈），
 * 请求跑在工作线程里，界面不会卡顿。
 */
class ArkHttpClient : public QObject
{
    Q_OBJECT

public:
    // ok=true：body 为响应正文；ok=false：error 为失败原因。
    using Callback = std::function<void(bool ok,
                                        const QByteArray &body,
                                        const QString &error)>;

    explicit ArkHttpClient(QObject *parent = nullptr);

    void post(const QUrl &url,
              const QByteArray &jsonBody,
              const QString &bearerToken,
              int timeoutMs,
              Callback callback);
};

#endif // ARKCLIENT_H
