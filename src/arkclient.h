#ifndef ARKCLIENT_H
#define ARKCLIENT_H

#include <QObject>
#include <QUrl>
#include <QByteArray>
#include <QString>
#include <functional>

class QSslSocket;
class QTimer;

/*
 * 极简 HTTPS POST 客户端（只用于调用方舟对话接口）
 *
 * 为什么不用 QNetworkAccessManager：
 * 本机可能拿到 IPv6 地址，但网络没有 IPv6 出口。QNetworkAccessManager 会先尝试
 * IPv6 连接，干等约 21 秒超时才回退到 IPv4，导致每次对话都慢到超时、最后只剩兜底回复。
 * QSslSocket 的 connectToHostEncrypted(host, port, sslPeerName) 支持“连 IPv4 地址，
 * 但用域名做 SNI 和证书校验”，既绕开等待，又不降低安全性。
 *
 * 请求体、响应体都是小段 JSON，所以只实现最小化的 HTTP/1.1：
 * 固定 POST 报文头、Connection: close、支持 Content-Length 与 chunked 两种响应。
 */
class ArkHttpClient : public QObject
{
    Q_OBJECT

public:
    // ok=true：body 为响应正文；ok=false：error 为失败原因
    using Callback = std::function<void(bool ok, const QByteArray &body, const QString &error)>;

    explicit ArkHttpClient(QObject *parent = nullptr);

    void post(const QUrl &url,
              const QByteArray &jsonBody,
              const QString &bearerToken,
              int timeoutMs,
              Callback callback);

private:
    QByteArray buildRequest(const QUrl &url,
                            const QByteArray &body,
                            const QString &bearerToken) const;

    QByteArray parseResponse(bool *ok, QString *error) const;

    void finish(bool ok, const QString &error);

    QSslSocket *m_socket = nullptr;
    QTimer *m_timer = nullptr;
    QByteArray m_buffer;
    QByteArray m_requestData;
    QString m_host;
    Callback m_callback;
    bool m_done = false;
};

#endif // ARKCLIENT_H
