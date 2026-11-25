#include "arkclient.h"

#include <QSslSocket>
#include <QTimer>
#include <QHostInfo>
#include <QHostAddress>
#include <QUrl>
#include <QDebug>

namespace
{
// 把响应里的 chunked 编码还原成普通正文
QByteArray dechunk(const QByteArray &data)
{
    QByteArray result;
    int pos = 0;

    while (pos < data.size()) {
        const int lineEnd = data.indexOf("\r\n", pos);
        if (lineEnd < 0) {
            break;
        }

        const QByteArray sizeLine =
            data.mid(pos, lineEnd - pos).split(';').first().trimmed();

        bool ok = false;
        const int chunkSize = sizeLine.toInt(&ok, 16);

        if (!ok || chunkSize <= 0) {
            break;
        }

        const int start = lineEnd + 2;
        if (start + chunkSize > data.size()) {
            break;
        }

        result.append(data.mid(start, chunkSize));
        pos = start + chunkSize + 2; // 跳过结尾的 \r\n
    }

    return result;
}
}

ArkHttpClient::ArkHttpClient(QObject *parent)
    : QObject(parent)
{
}

QByteArray ArkHttpClient::buildRequest(const QUrl &url,
                                       const QByteArray &body,
                                       const QString &bearerToken) const
{
    QString target = url.path(QUrl::FullyEncoded);
    if (target.isEmpty()) {
        target = "/";
    }

    const QString query = url.query(QUrl::FullyEncoded);
    if (!query.isEmpty()) {
        target += "?" + query;
    }

    QByteArray request;
    request.append("POST " + target.toUtf8() + " HTTP/1.1\r\n");
    request.append("Host: " + m_host.toUtf8() + "\r\n");
    request.append("Content-Type: application/json\r\n");
    request.append("Content-Length: " + QByteArray::number(body.size()) + "\r\n");
    request.append("Authorization: Bearer " + bearerToken.toUtf8() + "\r\n");
    request.append("Accept: application/json\r\n");
    request.append("Accept-Encoding: identity\r\n");
    request.append("Connection: close\r\n");
    request.append("\r\n");
    request.append(body);

    return request;
}

void ArkHttpClient::post(const QUrl &url,
                         const QByteArray &jsonBody,
                         const QString &bearerToken,
                         int timeoutMs,
                         Callback callback)
{
    m_done = false;
    m_buffer.clear();
    m_callback = std::move(callback);
    m_host = url.host();

    if (m_host.isEmpty()) {
        finish(false, "请求地址里没有主机名");
        return;
    }

    const int port = url.port(443);
    m_requestData = buildRequest(url, jsonBody, bearerToken);

    // 只取 IPv4，避免在“有 IPv6 地址但没有 IPv6 出口”的网络里干等 20 秒
    QString connectHost = m_host;
    const QHostInfo hostInfo = QHostInfo::fromName(m_host);
    for (const QHostAddress &address : hostInfo.addresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol) {
            connectHost = address.toString();
            break;
        }
    }

    m_socket = new QSslSocket(this);

    connect(m_socket, &QAbstractSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError error) {
                if (m_done) {
                    return;
                }
                // 对端正常关闭（Connection: close 的收尾）交给 disconnected 处理
                if (error == QAbstractSocket::RemoteHostClosedError) {
                    return;
                }
                finish(false, m_socket->errorString());
            });

    connect(m_socket, &QSslSocket::encrypted, this, [this]() {
        m_socket->write(m_requestData);
        m_socket->flush();
    });

    connect(m_socket, &QIODevice::readyRead, this, [this]() {
        m_buffer.append(m_socket->readAll());
    });

    connect(m_socket, &QAbstractSocket::disconnected, this, [this]() {
        finish(true, QString());
    });

    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        finish(false, "请求超时");
    });
    m_timer->start(timeoutMs > 0 ? timeoutMs : 30000);

    // 连 IP，但用域名做 SNI 和证书名校验
    m_socket->connectToHostEncrypted(connectHost, port, m_host);
}

QByteArray ArkHttpClient::parseResponse(bool *ok, QString *error) const
{
    const int headerEnd = m_buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0) {
        *ok = false;
        *error = QStringLiteral("响应格式不完整");
        return QByteArray();
    }

    const QByteArray headerPart = m_buffer.left(headerEnd);
    const QByteArray bodyPart = m_buffer.mid(headerEnd + 4);

    const QList<QByteArray> headerLines = headerPart.split('\n');
    if (headerLines.isEmpty()) {
        *ok = false;
        *error = QStringLiteral("响应中没有状态行");
        return QByteArray();
    }

    const QString statusLine = QString::fromLatin1(headerLines.first()).trimmed();
    const QStringList parts = statusLine.split(' ', Qt::SkipEmptyParts);
    const int statusCode = (parts.size() >= 2) ? parts.at(1).toInt() : 0;

    bool chunked = false;
    for (int i = 1; i < headerLines.size(); ++i) {
        const QByteArray line = headerLines.at(i).trimmed();
        if (line.toLower().startsWith("transfer-encoding:")
            && line.toLower().contains("chunked")) {
            chunked = true;
        }
    }

    QByteArray body = chunked ? dechunk(bodyPart) : bodyPart;

    if (statusCode != 200) {
        qDebug() << "HTTP 状态码异常：" << statusCode << QString::fromUtf8(body);
    }

    *ok = true;
    *error = QString();
    return body;
}

void ArkHttpClient::finish(bool ok, const QString &error)
{
    if (m_done) {
        return;
    }
    m_done = true;

    if (m_timer) {
        m_timer->stop();
    }

    if (m_socket) {
        m_socket->disconnect(this);
        m_socket->abort();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    bool resultOk = ok;
    QString resultError = error;
    QByteArray body;

    if (resultOk) {
        body = parseResponse(&resultOk, &resultError);
    }

    Callback callback = m_callback;
    m_callback = nullptr;

    if (callback) {
        callback(resultOk, body, resultError);
    }
}
